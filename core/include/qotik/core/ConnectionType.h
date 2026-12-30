/**
 * \file
 * \brief Delivery policies for signal connections.
 */

#ifndef QOTIK_CORE_CONNECTION_TYPE_H
#define QOTIK_CORE_CONNECTION_TYPE_H

namespace qotik
{
/** \addtogroup connections */
/** \{ */

/**
 * \brief Selects the execution thread and whether the caller waits for delivery.
 *
 * The policy applies to each subscription. A single signal can have
 * direct observers and observers on several loops. The overload taking
 * only a callable always uses Direct. Overloads with a destination loop
 * or an Object receiver default to Auto.
 *
 * \par Choosing a policy
 * Use Queued to defer work even from inside a receiver callback.
 * Use BlockingQueued only when the caller must observe a completed
 * operation on another running thread. The latter can block indefinitely
 * if user code prevents the other thread from processing its queue.
 */
enum class ConnectionType
{
    /**
     * \brief Call immediately on the destination loop thread and queue the call otherwise.
     *
     * The thread check happens at emission time. Until the destination
     * enters EventLoop::run(), emissions wait in its queue.
     */
    Auto,

    /**
     * \brief Run synchronously on the emitting thread. The caller must synchronize shared state.
     *
     * The receiver's event loop may be idle or stopped. The slot can
     * reenter the emitter before the signal call returns.
     */
    Direct,

    /**
     * \brief Always enqueue the call, even when emitting from the destination thread.
     *
     * The queue holds copies of the arguments. Disconnecting before the
     * call is dispatched prevents the slot from running.
     */
    Queued,

    /**
     * \brief Wait for execution on another running loop. An inactive destination skips the call.
     *
     * An exception raised by the slot propagates back to the emitter.
     * A self-wait or a cycle of blocking calls throws std::logic_error.
     * \see EventLoop::Handle::invokeBlocking()
     */
    BlockingQueued
};

/** \} */
} // namespace qotik

#endif // QOTIK_CORE_CONNECTION_TYPE_H
