#ifndef QOTIK_CORE_TIMER_H
#define QOTIK_CORE_TIMER_H

#include <chrono>
#include <qotik/core/Signal.h>

namespace qotik
{
class QOTIK_EXPORT Timer
{
    struct Data;
    std::shared_ptr<Data> m_data;

public:
    explicit Timer(EventLoop& loop);
    ~Timer();

    Signal<>& timeout;
    bool      start(std::chrono::milliseconds interval, bool singleShot = false);
    bool      start(int milliseconds, bool singleShot = false)
    {
        return start(std::chrono::milliseconds(milliseconds), singleShot);
    }
    void                      stop();
    bool                      isActive() const;
    bool                      isSingleShot() const;
    std::chrono::milliseconds interval() const;

private:
    QOTIK_DISABLE_COPY_MOVE(Timer)
};
} // namespace qotik

#endif // QOTIK_CORE_TIMER_H
