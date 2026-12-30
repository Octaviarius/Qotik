/**
 * \file
 * \brief One-shot and periodic timers.
 */

#ifndef QOTIK_CORE_TIMER_H
#define QOTIK_CORE_TIMER_H

#include <chrono>
#include <qotik/core/Signal.h>

namespace qotik
{
/** \addtogroup events */
/** \{ */

/**
 * \brief Schedules timeouts on an existing event loop using a monotonic clock.
 *
 * A timer needs no dedicated thread. A busy loop may deliver a timeout late.
 * Periodic timers skip missed intervals and keep their original cadence.
 *
 * The first deadline is measured from start(), even when the event loop
 * has yet to run. A periodic timer schedules its next deadline before
 * emitting timeout. A direct slot can safely stop or restart it. For a
 * delay measured from the end of each callback, restart a single-shot
 * timer at the end of that callback.
 *
 * \par Deferring work until the loop runs
 * A zero-delay single shot queues one timeout without calling the slot
 * inside start(). The timer must stay alive until delivery.
 *
 * \code{.cpp}
 * qotik::EventLoop loop;
 * qotik::Timer timer(loop);
 * timer.timeout.connect([&] { loop.stop(); });
 *
 * const bool scheduled = timer.start(0, true);
 * assert(scheduled && timer.isActive());
 *
 * loop.run();
 * assert(!timer.isActive());
 * \endcode
 */
class Timer
{
    struct Data;

    std::shared_ptr<Data> m_data;

public:
    /**
     * \brief Creates an inactive timer.
     * \param loop Loop that will emit timeout. The timer does not own it.
     */
    explicit QOTIK_EXPORT Timer(EventLoop& loop);

    /** \brief Cancels pending timeouts and disconnects all subscribers. */
    QOTIK_EXPORT ~Timer();

    /**
     * \brief Fires on the loop thread. A one-shot timer is inactive before its slots run.
     *
     * The signal follows the delivery policy of each connection. A
     * queued slot may run later on a different thread. Blocking the
     * signal suppresses notifications while the periodic schedule continues.
     */
    Signal<>& timeout;

    /**
     * \brief Starts or restarts the timer and invalidates earlier pending timeouts.
     * \param interval Delay in milliseconds, at most the maximum value of an int.
     * \param singleShot Use true for one timeout. Zero delay is valid only in this mode.
     * \return True on success. A negative, excessive or zero repeating interval leaves the previous schedule
     * unchanged. A stopped or expired loop rejects the new schedule.
     *
     * Restarting replaces the deadline even when the interval is unchanged.
     * A valid delay updates interval() and isSingleShot() before scheduling.
     * If the loop rejects the schedule, isActive() returns false.
     */
    QOTIK_EXPORT bool start(std::chrono::milliseconds interval, bool singleShot = false);

    /**
     * \brief Schedules a timeout using an integer delay.
     * \param milliseconds Delay in milliseconds. Use a positive value for a periodic timer.
     * \param singleShot Use true to stop after the first timeout.
     * \return True if the loop accepted the schedule.
     */
    bool start(int milliseconds, bool singleShot = false)
    {
        return start(std::chrono::milliseconds(milliseconds), singleShot);
    }

    /**
     * \brief Cancels the current schedule, including callbacks waiting in the ready queue.
     *
     * A timeout that has already started can finish. Repeated calls are safe.
     *
     * Stopping leaves interval() and isSingleShot() unchanged. It cannot
     * recall a slot already queued by an earlier timeout emission. Use
     * Connection::disconnect() to suppress that pending delivery.
     */
    QOTIK_EXPORT void stop();

    /** \brief Returns true if a schedule exists and its loop still accepts work. */
    QOTIK_EXPORT bool isActive() const;

    /** \brief Returns true if the configured timer stops after one timeout. */
    QOTIK_EXPORT bool isSingleShot() const;

    /** \brief Returns the configured interval, initially zero milliseconds. */
    QOTIK_EXPORT std::chrono::milliseconds interval() const;

private:
    QOTIK_DISABLE_COPY_MOVE(Timer)
};

/** \} */
} // namespace qotik

#endif // QOTIK_CORE_TIMER_H
