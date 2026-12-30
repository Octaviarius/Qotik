/**
 * \file
 * \brief Task queues and cross-thread calls.
 */

#pragma once

#include <chrono>
#include <functional>
#include <future>
#include <memory>
#include <qotik/core/ClassMacros.h>
#include <qotik/core/Connection.h>
#include <qotik/core/EventDispatcher.h>
#include <qotik/core/Export.h>
#include <utility>

namespace qotik
{
namespace detail
{
    class Continuation;
} // namespace detail

/** \addtogroup events */
/** \{ */

/**
 * \brief Runs a FIFO task queue and timer deadlines on one thread.
 *
 * Many threads may post work before or during run(). Each loop can run only
 * once. Long tasks delay all other work on that loop. A handle obtained with
 * handle() can safely outlive the loop.
 *
 * Before run(), post() accepts work and isRunning() returns false.
 * During run(), one callback runs at a time. Before taking a task the
 * loop appends due timers to the ready queue in deadline order. If no
 * work is ready, it sleeps until the next deadline, a post or a stop
 * request. The thread constructing the loop need not be its runner.
 *
 * \par Shutdown
 * Calling stop() permanently closes the queue. It discards waiting
 * tasks, cancels timers and wakes blocked senders. Use Thread::join()
 * or an equivalent synchronization point to wait for the last running
 * callback to finish.
 *
 * \code{.cpp}
 * qotik::EventLoop loop;
 * int calls = 0;
 *
 * loop.post([&] {
 *     ++calls;
 *     loop.stop();
 * });
 *
 * loop.post([&] { ++calls; });
 * loop.run();
 *
 * assert(calls == 1);
 * \endcode
 */
class EventLoop
{
    struct State;

    // Keep the weak reference outside the closure so small argument packs
    // can use the inline storage provided by std::function.
    struct Delivery
    {
        std::weak_ptr<Connection::Record>        pending;
        std::function<void(Connection::Record&)> invoke;

        void operator()() const
        {
            auto record = pending.lock();

            if (record && record->isActive())
            {
                invoke(*record);
            }
        }
    };

    template <typename...>
    friend class Signal;

    using Clock = std::chrono::steady_clock;

public:
    /** \brief Copyable callback invoked with no arguments on the loop thread. */
    using Task = std::function<void()>;

    /**
     * \brief Non-owning endpoint for posting work and querying a loop from any thread.
     *
     * After the loop expires, isStopped() returns true and both delivery methods return false.
     */
    class Handle
    {
    public:
        /**
         * \brief Queues work without waiting for it to execute.
         * \param task Callback to enqueue. Captured references must survive delivery.
         * \return True if accepted. An empty task or stopped loop returns false.
         *
         * A successful post can still be cancelled by EventLoop::stop().
         *
         * Posting from a callback on this loop queues the task behind work
         * already waiting. Posting to another running thread allows the
         * callback to start before the posting thread returns. An exception
         * escaping the callback propagates through EventLoop::run().
         */
        QOTIK_EXPORT bool post(Task task) const;

        /**
         * \brief Queues work and waits for completion on a different thread.
         * \param task Callback to execute. Its exceptions propagate to the caller.
         * \return True after execution. Returns false for an empty task, an inactive loop or a cancelled call.
         * \throws std::logic_error For a self-wait or a cycle of blocking Qotik calls.
         *
         * The destination must already be running. Shutdown cancels a call
         * that is still waiting in the queue. If the destination has taken
         * the task, the sender waits for its result even during shutdown.
         * A thrown exception is rethrown on the sender and the destination
         * can continue processing work.
         *
         * \warning The wait has no timeout. Release locks needed by the destination before calling.
         */
        QOTIK_EXPORT bool invokeBlocking(Task task) const;

        /** \brief Returns true if this thread runs the destination loop and no stop has been requested. */
        QOTIK_EXPORT bool isCurrentThread() const;

        /** \brief Returns true while the destination loop runs and accepts work. */
        QOTIK_EXPORT bool isRunning() const;

        /**
         * \brief Returns true once the loop has received a stop request or expired.
         *
         * An idle loop that has never been run or stopped returns false
         * from both isStopped() and isRunning(). It can accept posts but
         * cannot service a blocking call yet.
         */
        QOTIK_EXPORT bool isStopped() const;

    private:
        friend class EventLoop;
        friend class Object;
        friend class Timer;
        friend class detail::Continuation;

        template <typename...>
        friend class Signal;

        QOTIK_EXPORT bool enqueue(Delivery delivery) const;
        QOTIK_EXPORT bool enqueue(const std::shared_ptr<Task>& task) const;

        explicit Handle(const std::shared_ptr<State>& state)
            : m_state(state)
        {
        }

        QOTIK_EXPORT bool    schedule(Clock::time_point deadline, const std::shared_ptr<Task>& task) const;
        QOTIK_EXPORT void    cancel(Clock::time_point deadline, const std::shared_ptr<Task>& task) const;
        std::weak_ptr<State> m_state;
    };

    /** \brief Creates an idle loop that accepts posts immediately. */
    QOTIK_EXPORT EventLoop();

    /** \brief Requests shutdown and cancels pending work. */
    QOTIK_EXPORT ~EventLoop();

    /**
     * \brief Attaches a native event source once, before running the loop.
     * \param source Dispatcher whose ownership transfers to the loop.
     * \throws std::logic_error For a null source or a running, stopped or configured loop.
     */
    QOTIK_EXPORT void installDispatcher(std::unique_ptr<EventDispatcher> source);

    /** \brief Returns a copyable, non-owning endpoint for this loop. */
    Handle handle() const
    {
        return Handle(m_state);
    }

    /**
     * \brief Queues a callback for execution on the loop thread.
     * \param task Work to submit, even before run() begins.
     * \return True if accepted. Returns false for an empty task or a stopped loop.
     * \see Handle::post()
     */
    bool post(Task task)
    {
        return handle().post(std::move(task));
    }

    /** \brief Returns true while run() is active and the loop accepts work. */
    bool isRunning() const
    {
        return handle().isRunning();
    }

    /** \brief Returns true if this thread is running the loop and shutdown has not begun. */
    bool isCurrentThread() const
    {
        return handle().isCurrentThread();
    }

    /**
     * \brief Returns true if the queue contains work or a timer is due at the time of the check.
     *
     * A timer with a future deadline and a task already taken by the
     * runner do not count as pending. The result is a snapshot. Another
     * thread may post or take a task before the caller acts on it.
     */
    QOTIK_EXPORT bool hasPendingEvents() const;

    /**
     * \brief Dispatches native input and one batch of ready tasks and due timers on the calling thread.
     * \return True if at least one queued job ran. Empty or stopped loops return false.
     * \throws std::logic_error If run() or processEvents() is already active on this loop.
     *
     * Call repeatedly to integrate an idle loop with an external main loop.
     * This method never waits for more work. New posts wait for the next batch.
     * Each callback runs to completion and can still block the caller.
     * During dispatch isCurrentThread() is true and Auto delivery is direct.
     * isRunning() remains false and blocking submissions are rejected.
     *
     * Calling stop() discards the rest of the batch. An uncaught exception
     * stops the loop and propagates to the caller, as it does in run().
     */
    QOTIK_EXPORT bool processEvents();

    /**
     * \brief Processes tasks and timers on the calling thread until stopped.
     * \return The first requested exit code. Calling run() after stop() returns that code immediately.
     * \throws std::logic_error If run() or processEvents() is already active on this loop.
     *
     * An uncaught asynchronous task exception stops the loop and propagates to the caller.
     * Blocking calls propagate exceptions to their senders instead.
     */
    QOTIK_EXPORT int run();

    /**
     * \brief Requests shutdown and wakes the loop and any cancelled blocking callers.
     * \param exitCode Value returned by run(). Subsequent stop requests preserve the first value.
     *
     * A task already taken by the loop can finish. Further posts are rejected.
     *
     * Call stop() from the final queued task when earlier tasks must run
     * first. Calling stop() immediately after posting that task can cancel
     * it before the loop gets a chance to execute it.
     */
    QOTIK_EXPORT void stop(int exitCode = 0);

private:
    QOTIK_DISABLE_COPY_MOVE(EventLoop)

    friend class Thread;
    friend class Object;

    int                    run(std::promise<void>* started);
    std::shared_ptr<State> m_state;
};

/** \} */
} // namespace qotik
