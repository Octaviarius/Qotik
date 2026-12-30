/**
 * \file
 * \brief Monotonic interval measurement.
 */

#ifndef QOTIK_CORE_ELAPSED_TIMER_H
#define QOTIK_CORE_ELAPSED_TIMER_H

#include <chrono>

namespace qotik
{
/** \addtogroup events */
/** \{ */

/**
 * \brief Measures elapsed time without scheduling callbacks or running an event loop.
 *
 * The initial timer is invalid. Call start() before measuring a section of
 * code. Millisecond values are truncated, so a short operation can report zero.
 */
class ElapsedTimer
{
    using Clock = std::chrono::steady_clock;

public:
    /** \brief Begins a new measurement, replacing the previous starting point. */
    void start()
    {
        m_start = Clock::now();
        m_valid = true;
    }

    /** \brief Returns whole milliseconds since start(), or zero while invalid. */
    std::chrono::milliseconds elapsed() const
    {
        return m_valid ? std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - m_start) :
                         std::chrono::milliseconds::zero();
    }

    /**
     * \brief Starts the next measurement at the end of the current one.
     * \return Whole milliseconds in the previous interval, or zero on first use.
     */
    std::chrono::milliseconds restart()
    {
        const auto now      = Clock::now();
        const auto previous = m_valid ? now - m_start : Clock::duration::zero();

        m_start = now;
        m_valid = true;

        return std::chrono::duration_cast<std::chrono::milliseconds>(previous);
    }

    /** \brief Clears the measurement until the next start() or restart(). */
    void invalidate()
    {
        m_valid = false;
    }

    /** \brief Returns true when the timer has an active starting point. */
    bool isValid() const
    {
        return m_valid;
    }

private:
    Clock::time_point m_start {};
    bool              m_valid = false;
};

/** \} */
} // namespace qotik

#endif // QOTIK_CORE_ELAPSED_TIMER_H
