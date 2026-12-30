#include <condition_variable>
#include <cstdint>
#include <deque>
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
        std::deque<Job> jobs;
        std::size_t     transferred = 0;
        std::uint64_t   arrival     = 0;

        std::uint64_t first() const
        {
            return transferred ? arrival : jobs.front().ticket;
        }
    };

    using Heap   = std::vector<std::unique_ptr<Batch>>;
    using Timers = std::multimap<Clock::time_point, Job>;

    Heap                   ready;
    std::unique_ptr<Batch> spare;
    std::size_t            unbound      = 0;
    std::size_t            pendingCount = 0;
    std::uint64_t          nextTicket   = 0;

    // One-based positions leave zero for queues without pending work.
    std::size_t& position(const std::shared_ptr<Object::Route>& route)
    {
        return route ? route->position : unbound;
    }

    void exchange(std::size_t a, std::size_t b)
    {
        ready[a].swap(ready[b]);
        position(ready[a]->jobs.front().route) = a + 1;
        position(ready[b]->jobs.front().route) = b + 1;
    }

    // Removal may bring a smaller or larger head into this position.
    void reorder(std::size_t index)
    {
        while (index > 0)
        {
            const auto parent = (index - 1) / 2;

            if (ready[parent]->first() <= ready[index]->first())
            {
                break;
            }

            exchange(index, parent);
            index = parent;
        }

        while (index * 2 + 1 < ready.size())
        {
            auto child = index * 2 + 1;

            if (child + 1 < ready.size() && ready[child + 1]->first() < ready[child]->first())
            {
                ++child;
            }

            if (ready[index]->first() <= ready[child]->first())
            {
                break;
            }

            exchange(index, child);
            index = child;
        }
    }

    std::unique_ptr<Batch> detach(std::size_t index)
    {
        auto batch = std::move(ready[index]);

        if (index + 1 != ready.size())
        {
            ready[index]                               = std::move(ready.back());
            position(ready[index]->jobs.front().route) = index + 1;
        }

        ready.pop_back();

        if (index < ready.size())
        {
            reorder(index);
        }

        return batch;
    }

    void push(Job&& job)
    {
        auto& slot = position(job.route);
        job.ticket = ++nextTicket;

        if (slot)
        {
            ready[slot - 1]->jobs.push_back(std::move(job));
        }
        else
        {
            if (!spare)
            {
                spare.reset(new Batch);
            }

            // Grow the heap before consuming the callback. New tickets always
            // sort after every current head, so appending needs no sift.
            ready.emplace_back();

            try
            {
                spare->jobs.push_back(std::move(job));
            }
            catch (...)
            {
                ready.pop_back();
                throw;
            }

            ready.back() = std::move(spare);
            slot         = ready.size();
        }

        ++pendingCount;
    }

    Job pop()
    {
        auto& batch = *ready.front();
        auto  job   = std::move(batch.jobs.front());
        batch.jobs.pop_front();
        --pendingCount;

        if (batch.transferred)
        {
            --batch.transferred;
        }

        if (batch.jobs.empty())
        {
            position(job.route) = 0;
            spare               = detach(0);
        }
        else if (!batch.transferred)
        {
            reorder(0);
        }

        return job;
    }

    void transfer(Object::Route& route, State& target)
    {
        if (!route.position)
        {
            return;
        }

        auto batch = detach(route.position - 1);

        // Treat all existing jobs as a single arrival. Later posts retain
        // their individual tickets and can interleave with other receivers.
        batch->transferred   = batch->jobs.size();
        batch->arrival       = ++target.nextTicket;
        pendingCount        -= batch->transferred;
        target.pendingCount += batch->transferred;
        target.ready.push_back(std::move(batch));
        route.position = target.ready.size();
    }

    Timers                  timers;
    std::condition_variable wake;
    std::mutex              mutex;
    ThreadId                runner;
    ThreadId                dispatcher;
    bool                    stopped = false;
    int                     code    = 0;

    void stop(int exitCode)
    {
        Heap   cancelled;
        Timers pending;

        {
            std::lock_guard<std::mutex> lock(mutex);

            if (stopped)
            {
                return;
            }

            stopped = true;
            code    = exitCode;
            ready.swap(cancelled);
            pendingCount = 0;
            unbound      = 0;
            timers.swap(pending);
        }

        wake.notify_all();

        for (auto& batch : cancelled)
        {
            for (auto& job : batch->jobs)
            {
                if (job.completion)
                {
                    job.completion->finish(false);
                }
            }
        }
    }

    void eraseTimers(const std::shared_ptr<Object::Route>& route)
    {
        for (auto it = timers.begin(); it != timers.end();)
        {
            if (it->second.route == route)
            {
                it = timers.erase(it);
            }
            else
            {
                ++it;
            }
        }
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
            notify = ready.empty();
            push(std::move(job));
        }

        if (notify)
        {
            wake.notify_one();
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

        while (!timers.empty() && timers.begin()->first <= now)
        {
            auto& job   = timers.begin()->second;
            auto* route = job.route.get();
            push(std::move(job));

            if (route)
            {
                --route->scheduled;
            }

            timers.erase(timers.begin());
        }
    }

    Job take(bool wait = true)
    {
        std::unique_lock<std::mutex> lock(mutex);

        while (!stopped)
        {
            if (wait)
            {
                enqueueDueTimers();
            }

            if (!ready.empty())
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

            if (timers.empty())
            {
                wake.wait(lock);
            }
            else
            {
                const auto deadline = timers.begin()->first;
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

    if (!state)
    {
        return false;
    }

    {
        std::lock_guard<std::mutex> lock(state->mutex);

        if (state->stopped)
        {
            return false;
        }

        state->timers.emplace(deadline, EventLoop::State::Job(task, m_route));
        ++m_route->scheduled;
    }

    state->wake.notify_one();

    return true;
}

bool Object::moveToThread(Thread& destination)
{
    return moveToThread(destination.eventLoop());
}

bool Object::moveToThread(EventLoop& destination)
{
    std::lock_guard<std::mutex> guard(m_route->mutex);
    auto                        source = m_route->loop.m_state.lock();
    auto                        target = destination.m_state;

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

    // Ensure transfer cannot allocate after the timer changes commit.
    if (m_route->position && target->ready.size() == target->ready.capacity())
    {
        target->ready.reserve(2 * target->ready.size() + 1);
    }

    if (m_route->scheduled)
    {
        // Allocate destination timer nodes before committing the transfer. Only
        // the source can own timers for this route until both locks are released.
        try
        {
            for (const auto& timer : source->timers)
            {
                if (timer.second.route == m_route)
                {
                    target->timers.insert(timer);
                }
            }
        }
        catch (...)
        {
            target->eraseTimers(m_route);
            throw;
        }

        source->eraseTimers(m_route);
    }

    source->transfer(*m_route, *target);

    m_route->loop = destination.handle();
    target->wake.notify_one();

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

void EventLoop::stop(int exitCode)
{
    m_state->stop(exitCode);
}

bool EventLoop::hasPendingEvents() const
{
    std::lock_guard<std::mutex> lock(m_state->mutex);
    return !m_state->ready.empty() || (!m_state->timers.empty() && m_state->timers.begin()->first <= Clock::now());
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

    state->wake.notify_one();
    return result.get();
}

bool EventLoop::Handle::schedule(Clock::time_point deadline, const std::shared_ptr<Task>& task) const
{
    auto state = m_state.lock();
    if (!state)
    {
        return false;
    }

    {
        std::lock_guard<std::mutex> lock(state->mutex);

        if (state->stopped)
        {
            return false;
        }

        state->timers.emplace(deadline, State::Job(task, {}));
    }

    state->wake.notify_one();

    return true;
}

void EventLoop::Handle::cancel(Clock::time_point deadline, const std::shared_ptr<Task>& task) const
{
    auto state = m_state.lock();
    if (!state)
    {
        return;
    }

    std::lock_guard<std::mutex> lock(state->mutex);
    auto                        range = state->timers.equal_range(deadline);

    for (auto it = range.first; it != range.second; ++it)
    {
        if (it->second.task == task)
        {
            state->timers.erase(it);
            state->wake.notify_one();
            break;
        }
    }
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
