#include <algorithm>
#include <condition_variable>
#include <cstdint>
#include <functional>
#include <list>
#include <map>
#include <mutex>
#include <qotik/core/EventLoop.h>
#include <qotik/core/Object.h>
#include <qotik/core/Thread.h>
#include <stdexcept>
#include <thread>
#include <vector>

namespace qotik
{
namespace
{
    using ThreadId = std::thread::id;

    std::mutex                   waitMutex;
    std::map<ThreadId, ThreadId> waitingFor;

    // Only blocking calls participate. Normal posts never acquire the graph lock.
    class BlockingCall
    {
    public:
        void enter(ThreadId target)
        {
            std::lock_guard<std::mutex> lock(waitMutex);
            const auto                  current = std::this_thread::get_id();

            for (auto id = target;;)
            {
                if (id == current)
                {
                    throw std::logic_error("Circular blocking delivery");
                }

                auto it = waitingFor.find(id);

                if (it == waitingFor.end())
                {
                    break;
                }

                id = it->second;
            }

            waitingFor.emplace(current, target);
            m_sender = current;
        }

        std::future<bool> result()
        {
            return m_promise.get_future();
        }

        void finish(bool ran, std::exception_ptr error = {})
        {
            // Release the edge before waking the sender. A reply can arrive
            // before the sender resumes its event loop.
            leave();

            if (error)
            {
                m_promise.set_exception(error);
            }
            else
            {
                m_promise.set_value(ran);
            }
        }

        ~BlockingCall()
        {
            leave();
        }

    private:
        void leave()
        {
            if (m_sender == ThreadId())
            {
                return;
            }

            std::lock_guard<std::mutex> lock(waitMutex);
            waitingFor.erase(m_sender);
            m_sender = ThreadId();
        }

        ThreadId           m_sender;
        std::promise<bool> m_promise;
    };
} // namespace

struct EventLoop::State
{
    struct Job
    {
        Delivery                       delivery;
        std::shared_ptr<Task>          task;
        std::shared_ptr<BlockingCall>  completion;
        std::shared_ptr<Object::Route> route;

        std::uint64_t ticket = 0;

        Job() = default;

        Job(Task callback, const std::shared_ptr<BlockingCall>& blocking, const std::shared_ptr<Object::Route>& owner)
            : task(std::make_shared<Task>(std::move(callback)))
            , completion(blocking)
            , route(owner)
        {
        }

        Job(Delivery call, const std::shared_ptr<Object::Route>& owner)
            : delivery(std::move(call))
            , route(owner)
        {
        }

        Job(const std::shared_ptr<Task>& timeout, const std::shared_ptr<Object::Route>& owner)
            : task(timeout)
            , route(owner)
        {
        }

        explicit operator bool() const
        {
            return task || delivery.invoke;
        }

        void execute()
        {
            struct Release
            {
                Object::Route* route;

                ~Release()
                {
                    if (route)
                    {
                        --route->active;
                    }
                }
            };

            Release release {route.get()};

            if (task)
            {
                (*task)();
            }
            else
            {
                delivery();
            }
        }
    };

    // Each nonempty receiver queue occupies one heap position. Unbound
    // jobs share a queue. Only the loop mutex protects positions and tickets.
    struct Batch
    {
        // A sparse receiver starts with one slot. Grow in bounded blocks so
        // a long queue never has to relocate jobs or retain its peak capacity.
        using Block = std::vector<Job>;

        std::list<Block> blocks;
        std::size_t      offset      = 0;
        std::size_t      count       = 0;
        std::size_t      transferred = 0;
        std::uint64_t    arrival     = 0;

        void push(Job&& job)
        {
            if (blocks.empty() || blocks.back().size() == blocks.back().capacity())
            {
                Block block;
                block.reserve(count ? std::min<std::size_t>(count, 32) : 1);
                blocks.push_back(std::move(block));
            }

            blocks.back().push_back(std::move(job));
            ++count;
        }

        Job take()
        {
            auto& block = blocks.front();
            auto  job   = std::move(block[offset++]);
            --count;

            if (offset == block.size())
            {
                offset = 0;

                if (count)
                {
                    blocks.pop_front();
                }
                else
                {
                    block.clear();
                }
            }

            return job;
        }

        std::uint64_t first() const
        {
            return transferred ? arrival : blocks.front()[offset].ticket;
        }

        const std::shared_ptr<Object::Route>& owner() const
        {
            return blocks.front()[offset].route;
        }
    };

    // Each receiver owns a sorted set of deadlines. Only its earliest
    // deadline participates in the loop's heap. A tie keeps posting order.
    using TimerKey = std::pair<Clock::time_point, std::uint64_t>;

    struct Schedule
    {
        std::shared_ptr<Object::Route>            route;
        std::map<TimerKey, std::shared_ptr<Task>> tasks;

        const TimerKey& first() const
        {
            return tasks.begin()->first;
        }

        const std::shared_ptr<Object::Route>& owner() const
        {
            return route;
        }
    };

    // Both indexes use one-based positions protected by the loop mutex.
    // Zero denotes an absent entry. Unbound tasks share a position per loop.
    template <typename Group, std::size_t Object::Route::* Index>
    struct Heap
    {
        std::vector<std::unique_ptr<Group>> groups;
        std::size_t                         unbound = 0;

        std::size_t& position(const std::shared_ptr<Object::Route>& route)
        {
            return route ? (*route).*Index : unbound;
        }

        void exchange(std::size_t a, std::size_t b)
        {
            groups[a].swap(groups[b]);
            position(groups[a]->owner()) = a + 1;
            position(groups[b]->owner()) = b + 1;
        }

        void reorder(std::size_t index)
        {
            while (index > 0)
            {
                const auto parent = (index - 1) / 2;

                if (groups[parent]->first() <= groups[index]->first())
                {
                    break;
                }

                exchange(index, parent);
                index = parent;
            }

            while (index * 2 + 1 < groups.size())
            {
                auto child = index * 2 + 1;

                if (child + 1 < groups.size() && groups[child + 1]->first() < groups[child]->first())
                {
                    ++child;
                }

                if (groups[index]->first() <= groups[child]->first())
                {
                    break;
                }

                exchange(index, child);
                index = child;
            }
        }

        // Reserve both destination indexes before detaching anything.
        void reserveOne()
        {
            if (groups.size() == groups.capacity())
            {
                groups.reserve(groups.size() * 2 + 1);
            }
        }

        // Callers clear or replace the removed group's position.
        std::unique_ptr<Group> detach(std::size_t index)
        {
            auto group = std::move(groups[index]);

            if (index + 1 != groups.size())
            {
                groups[index]                    = std::move(groups.back());
                position(groups[index]->owner()) = index + 1;
            }

            groups.pop_back();

            if (index < groups.size())
            {
                reorder(index);
            }

            return group;
        }

        void append(std::unique_ptr<Group> group)
        {
            groups.push_back(std::move(group));
            position(groups.back()->owner()) = groups.size();
        }
    };

    Heap<Batch, &Object::Route::position>         ready;
    Heap<Schedule, &Object::Route::timerPosition> timers;
    std::unique_ptr<Batch>                        spare;
    std::size_t                                   pendingCount = 0;
    std::uint64_t                                 nextTicket   = 0;

    void push(Job&& job)
    {
        const auto slot = ready.position(job.route);
        job.ticket      = ++nextTicket;

        if (slot)
        {
            ready.groups[slot - 1]->push(std::move(job));
        }
        else
        {
            if (!spare)
            {
                spare.reset(new Batch);
            }

            // A new ticket always sorts after every current head.
            ready.reserveOne();
            spare->push(std::move(job));
            ready.append(std::move(spare));
        }

        ++pendingCount;
    }

    Job pop()
    {
        auto& batch = *ready.groups.front();
        auto  job   = batch.take();
        --pendingCount;

        if (batch.transferred)
        {
            --batch.transferred;
        }

        if (!batch.count)
        {
            ready.position(job.route) = 0;
            spare                     = ready.detach(0);
        }
        else if (!batch.transferred)
        {
            ready.reorder(0);
        }

        return job;
    }

    void transfer(Object::Route& route, State& target)
    {
        if (route.position)
        {
            target.ready.reserveOne();
        }

        if (route.timerPosition)
        {
            target.timers.reserveOne();
            target.timers.append(timers.detach(route.timerPosition - 1));
            target.timers.reorder(route.timerPosition - 1);
        }

        if (!route.position)
        {
            return;
        }

        auto batch = ready.detach(route.position - 1);

        // Treat all existing jobs as a single arrival. Later posts retain
        // their individual tickets and can interleave with other receivers.
        batch->transferred   = batch->count;
        batch->arrival       = ++target.nextTicket;
        pendingCount        -= batch->transferred;
        target.pendingCount += batch->transferred;
        target.ready.append(std::move(batch));
    }

    // Publish once. Posts can notify outside the queue lock and keep State alive.
    std::unique_ptr<EventDispatcher> source;
    std::atomic<bool>                hasSource {false};
    std::condition_variable          wake;
    std::mutex                       mutex;
    ThreadId                         runner;
    ThreadId                         dispatcher;
    bool                             stopped = false;
    int                              code    = 0;

    void wakeRunner() noexcept
    {
        if (hasSource.load())
        {
            source->wakeUp();
        }
        else
        {
            wake.notify_one();
        }
    }

    void stop(int exitCode)
    {
        decltype(ready.groups)  cancelled;
        decltype(timers.groups) pending;

        {
            std::lock_guard<std::mutex> lock(mutex);

            if (stopped)
            {
                return;
            }

            stopped = true;
            code    = exitCode;
            ready.groups.swap(cancelled);
            pendingCount   = 0;
            ready.unbound  = 0;
            timers.unbound = 0;
            timers.groups.swap(pending);
        }

        wakeRunner();

        for (auto& batch : cancelled)
        {
            for (auto& block : batch->blocks)
            {
                for (auto& job : block)
                {
                    if (job.completion)
                    {
                        job.completion->finish(false);
                    }
                }
            }
        }
    }

    bool schedule(Clock::time_point                     deadline,
                  const std::shared_ptr<Task>&          task,
                  const std::shared_ptr<Object::Route>& route)
    {
        bool notify = false;
        {
            std::lock_guard<std::mutex> lock(mutex);
            if (stopped)
            {
                return false;
            }

            // The runner chooses its wait deadline under this same lock.
            // Equal deadlines change delivery order only through their tickets.
            notify = timers.groups.empty() || deadline < timers.groups.front()->first().first;
            insertTimer(deadline, task, route);
        }

        if (notify)
        {
            wakeRunner();
        }

        return true;
    }

    void insertTimer(Clock::time_point                     deadline,
                     const std::shared_ptr<Task>&          task,
                     const std::shared_ptr<Object::Route>& route)
    {
        // Tickets must stay comparable when schedules cross loop boundaries.
        static std::atomic<std::uint64_t> sequence {0};
        const TimerKey                    key(deadline, sequence.fetch_add(1, std::memory_order_relaxed));
        const auto                        slot = timers.position(route);

        if (!slot)
        {
            timers.reserveOne();
            std::unique_ptr<Schedule> group(new Schedule);
            group->route = route;
            group->tasks.emplace(key, task);

            timers.append(std::move(group));
            timers.reorder(timers.groups.size() - 1);

            return;
        }

        auto& tasks   = timers.groups[slot - 1]->tasks;
        // A run of equal delays normally arrives in deadline order. The map
        // still locates earlier deadlines and breaks ties by ticket.
        auto inserted = tasks.emplace_hint(tasks.end(), key, task);

        if (inserted == tasks.begin())
        {
            timers.reorder(slot - 1);
        }
    }

    void removeTimer(std::size_t index, std::map<TimerKey, std::shared_ptr<Task>>::iterator it)
    {
        auto&      group = *timers.groups[index];
        const bool first = it == group.tasks.begin();
        group.tasks.erase(it);

        if (group.tasks.empty())
        {
            timers.position(group.route) = 0;
            timers.detach(index);
        }
        else if (first)
        {
            timers.reorder(index);
        }
    }

    void cancel(Clock::time_point deadline, const std::shared_ptr<Task>& task)
    {
        if (!timers.unbound)
        {
            return;
        }

        const auto index = timers.unbound - 1;
        auto&      tasks = timers.groups[index]->tasks;

        for (auto it = tasks.lower_bound({deadline, 0}); it != tasks.end() && it->first.first == deadline; ++it)
        {
            if (it->second == task)
            {
                removeTimer(index, it);
                wakeRunner();
                return;
            }
        }
    }

    bool timerDue(Clock::time_point now) const
    {
        return !timers.groups.empty() && timers.groups.front()->first().first <= now;
    }

    bool post(Job&& job)
    {
        bool notify = false;

        {
            std::lock_guard<std::mutex> lock(mutex);

            if (stopped)
            {
                return false;
            }

            // A sleeping runner only needs the transition from empty to ready.
            notify = ready.groups.empty();
            push(std::move(job));
        }

        if (notify)
        {
            wakeRunner();
        }

        return true;
    }

    static bool enqueue(const std::shared_ptr<Object::Route>& route, Job job)
    {
        std::lock_guard<std::mutex> guard(route->mutex);
        auto                        state = route->loop.m_state.lock();

        return state && state->post(std::move(job));
    }

    void enqueueDueTimers()
    {
        const auto now = Clock::now();

        while (timerDue(now))
        {
            auto& group = *timers.groups.front();
            auto  first = group.tasks.begin();
            push(Job(first->second, group.route));
            removeTimer(0, first);
        }
    }

    Job take(bool wait = true)
    {
        std::unique_lock<std::mutex> lock(mutex);

        while (!stopped)
        {
            if (wait)
            {
                if (source)
                {
                    lock.unlock();
                    source->processEvents();
                    lock.lock();

                    if (stopped)
                    {
                        return {};
                    }
                }

                enqueueDueTimers();
            }

            if (!ready.groups.empty())
            {
                Job job = pop();

                if (job.route)
                {
                    ++job.route->active;
                }

                return job;
            }

            if (!wait)
            {
                return {};
            }

            if (source)
            {
                const auto deadline = timers.groups.empty() ? Clock::time_point::max() :
                                                              timers.groups.front()->first().first;
                lock.unlock();
                source->waitUntil(deadline);
                lock.lock();
            }
            else if (timers.groups.empty())
            {
                wake.wait(lock);
            }
            else
            {
                const auto deadline = timers.groups.front()->first().first;
                wake.wait_until(lock, deadline);
            }
        }

        return {};
    }
};

bool Object::enqueue(const std::shared_ptr<Route>& route, EventLoop::Task task)
{
    return EventLoop::State::enqueue(route, EventLoop::State::Job(std::move(task), {}, route));
}

bool Object::enqueue(const std::shared_ptr<Route>& route, EventLoop::Delivery delivery)
{
    return EventLoop::State::enqueue(route, EventLoop::State::Job(std::move(delivery), route));
}

bool Object::schedule(std::chrono::steady_clock::time_point deadline, const std::shared_ptr<EventLoop::Task>& task)
{
    std::lock_guard<std::mutex> guard(m_route->mutex);
    auto                        state = m_route->loop.m_state.lock();

    return state && state->schedule(deadline, task, m_route);
}

bool Object::moveToThread(Thread& destination)
{
    return moveToThread(destination.eventLoop());
}

bool Object::moveToThread(EventLoop& destination)
{
    std::unique_lock<std::mutex> guard(m_route->mutex);

    if (m_family)
    {
        guard.unlock();
        return moveTree(destination);
    }

    auto source = m_route->loop.m_state.lock();
    auto target = destination.m_state;

    if (!source)
    {
        return false;
    }

    if (source == target)
    {
        return !m_route->loop.isStopped();
    }

    // Queue selection, taking a job and transferring it must be mutually exclusive.
    std::unique_lock<std::mutex> from(source->mutex, std::defer_lock);
    std::unique_lock<std::mutex> to(target->mutex, std::defer_lock);
    std::lock(from, to);

    if (source->stopped || target->stopped || source->dispatcher != ThreadId() || m_route->active.load() != 0)
    {
        return false;
    }

    source->transfer(*m_route, *target);

    m_route->loop = destination.handle();
    target->wakeRunner();

    return true;
}

bool Object::moveTree(EventLoop& destination)
{
    std::lock_guard<std::mutex>               tree(treeMutex());
    std::vector<Object*>                      objects {this};
    std::vector<std::unique_lock<std::mutex>> locks;

    // Tree changes take the hierarchy mutex before any route mutex. Posts
    // take one route only. Keep both queues unlocked until all routes are pinned.
    for (std::size_t i = 0; i < objects.size(); ++i)
    {
        auto object = objects[i];

        for (const auto& child : object->m_family->children)
        {
            objects.push_back(child.get());
        }
    }

    auto ordered = objects;
    std::sort(ordered.begin(), ordered.end(), std::less<Object*>());
    locks.reserve(ordered.size());

    for (auto object : ordered)
    {
        locks.emplace_back(object->m_route->mutex);
    }

    auto source = m_route->loop.m_state.lock();
    auto target = destination.m_state;

    if (!source || !m_family->parent.expired())
    {
        return false;
    }

    if (source == target)
    {
        return !m_route->loop.isStopped();
    }

    std::unique_lock<std::mutex> from(source->mutex, std::defer_lock);
    std::unique_lock<std::mutex> to(target->mutex, std::defer_lock);
    std::lock(from, to);

    if (source->stopped || target->stopped || source->dispatcher != ThreadId())
    {
        return false;
    }

    std::size_t ready  = 0;
    std::size_t timers = 0;

    for (auto object : objects)
    {
        const auto& route = *object->m_route;

        if (route.active.load() || route.loop.m_state.lock() != source)
        {
            return false;
        }

        ready  += route.position != 0;
        timers += route.timerPosition != 0;
    }

    // Reserve all slots before changing the first route. Allocation failure
    // cannot leave siblings split between the source and destination.
    target->ready.groups.reserve(target->ready.groups.size() + ready);
    target->timers.groups.reserve(target->timers.groups.size() + timers);

    for (auto object : objects)
    {
        auto& route = *object->m_route;
        source->transfer(route, *target);
        route.loop = destination.handle();
    }

    target->wakeRunner();
    return true;
}

EventLoop::EventLoop()
    : m_state(std::make_shared<State>())
{
}

EventLoop::~EventLoop()
{
    stop();
}

void EventLoop::installDispatcher(std::unique_ptr<EventDispatcher> source)
{
    std::lock_guard<std::mutex> lock(m_state->mutex);
    if (!source || m_state->source || m_state->stopped || m_state->runner != ThreadId()
        || m_state->dispatcher != ThreadId())
    {
        throw std::logic_error("Cannot install event dispatcher");
    }

    m_state->source = std::move(source);
    m_state->hasSource.store(true);
}

void EventLoop::stop(int exitCode)
{
    m_state->stop(exitCode);
}

bool EventLoop::hasPendingEvents() const
{
    std::lock_guard<std::mutex> lock(m_state->mutex);
    return !m_state->ready.groups.empty() || m_state->timerDue(Clock::now());
}

bool EventLoop::processEvents()
{
    auto        state = m_state;
    std::size_t count = 0;

    {
        std::lock_guard<std::mutex> lock(state->mutex);

        if (state->runner != ThreadId() || state->dispatcher != ThreadId())
        {
            throw std::logic_error("Event loop is already dispatching");
        }

        if (state->stopped)
        {
            return false;
        }

        state->enqueueDueTimers();
        count             = state->pendingCount;
        state->dispatcher = std::this_thread::get_id();
    }

    bool processed = false;

    try
    {
        if (state->source)
        {
            processed = state->source->processEvents();
        }

        for (std::size_t i = 0; i < count; ++i)
        {
            auto job = state->take(false);

            if (!job)
            {
                break;
            }

            job.execute();
            processed = true;
        }
    }
    catch (...)
    {
        state->stop(1);

        std::lock_guard<std::mutex> lock(state->mutex);
        state->dispatcher = ThreadId();
        throw;
    }

    std::lock_guard<std::mutex> lock(state->mutex);
    state->dispatcher = ThreadId();

    return processed;
}

int EventLoop::run()
{
    return run(nullptr);
}

int EventLoop::run(std::promise<void>* started)
{
    auto state = m_state;

    {
        std::lock_guard<std::mutex> lock(state->mutex);

        if (state->runner != ThreadId() || state->dispatcher != ThreadId())
        {
            auto error = std::make_exception_ptr(std::logic_error("Event loop is already running"));

            if (started)
            {
                started->set_exception(error);
            }

            std::rethrow_exception(error);
        }

        if (!state->stopped)
        {
            state->runner = std::this_thread::get_id();
        }

        if (started)
        {
            started->set_value();
        }

        if (state->stopped)
        {
            return state->code;
        }
    }

    try
    {
        for (;;)
        {
            auto job = state->take();

            if (!job)
            {
                break;
            }

            try
            {
                job.execute();

                if (job.completion)
                {
                    job.completion->finish(true);
                }
            }
            catch (...)
            {
                if (!job.completion)
                {
                    throw;
                }

                job.completion->finish(false, std::current_exception());
            }
        }
    }
    catch (...)
    {
        state->stop(1);

        std::lock_guard<std::mutex> lock(state->mutex);
        state->runner = ThreadId();
        throw;
    }

    std::lock_guard<std::mutex> lock(state->mutex);
    state->runner = ThreadId();
    return state->code;
}

bool EventLoop::Handle::post(Task task) const
{
    auto state = m_state.lock();
    if (!state || !task)
    {
        return false;
    }

    return state->post(State::Job(std::move(task), {}, {}));
}

bool EventLoop::Handle::enqueue(const std::shared_ptr<Task>& task) const
{
    auto state = m_state.lock();

    return state && state->post(State::Job(task, {}));
}

bool EventLoop::Handle::enqueue(Delivery delivery) const
{
    auto state = m_state.lock();

    return state && state->post(State::Job(std::move(delivery), {}));
}

bool EventLoop::Handle::invokeBlocking(Task task) const
{
    auto state = m_state.lock();
    if (!state || !task)
    {
        return false;
    }

    auto       completion = std::make_shared<BlockingCall>();
    auto       result     = completion->result();
    State::Job job(std::move(task), completion, {});

    {
        std::lock_guard<std::mutex> lock(state->mutex);

        if (state->stopped || state->runner == ThreadId())
        {
            return false;
        }

        completion->enter(state->runner);
        state->push(std::move(job));
    }

    state->wakeRunner();
    return result.get();
}

bool EventLoop::Handle::schedule(Clock::time_point deadline, const std::shared_ptr<Task>& task) const
{
    auto state = m_state.lock();

    return state && state->schedule(deadline, task, {});
}

void EventLoop::Handle::cancel(Clock::time_point deadline, const std::shared_ptr<Task>& task) const
{
    auto state = m_state.lock();
    if (!state)
    {
        return;
    }

    std::lock_guard<std::mutex> lock(state->mutex);
    state->cancel(deadline, task);
}

bool EventLoop::Handle::isCurrentThread() const
{
    auto state = m_state.lock();
    if (!state)
    {
        return false;
    }

    std::lock_guard<std::mutex> lock(state->mutex);
    const auto                  current = std::this_thread::get_id();

    return !state->stopped && (state->runner == current || state->dispatcher == current);
}

bool EventLoop::Handle::isRunning() const
{
    auto state = m_state.lock();
    if (!state)
    {
        return false;
    }

    std::lock_guard<std::mutex> lock(state->mutex);
    return !state->stopped && state->runner != ThreadId();
}

bool EventLoop::Handle::isStopped() const
{
    auto state = m_state.lock();
    if (!state)
    {
        return true;
    }

    std::lock_guard<std::mutex> lock(state->mutex);
    return state->stopped;
}
} // namespace qotik
