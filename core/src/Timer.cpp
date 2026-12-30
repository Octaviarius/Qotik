#include <limits>
#include <mutex>
#include <qotik/core/Timer.h>

namespace qotik
{
using Clock        = std::chrono::steady_clock;
using Milliseconds = std::chrono::milliseconds;

namespace
{
    bool validDelay(Milliseconds delay)
    {
        return delay.count() >= 0 && delay.count() <= (std::numeric_limits<int>::max)();
    }
} // namespace

struct Timer::Data
{
    explicit Data(EventLoop& loop)
        : target(loop.handle())
    {
    }

    EventLoop::Handle                target;
    std::mutex                       mutex;
    Signal<>                         timeout;
    Milliseconds                     interval {0};
    Clock::time_point                deadline;
    std::shared_ptr<EventLoop::Task> task;
    bool                             single     = false;
    unsigned long long               generation = 0;

    void cancel()
    {
        ++generation;

        if (task)
        {
            target.cancel(deadline, task);
        }

        task.reset();
    }

    void fire(unsigned long long expected)
    {
        {
            std::lock_guard<std::mutex> lock(mutex);
            if (!task || generation != expected)
            {
                return;
            }

            if (single)
            {
                task.reset();
            }
            else
            {
                // Keep the original cadence, coalescing any missed periods.
                const auto late  = Clock::now() - deadline;
                deadline        += interval * (late / interval + 1);
                if (!target.schedule(deadline, task))
                {
                    task.reset();
                }
            }
        }

        timeout();
    }
};

Timer::Timer(EventLoop& loop)
    : m_data(std::make_shared<Data>(loop))
    , timeout(m_data->timeout)
{
}

Timer::~Timer()
{
    stop();
    timeout.disconnectAll();
}

bool Timer::start(Milliseconds interval, bool singleShot)
{
    if (!validDelay(interval) || (!singleShot && interval.count() == 0))
    {
        return false;
    }

    std::lock_guard<std::mutex> lock(m_data->mutex);
    m_data->cancel();

    m_data->single   = singleShot;
    m_data->interval = interval;
    m_data->deadline = Clock::now() + interval;

    const auto          generation = m_data->generation;
    std::weak_ptr<Data> weak       = m_data;
    auto                task       = std::make_shared<EventLoop::Task>([weak, generation] {
        if (auto data = weak.lock())
        {
            data->fire(generation);
        }
    });

    if (!m_data->target.schedule(m_data->deadline, task))
    {
        return false;
    }

    m_data->task = task;

    return true;
}

void Timer::stop()
{
    std::lock_guard<std::mutex> lock(m_data->mutex);
    m_data->cancel();
}

bool Timer::isActive() const
{
    std::lock_guard<std::mutex> lock(m_data->mutex);
    return m_data->task && !m_data->target.isStopped();
}

bool Timer::isSingleShot() const
{
    std::lock_guard<std::mutex> lock(m_data->mutex);
    return m_data->single;
}

Milliseconds Timer::interval() const
{
    std::lock_guard<std::mutex> lock(m_data->mutex);
    return m_data->interval;
}

Milliseconds Timer::remainingTime() const
{
    std::lock_guard<std::mutex> lock(m_data->mutex);

    if (!m_data->task || m_data->target.isStopped())
    {
        return Milliseconds(-1);
    }

    const auto left = m_data->deadline - Clock::now();

    if (left <= Clock::duration::zero())
    {
        return Milliseconds::zero();
    }

    const auto whole = std::chrono::duration_cast<Milliseconds>(left);

    return whole < left ? whole + Milliseconds(1) : whole;
}

bool Timer::singleShot(Milliseconds delay, EventLoop& loop, EventLoop::Task task)
{
    return singleShot(delay, loop.handle(), std::move(task));
}

bool Timer::singleShot(Milliseconds delay, const EventLoop::Handle& target, EventLoop::Task task)
{
    if (!validDelay(delay) || !task)
    {
        return false;
    }

    return target.schedule(Clock::now() + delay, std::make_shared<EventLoop::Task>(std::move(task)));
}

bool Timer::singleShot(Milliseconds delay, const std::shared_ptr<Object>& context, EventLoop::Task task)
{
    if (!context || !validDelay(delay) || !task)
    {
        return false;
    }

    std::weak_ptr<Object> weak     = context;
    auto                  callback = std::make_shared<EventLoop::Task>([weak, task] {
        if (auto owner = weak.lock())
        {
            task();
        }
    });

    return context->schedule(Clock::now() + delay, callback);
}
} // namespace qotik
