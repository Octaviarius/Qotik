#ifndef QOTIK_CORE_SIGNAL_BLOCKER_H
#define QOTIK_CORE_SIGNAL_BLOCKER_H

#include <qotik/core/Signal.h>

namespace qotik
{
class SignalBlocker
{
public:
    template <typename... Args>
    explicit SignalBlocker(Signal<Args...>& signal)
        : m_blocks(signal.m_state, &signal.m_state->blocks)
    {
        ++*m_blocks;
    }

    ~SignalBlocker()
    {
        --*m_blocks;
    }

private:
    QOTIK_DISABLE_COPY_MOVE(SignalBlocker)
    std::shared_ptr<std::atomic<unsigned>> m_blocks;
};
} // namespace qotik

#endif // QOTIK_CORE_SIGNAL_BLOCKER_H
