#ifndef QOTIK_CORE_OBJECT_H
#define QOTIK_CORE_OBJECT_H

#include <qotik/core/Event.h>
#include <qotik/core/EventLoop.h>

namespace qotik
{
class Object : public std::enable_shared_from_this<Object>
{
public:
    explicit Object(EventLoop& loop)
        : m_loop(loop.handle())
    {
    }
    virtual ~Object() = default;
    EventLoop::Handle eventLoop() const
    {
        return m_loop;
    }

    bool postEvent(std::shared_ptr<Event> event)
    {
        if (!event)
        {
            return false;
        }
        std::weak_ptr<Object> target = shared_from_this();
        return m_loop.post([target, event] {
            if (auto receiver = target.lock())
            {
                receiver->event(*event);
            }
        });
    }

protected:
    virtual void event(const Event&)
    {
    }

private:
    QOTIK_DISABLE_COPY_MOVE(Object)
    EventLoop::Handle m_loop;
};
} // namespace qotik

#endif // QOTIK_CORE_OBJECT_H
