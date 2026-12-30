#include <algorithm>
#include <condition_variable>
#include <list>
#include <mutex>
#include <qotik/core/ThreadPool.h>
#include <stdexcept>
#include <utility>

namespace qotik
{
namespace
{
    thread_local const void* currentPool = nullptr;
} // namespace

struct ThreadPool::State
{
    std::mutex                       mutex;
    std::condition_variable          ready;
    std::condition_variable          idle;
    std::list<std::function<void()>> queue;
    std::exception_ptr               error;
    unsigned                         active  = 0;
    bool                             stopped = false;

    void run()
    {
        currentPool = this;

        for (;;)
        {
            std::function<void()> work;

            {
                std::unique_lock<std::mutex> lock(mutex);
                ready.wait(lock, [&] { return stopped || !queue.empty(); });

                if (stopped)
                {
                    currentPool = nullptr;
                    return;
                }

                work.swap(queue.front());
                queue.pop_front();
                ++active;
            }

            try
            {
                work();
            }
            catch (...)
            {
                std::lock_guard<std::mutex> lock(mutex);

                if (!error)
                {
                    error = std::current_exception();
                }
            }

            // Destroy captures and publish results before reporting an idle pool.
            work = {};

            {
                std::lock_guard<std::mutex> lock(mutex);
                --active;

                if (!active && queue.empty())
                {
                    idle.notify_all();
                }
            }
        }
    }
};

ThreadPool::ThreadPool(unsigned count)
    : m_state(std::make_shared<State>())
{
    if (!count)
    {
        count = (std::max)(1u, std::thread::hardware_concurrency());
    }

    m_workers.reserve(count);

    try
    {
        for (unsigned i = 0; i < count; ++i)
        {
            m_workers.emplace_back(&State::run, m_state);
        }
    }
    catch (...)
    {
        stop();

        for (auto& worker : m_workers)
        {
            worker.join();
        }

        throw;
    }
}

ThreadPool::~ThreadPool()
{
    stop();

    for (auto& worker : m_workers)
    {
        if (currentPool == m_state.get())
        {
            worker.detach();
        }
        else
        {
            worker.join();
        }
    }
}

bool ThreadPool::post(std::function<void()> work)
{
    if (!work)
    {
        return false;
    }

    {
        std::lock_guard<std::mutex> lock(m_state->mutex);

        if (m_state->stopped)
        {
            return false;
        }

        m_state->queue.push_back(std::move(work));
    }

    m_state->ready.notify_one();
    return true;
}

void ThreadPool::waitForDone()
{
    auto state = m_state;

    if (currentPool == state.get())
    {
        throw std::logic_error("A worker cannot wait for its own pool");
    }

    std::exception_ptr error;

    {
        std::unique_lock<std::mutex> lock(state->mutex);
        state->idle.wait(lock, [&] { return state->queue.empty() && !state->active; });
        std::swap(error, state->error);
    }

    if (error)
    {
        std::rethrow_exception(error);
    }
}

void ThreadPool::stop()
{
    auto                   state = m_state;
    decltype(state->queue) discarded;

    {
        std::lock_guard<std::mutex> lock(state->mutex);
        state->stopped = true;
        discarded.swap(state->queue);
    }

    state->ready.notify_all();
    state->idle.notify_all();
}
} // namespace qotik
