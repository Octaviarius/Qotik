/**
 * \file
 * \brief Scoped suppression of signal emissions.
 */

#ifndef QOTIK_CORE_SIGNAL_BLOCKER_H
#define QOTIK_CORE_SIGNAL_BLOCKER_H

#include <qotik/core/Signal.h>

namespace qotik
{
/** \addtogroup connections */
/** \{ */

/**
 * \brief Suppresses new emissions from a signal until the last nested blocker is destroyed.
 *
 * Blocking does not cancel callbacks that are already queued.
 *
 * The block applies to every thread emitting this signal. Suppressed
 * emissions are discarded and never replayed. A property can therefore
 * be updated silently while its change signal is blocked. Include
 * Property.h for the observable value in this example.
 *
 * \code{.cpp}
 * qotik::Property<int> level(1);
 * int lastReported = 0;
 * level.changed.connect([&](int value) { lastReported = value; });
 *
 * {
 *     qotik::SignalBlocker block(level.changed);
 *     level.setValue(2);
 * }
 *
 * assert(level.value() == 2);
 * assert(lastReported == 0);
 *
 * level.setValue(3);
 * assert(lastReported == 3);
 * \endcode
 */
class SignalBlocker
{
public:
    /**
     * \brief Starts suppressing emissions immediately.
     * \tparam Args Argument types of the signal.
     * \param signal Signal to block. Destruction of the blocker is safe if the signal expires first.
     */
    template <typename... Args>
    explicit SignalBlocker(Signal<Args...>& signal)
        : m_blocks(signal.m_state, &signal.m_state->blocks)
    {
        ++*m_blocks;
    }

    /** \brief Releases this block. Other active blockers still suppress the signal. */
    ~SignalBlocker()
    {
        --*m_blocks;
    }

private:
    QOTIK_DISABLE_COPY_MOVE(SignalBlocker)

    std::shared_ptr<std::atomic<unsigned>> m_blocks;
};

/** \} */
} // namespace qotik

#endif // QOTIK_CORE_SIGNAL_BLOCKER_H
