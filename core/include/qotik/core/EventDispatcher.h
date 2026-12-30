/**
 * \file
 * \brief Integration of native event sources with the main loop.
 */
#pragma once

#include <chrono>

namespace qotik
{
/** \addtogroup events */
/** \{ */

/**
 * \brief Supplies native dispatch and interruptible waiting for one EventLoop.
 *
 * The loop owns the dispatcher. It calls processEvents() and waitUntil() on
 * its runner outside the queue lock. Exceptions from either stop the loop.
 * Implementations must preserve wakeups arriving before a wait begins.
 */
class EventDispatcher
{
public:
    /** \brief Releases wait resources after the last loop operation finishes. */
    virtual ~EventDispatcher() = default;

    /** \brief Dispatches a bounded batch without waiting. \return True if any work was delivered. */
    virtual bool processEvents() = 0;

    /**
     * \brief Waits for native input, a wakeup or a timer, whichever comes first.
     * \param deadline Absolute deadline, or time_point::max() for an indefinite wait.
     */
    virtual void waitUntil(std::chrono::steady_clock::time_point deadline) = 0;

    /**
     * \brief Interrupts a current or future wait from any thread.
     * May run under the queue lock. Never block or call back into the loop.
     */
    virtual void wakeUp() noexcept = 0;
};

/** \} */
} // namespace qotik
