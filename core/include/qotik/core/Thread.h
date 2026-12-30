/**
 * \file
 * \brief Worker thread ownership and shutdown.
 */

#ifndef QOTIK_CORE_THREAD_H
#define QOTIK_CORE_THREAD_H

#include <qotik/core/EventLoop.h>
#include <thread>

namespace qotik
{
/** \addtogroup events */
/** \{ */

/**
 * \brief Owns a single-use worker thread and its event loop.
 *
 * Call start() and join() from the owning thread. Any thread can request stop().
 * Use an explicit join() to observe exceptions raised by worker callbacks.
 *
 * The worker calls EventLoop::run() on a new thread. Posting work to
 * eventLoop() before start() prepares the initial queue. A blocking call
 * requires the loop to be running. After shutdown, create a new Thread
 * to perform another run.
 *
 * \par Waiting for a result
 * The caller below waits for the worker to write the result. Calling stop()
 * after invokeBlocking() returns ensures that shutdown cannot discard
 * the calculation before it runs.
 *
 * \code{.cpp}
 * qotik::Thread worker;
 * auto destination = worker.eventLoop().handle();
 * int result = 0;
 *
 * worker.start();
 * const bool ran = destination.invokeBlocking([&] { result = 6 * 7; });
 *
 * worker.stop();
 * worker.join();
 *
 * assert(ran && result == 42);
 * \endcode
 */
class Thread
{
public:
    /** \brief Creates an idle worker. Its event loop can accept tasks before start(). */
    QOTIK_EXPORT Thread();

    /**
     * \brief Requests shutdown and joins without rethrowing worker errors.
     *
     * When destroyed on the worker itself, detaches the thread to avoid a self-join.
     * The worker retains its loop until the current callback returns.
     */
    QOTIK_EXPORT ~Thread();

    /**
     * \brief Returns the worker's loop for posting tasks and binding receivers.
     *
     * The worker owns the loop. Use EventLoop::handle() when a producer
     * can outlive the worker. Calling EventLoop::run() on this reference
     * would compete with start() for the same loop.
     */
    EventLoop& eventLoop()
    {
        return *m_loop;
    }

    /**
     * \brief Starts the worker and waits for the loop to register its thread.
     * \throws std::logic_error If the worker was started or stopped previously.
     * \throws std::system_error If the native thread cannot be created.
     *
     * A task posted before start() may already have run by the time
     * start() returns. Initialize all state used by those tasks first.
     */
    QOTIK_EXPORT void start();

    /**
     * \brief Requests loop shutdown without waiting for the worker to exit.
     *
     * Waiting tasks are cancelled. Calling stop() before start() makes
     * the worker permanently unavailable. Repeated calls are safe.
     */
    void stop()
    {
        m_loop->stop();
    }

    /**
     * \brief Waits for the worker to exit and rethrows any uncaught callback exception.
     *
     * Call stop() first unless another task will stop the loop. Joining an idle
     * or already joined thread has no effect.
     * \throws std::logic_error If called by this worker.
     */
    QOTIK_EXPORT void join();

    /** \brief Returns true while the worker's loop is running and has no stop request. */
    bool isRunning() const
    {
        return m_loop->isRunning();
    }

private:
    QOTIK_DISABLE_COPY_MOVE(Thread)

    std::shared_ptr<EventLoop> m_loop;
    std::future<int>           m_result;
    std::thread                m_thread;
};

/** \} */
} // namespace qotik

#endif // QOTIK_CORE_THREAD_H
