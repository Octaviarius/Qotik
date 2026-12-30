/**
 * \file
 * \brief Receivers bound to an event loop.
 */

#ifndef QOTIK_CORE_OBJECT_H
#define QOTIK_CORE_OBJECT_H

#include <atomic>
#include <cstddef>
#include <mutex>
#include <qotik/core/Event.h>
#include <qotik/core/EventLoop.h>

namespace qotik
{
class Thread;

/** \addtogroup events */
/** \{ */

/**
 * \brief Binds a receiver to a loop and supports transferring pending work.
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
        : m_route(std::make_shared<Route>(loop))
    {
    }

    /** \brief Destroys the receiver. Pending deliveries skip an expired receiver. */
    virtual ~Object() = default;

    /**
     * \brief Transfers this receiver and its pending work to another loop.
     * \param destination Live event loop that should handle future deliveries.
     * \return True on success, including an unchanged live destination. False
     * if either loop has stopped, a delivery is in progress, a blocking call
     * has reserved the receiver, or the source is processing a manual batch.
     *
     * Call from any thread. A successful move appends pending object-bound
     * slots and events in FIFO order and preserves single-shot deadlines.
     * A busy receiver remains on its original loop. Retry after the callback
     * returns. Avoid spinning inside that callback.
     *
     * Explicit loop subscriptions, ordinary timers and previously obtained
     * handles keep their original destination. Direct slots always execute on
     * the emitting thread and need external synchronization.
     */
    QOTIK_EXPORT bool moveToThread(EventLoop& destination);

    /**
     * \brief Transfers the receiver to a worker's event loop.
     * \param destination Worker whose loop will receive pending and future work.
     * \return The result of moving to the worker's loop. An idle worker may
     * accept work before start() and will dispatch it once started.
     */
    QOTIK_EXPORT bool moveToThread(Thread& destination);

    /** \brief Returns a non-owning snapshot of the current loop. A later move leaves this handle unchanged. */
    EventLoop::Handle eventLoop() const
    {
        return m_route->handle();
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

        return enqueue(m_route, [target, event] {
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

    friend class EventLoop;
    friend class Timer;

    template <typename...>
    friend class Signal;

    struct Route
    {
        explicit Route(EventLoop& owner)
            : loop(owner.handle())
        {
        }

        EventLoop::Handle handle() const
        {
            std::lock_guard<std::mutex> lock(mutex);
            return loop;
        }

        mutable std::mutex    mutex;
        EventLoop::Handle     loop;
        std::atomic<unsigned> active {0};

        // Protected by the owning event loop's queue mutex.
        std::size_t position      = 0;
        std::size_t timerPosition = 0;
    };

    // The reservation covers synchronous calls without holding a lock across user code.
    struct Reservation
    {
        explicit Reservation(Route& route)
            : active(route.active)
        {
            ++active;
        }

        ~Reservation()
        {
            --active;
        }

        std::atomic<unsigned>& active;
    };

    static QOTIK_EXPORT bool enqueue(const std::shared_ptr<Route>& route, EventLoop::Delivery delivery);
    static QOTIK_EXPORT bool enqueue(const std::shared_ptr<Route>& route, EventLoop::Task task);
    QOTIK_EXPORT bool        schedule(std::chrono::steady_clock::time_point   deadline,
                                      const std::shared_ptr<EventLoop::Task>& task);

    std::shared_ptr<Route> m_route;
};

/** \} */
} // namespace qotik

#endif // QOTIK_CORE_OBJECT_H
