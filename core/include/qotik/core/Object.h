/**
 * \file
 * \brief Receivers bound to an event loop.
 */

#ifndef QOTIK_CORE_OBJECT_H
#define QOTIK_CORE_OBJECT_H

#include <qotik/core/Event.h>
#include <qotik/core/EventLoop.h>

namespace qotik
{
/** \addtogroup events */
/** \{ */

/**
 * \brief Binds an event receiver to one loop for its lifetime.
 *
 * Use a shared pointer when posting events or connecting a tracked member
 * function. Pending deliveries keep only a weak reference to the receiver.
 *
 * Construct the receiver with std::make_shared before posting an event.
 * The loop retains the event payload until delivery or cancellation.
 * A receiver that expires while the event waits in the queue is skipped.
 *
 * \code{.cpp}
 * struct Reader : qotik::Object
 * {
 *     using qotik::Object::Object;
 *
 *     void event(const qotik::Event& message) override
 *     {
 *         lastType = message.type();
 *     }
 *
 *     int lastType = 0;
 * };
 *
 * qotik::EventLoop loop;
 * auto reader = std::make_shared<Reader>(loop);
 * reader->postEvent(std::make_shared<qotik::Event>(42));
 *
 * loop.post([&] { loop.stop(); });
 * loop.run();
 *
 * assert(reader->lastType == 42);
 * \endcode
 */
class Object : public std::enable_shared_from_this<Object>
{
public:
    /**
     * \brief Binds the receiver to a loop without owning it.
     * \param loop Destination for posted events and automatic signal delivery.
     */
    explicit Object(EventLoop& loop)
        : m_loop(loop.handle())
    {
    }

    /** \brief Destroys the receiver. Pending deliveries skip an expired receiver. */
    virtual ~Object() = default;

    /** \brief Returns a non-owning handle to the receiver's loop. */
    EventLoop::Handle eventLoop() const
    {
        return m_loop;
    }

    /**
     * \brief Queues an event for delivery on the receiver's loop.
     * \param event Event to retain until delivery or cancellation.
     * \return True if the loop accepted the event. A null event or stopped loop returns false.
     * \throws std::bad_weak_ptr If a non-null event is posted without shared ownership of this receiver.
     *
     * Delivery is asynchronous even when called from the receiver's own
     * thread. Avoid modifying the payload after posting it. A successful
     * return means the event entered the queue, where it remains subject
     * to cancellation by EventLoop::stop().
     */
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
    /**
     * \brief Handles a posted event on the loop thread. The default implementation ignores it.
     *
     * Override this method to inspect Event::type(). The reference is valid for the duration of the call.
     */
    virtual void event(const Event&)
    {
    }

private:
    QOTIK_DISABLE_COPY_MOVE(Object)

    EventLoop::Handle m_loop;
};

/** \} */
} // namespace qotik

#endif // QOTIK_CORE_OBJECT_H
