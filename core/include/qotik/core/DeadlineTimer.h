/**
 * \file
 * \brief Monotonic timeout budgets.
 */

#ifndef QOTIK_CORE_DEADLINE_TIMER_H
#define QOTIK_CORE_DEADLINE_TIMER_H

#include <chrono>
#include <limits>

namespace qotik
{
/** \addtogroup events */
/** \{ */

/**
 * \brief Tracks one timeout across several operations using a steady clock.
 *
 * Pass remainingTime() to successive waits to share one budget. Copying a
 * timer preserves the deadline. The default timer is already expired.
 */
class DeadlineTimer
{
    using Clock = std::chrono::steady_clock;

public:
    /**
     * \brief Sets a deadline relative to construction.
     * \param milliseconds Timeout in milliseconds. Nonpositive values expire immediately.
     */
    explicit DeadlineTimer(int milliseconds = 0)
    {
        setRemainingTime(std::chrono::milliseconds(milliseconds));
    }

    /**
     * \brief Starts a new timeout relative to the current instant.
     * \param timeout Duration to wait. Values above INT_MAX milliseconds are clamped.
     * Zero and negative durations expire immediately.
     */
    void setRemainingTime(std::chrono::milliseconds timeout)
    {
        const auto limit = std::chrono::milliseconds((std::numeric_limits<int>::max)());

        if (timeout > limit)
        {
            timeout = limit;
        }

        m_deadline = Clock::now() + (timeout.count() > 0 ? timeout : std::chrono::milliseconds::zero());
    }

    /** \brief Returns true once the deadline is reached, even if no event loop is running. */
    bool hasExpired() const
    {
        return Clock::now() >= m_deadline;
    }

    /**
     * \brief Returns the time left for a blocking operation.
     * \return Zero after expiration. Positive fractions round up to one more millisecond.
     */
    std::chrono::milliseconds remainingTime() const
    {
        const auto left = m_deadline - Clock::now();

        if (left <= Clock::duration::zero())
        {
            return std::chrono::milliseconds::zero();
        }

        const auto whole = std::chrono::duration_cast<std::chrono::milliseconds>(left);

        return whole < left ? whole + std::chrono::milliseconds(1) : whole;
    }

private:
    Clock::time_point m_deadline;
};

/** \} */
} // namespace qotik

#endif // QOTIK_CORE_DEADLINE_TIMER_H
