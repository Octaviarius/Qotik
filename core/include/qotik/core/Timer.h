#ifndef QOTIK_CORE_TIMER_H
#define QOTIK_CORE_TIMER_H

#include <chrono>
#include <qotik/core/Signal.h>

namespace qotik
{
class Timer
{
    struct Data;
    std::shared_ptr<Data> m_data;

public:
    explicit QOTIK_EXPORT Timer(EventLoop& loop);
    QOTIK_EXPORT ~Timer();

    Signal<>&         timeout;
    QOTIK_EXPORT bool start(std::chrono::milliseconds interval, bool singleShot = false);
    bool              start(int milliseconds, bool singleShot = false)
    {
        return start(std::chrono::milliseconds(milliseconds), singleShot);
    }
    QOTIK_EXPORT void stop();
    QOTIK_EXPORT bool isActive() const;
    QOTIK_EXPORT bool isSingleShot() const;
    QOTIK_EXPORT std::chrono::milliseconds interval() const;

private:
    QOTIK_DISABLE_COPY_MOVE(Timer)
};
} // namespace qotik

#endif // QOTIK_CORE_TIMER_H
