/**
 * \file
 * \brief Fixed-size workers for queued computations.
 */

#ifndef QOTIK_CORE_THREAD_POOL_H
#define QOTIK_CORE_THREAD_POOL_H

#include <functional>
#include <memory>
#include <qotik/core/ClassMacros.h>
#include <qotik/core/Export.h>
#include <qotik/core/Task.h>
#include <thread>
#include <vector>

namespace qotik
{
template <typename T>
class Task;

/** \addtogroup events */
/** \{ */

/**
 * \brief Shares a FIFO work queue among a fixed number of worker threads.
 *
 * Use post() for ordinary callbacks and run() for C++20 results. Work may
 * finish out of order. Workers do not dispatch an EventLoop. Synchronize
 * shared data and keep referenced objects alive through completion.
 *
 * \code{.cpp}
 * qotik::ThreadPool pool(2);
 * std::atomic<int> count {0};
 * pool.post([&] { ++count; });
 * pool.waitForDone();
 * assert(count == 1);
 * \endcode
 */
class ThreadPool
{
public:
    /**
     * \brief Starts the workers and opens the queue.
     * \param count Maximum concurrency. Zero uses hardware concurrency with a minimum of one.
     * \throws std::system_error If the system cannot start a worker.
     */
    explicit QOTIK_EXPORT ThreadPool(unsigned count = 0);

    /**
     * \brief Discards queued work and waits for active callbacks to return.
     *
     * When destroyed by a worker, detaches the workers to avoid waiting on
     * itself. Shared queue storage then survives until the last worker exits.
     * Call waitForDone() before destruction to drain the queue and observe errors.
     */
    QOTIK_EXPORT ~ThreadPool();

    /** \brief Returns the fixed number of workers configured at construction. */
    unsigned threadCount() const
    {
        return static_cast<unsigned>(m_workers.size());
    }

    /**
     * \brief Submits one callback without waiting for a worker.
     * \param work Copyable operation invoked once unless discarded during shutdown.
     * \return False for an empty callback or a pool that has stopped.
     *
     * Any thread may post. A callback can start before post() returns.
     * Exceptions are reported by waitForDone(). Workers continue servicing the queue.
     */
    QOTIK_EXPORT bool post(std::function<void()> work);

    /**
     * \brief Submits a computation and returns its asynchronous result in C++20 and later.
     * \tparam Function Movable callable taking no arguments and returning a value or void.
     * \param function Operation moved into the queue. Capture shared data by value.
     * \return A Task that delivers the result or exception to its observer.
     *
     * Requires QOTIK_HAS_COROUTINES. Awaiting the result from a task that
     * selected an EventLoop returns to that loop. A stopped pool cancels
     * queued results. An operation already running cannot be interrupted.
     * \code{.cpp}
     * co_await mainLoop;
     * int value = co_await pool.run([] { return 6 * 7; });
     * \endcode
     */
    template <typename Function>
    auto run(Function function) -> Task<decltype(function())>;

    /**
     * \brief Waits until no worker is active and the queue is empty.
     * \throws std::logic_error If called by a worker of this pool.
     *
     * Rethrows the first pending post() exception and clears it. Concurrent
     * submissions may prolong the wait or start after this method returns.
     * Exceptions from run() belong to the returned task.
     */
    QOTIK_EXPORT void waitForDone();

    /**
     * \brief Permanently rejects new work and releases queued callbacks.
     *
     * May be called repeatedly, including from a worker. Active callbacks
     * finish normally. Call waitForDone() outside the pool to wait for them.
     */
    QOTIK_EXPORT void stop();

private:
    QOTIK_DISABLE_COPY_MOVE(ThreadPool)

    struct State;
    std::shared_ptr<State>   m_state;
    std::vector<std::thread> m_workers;
};

#if QOTIK_HAS_COROUTINES
template <typename Function>
auto ThreadPool::run(Function function) -> Task<decltype(function())>
{
    using Result = decltype(function());

    struct Job
    {
        typename Task<Result>::promise_type promise;
        Function                            work;

        explicit Job(Function&& callback)
            : work(std::move(callback))
        {
        }

        void execute()
        {
            if (promise.state->stop.stop_requested())
            {
                return;
            }

            try
            {
                if constexpr (std::is_void_v<Result>)
                {
                    work();
                    promise.return_void();
                }
                else
                {
                    promise.return_value(work());
                }
            }
            catch (...)
            {
                promise.unhandled_exception();
            }
        }
    };

    auto job = std::make_shared<Job>(std::move(function));
    job->promise.token();
    auto result = job->promise.get_return_object();
    post([job = std::move(job)] { job->execute(); });

    return result;
}
#endif

/** \} */
} // namespace qotik

#endif // QOTIK_CORE_THREAD_POOL_H
