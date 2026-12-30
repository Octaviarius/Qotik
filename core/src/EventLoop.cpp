#include <condition_variable>
#include <list>
#include <map>
#include <mutex>
#include <qotik/core/EventLoop.h>
#include <qotik/core/Object.h>
#include <qotik/core/Thread.h>
#include <stdexcept>
#include <thread>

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
        std::shared_ptr<Task>          task;
        std::shared_ptr<BlockingCall>  completion;
        std::shared_ptr<Object::Route> route;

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
            (*task)();
        }
    };

    using Queue  = std::list<Job>;
    using Timers = std::multimap<Clock::time_point, Job>;

    Queue                   ready;
    Timers                  timers;
    std::condition_variable wake;
    std::mutex              mutex;
    ThreadId                runner;
    ThreadId                dispatcher;
    bool                    stopped = false;
    int                     code    = 0;

    void stop(int exitCode)
    {
        Queue  cancelled;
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
            timers.swap(pending);
        }

        wake.notify_all();

        for (auto& job : cancelled)
        {
            if (job.completion)
            {
                job.completion->finish(false);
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

    void enqueueDueTimers()
    {
        const auto now = Clock::now();

        while (!timers.empty() && timers.begin()->first <= now)
        {
            ready.push_back(timers.begin()->second);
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
                Job job = std::move(ready.front());
                ready.pop_front();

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
    auto                        call = std::make_shared<EventLoop::Task>(std::move(task));
    std::lock_guard<std::mutex> guard(route->mutex);
    auto                        state = route->loop.m_state.lock();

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

        state->ready.push_back({call, {}, route});
    }

    state->wake.notify_one();

    return true;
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

        state->timers.emplace(deadline, EventLoop::State::Job {task, {}, m_route});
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

    for (auto it = source->ready.begin(); it != source->ready.end();)
    {
        auto job = it++;

        if (job->route == m_route)
        {
            target->ready.splice(target->ready.end(), source->ready, job);
        }
    }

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
        count             = state->ready.size();
        state->dispatcher = std::this_thread::get_id();
    }

    bool processed = false;

    try
    {
        for (std::size_t i = 0; i < count; ++i)
        {
            auto job = state->take(false);

            if (!job.task)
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

            if (!job.task)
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

    auto call = std::make_shared<Task>(std::move(task));

    {
        std::lock_guard<std::mutex> lock(state->mutex);

        if (state->stopped)
        {
            return false;
        }

        state->ready.push_back({call, {}, {}});
    }

    state->wake.notify_one();

    return true;
}

bool EventLoop::Handle::invokeBlocking(Task task) const
{
    auto state = m_state.lock();
    if (!state || !task)
    {
        return false;
    }

    auto call       = std::make_shared<Task>(std::move(task));
    auto completion = std::make_shared<BlockingCall>();
    auto result     = completion->result();

    {
        std::lock_guard<std::mutex> lock(state->mutex);

        if (state->stopped || state->runner == ThreadId())
        {
            return false;
        }

        completion->enter(state->runner);
        state->ready.push_back({call, completion, {}});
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

        state->timers.emplace(deadline, State::Job {task, {}, {}});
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
