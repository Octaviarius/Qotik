/**
 * \file
 * \brief Typed signals with direct and queued delivery.
 */

#pragma once

#include <algorithm>
#include <cstddef>
#include <mutex>
#include <qotik/core/ClassMacros.h>
#include <qotik/core/Connection.h>
#include <qotik/core/ConnectionType.h>
#include <qotik/core/Object.h>
#include <type_traits>
#include <utility>
#include <vector>

namespace qotik
{
/** \addtogroup connections */
/** \{ */

/**
 * \brief Invokes a set of slots in subscription order or posts them to their destination loops.
 * \tparam Args Parameter types shared by the signal and its slots.
 *
 * A signal snapshots connections before calling user code. A slot may connect,
 * disconnect or emit recursively. New slots join the next emission. Concurrent
 * emissions can run direct callbacks simultaneously. Synchronize shared state.
 *
 * Each connect() call adds an independent subscription, even for the same
 * callable. Store a Connection to remove one subscription later, or a
 * ScopedConnection to tie it to a scope. Discarding a Connection leaves
 * the subscription active. The signal, a tracked receiver or a destination
 * loop can end the subscription independently of the handle.
 *
 * \par Mixing direct and queued delivery
 * The direct slot runs before the signal call returns. The queued slot
 * runs when the loop processes its queue. Different loops progress
 * independently, so subscription order determines the order of submission
 * but cannot guarantee the order in which those slots finish.
 *
 * \code{.cpp}
 * qotik::EventLoop loop;
 * qotik::Signal<int> sample;
 * int latest = 0;
 *
 * sample.connect([&](int value) { latest = value; });
 * sample.connect(loop, [&](int value) { loop.stop(value); }, qotik::ConnectionType::Queued);
 *
 * sample(7);
 * assert(latest == 7);
 * const int result = loop.run();
 *
 * assert(result == 7);
 * \endcode
 *
 * \see ConnectionType, SignalBlocker
 */
template <typename... Args>
class Signal
{
public:
    /**
     * \brief Copyable callable compatible with the signal's parameter types.
     *
     * The signal holds the callable by value. Capturing a shared pointer
     * keeps its object alive while the callable is retained. Use a tracked
     * member function connection to avoid extending the receiver's lifetime.
     */
    using Slot = std::function<void(Args...)>;

    /** \brief Creates an unblocked signal without subscribers. */
    Signal()
        : m_state(std::make_shared<State>())
    {
    }

    /** \brief Disconnects all slots. Pending deliveries skip disconnected subscriptions. */
    ~Signal()
    {
        disconnectAll();
    }

    /**
     * \brief Subscribes a function or lambda for synchronous delivery on the emitting thread.
     * \param slot Callback to store. Manage the lifetime of any captured references.
     * \return A connection handle, or an empty handle for an empty callback.
     *
     * The emitter waits for this slot to return before visiting the next
     * subscription. Use this overload when the slot can run on any thread
     * that might emit the signal. No event loop is required.
     */
    Connection connect(Slot slot)
    {
        return subscribe(std::move(slot), {});
    }

    /**
     * \brief Subscribes a callback with an explicit destination loop.
     * \param loop Destination for queued calls. Direct delivery ignores loop lifetime.
     * \param slot Callback to store. Capturing a raw pointer does not extend its lifetime.
     * \param type Delivery policy, evaluated on every emission.
     * \return A connection handle, or an empty handle if the slot or destination is unavailable.
     *
     * Queued calls copy arguments, including values passed by reference. Raw pointers remain non-owning.
     *
     * With ConnectionType::Auto, a loop that has not started yet queues
     * the call for its first run. ConnectionType::BlockingQueued requires
     * a running destination and skips the call if the loop is idle. Both
     * policies stop delivering once the destination has stopped.
     *
     * \warning A blocking emission on the destination thread throws
     * std::logic_error. Avoid holding a lock that the slot will need.
     */
    Connection connect(EventLoop& loop, Slot slot, ConnectionType type = ConnectionType::Auto)
    {
        return subscribeToLoop(loop.handle(), std::move(slot), {}, type);
    }

    /**
     * \brief Runs a callable while its context is alive.
     * \param context Object supplying the destination loop and lifetime.
     * \param slot Callback to run with a temporary strong reference to the context.
     * \param type Delivery policy. Auto uses the context's event loop.
     * \return An active connection, or an empty handle for an unavailable destination or empty slot.
     *
     * The connection stores a weak reference. Avoid capturing the context by
     * shared pointer in the lambda if its destruction should cancel delivery.
     * Unrelated references captured by the lambda remain the caller's responsibility.
     */
    Connection connect(const std::shared_ptr<Object>& context, Slot slot, ConnectionType type = ConnectionType::Auto)
    {
        return subscribeContext(context, std::move(slot), type, false);
    }

    /**
     * \brief Runs a callable once if the context survives until delivery.
     * \param context Object whose lifetime limits the subscription.
     * \param slot Callback to execute at most once.
     * \param type Delivery policy for the context's loop.
     * \return A handle for early cancellation, empty for an invalid context, slot or destination.
     */
    Connection connectOnce(const std::shared_ptr<Object>& context,
                           Slot                           slot,
                           ConnectionType                 type = ConnectionType::Auto)
    {
        return subscribeContext(context, std::move(slot), type, true);
    }

    /**
     * \brief Tracks a receiver derived from Object and uses its event loop.
     * \tparam T Receiver type derived from Object.
     * \tparam Method Compatible member function pointer type.
     * \param receiver Shared receiver. The subscription retains only a weak reference.
     * \param method Member function invoked while the receiver is alive.
     * \param type Delivery policy. Auto uses the actual emitting thread.
     * \return A connection handle, or an empty handle for a null receiver, null method or unavailable loop.
     *
     * Queued calls follow a successful Object::moveToThread(), including
     * calls already waiting for delivery. Releasing the last
     * owner before a queued call begins prevents the method from running.
     * Once the method starts, the receiver stays alive until it returns.
     *
     * \see Object::postEvent()
     */
    template <typename T, typename Method>
    typename std::enable_if<std::is_base_of<Object, T>::value && std::is_member_function_pointer<Method>::value,
                            Connection>::type
        connect(const std::shared_ptr<T>& receiver, Method method, ConnectionType type = ConnectionType::Auto)
    {
        if (!receiver || !method)
        {
            return {};
        }

        std::weak_ptr<T> weak = receiver;

        return subscribeTracked(
            receiver->m_route,
            [weak, method](Args... args) {
                if (auto target = weak.lock())
                {
                    ((*target).*method)(args...);
                }
            },
            [weak] { return weak.expired(); },
            type);
    }

    /**
     * \brief Tracks a receiver that does not derive from Object and calls it directly.
     * \tparam T Receiver type independent of Object.
     * \tparam Method Compatible member function pointer type.
     * \param receiver Shared receiver. Only an active invocation retains a strong reference.
     * \param method Member function to invoke on the emitting thread.
     * \return A connection handle, or an empty handle for a null receiver or method.
     *
     * The receiver's lifetime is checked on each emission. If another thread
     * can emit concurrently, protect the receiver's mutable state. To select
     * a destination loop explicitly, use the loop and callback overload.
     */
    template <typename T, typename Method>
    typename std::enable_if<!std::is_base_of<Object, T>::value, Connection>::type connect(
        const std::shared_ptr<T>& receiver,
        Method                    method)
    {
        if (!receiver || !method)
        {
            return {};
        }

        std::weak_ptr<T> weak = receiver;

        return subscribe(
            [weak, method](Args... args) {
                if (auto target = weak.lock())
                {
                    ((*target).*method)(args...);
                }
            },
            [weak] { return weak.expired(); });
    }

    /**
     * \brief Subscribes a direct slot for at most one call.
     * \param slot Callback to run on the first emitting thread that claims it.
     * \return A handle for early cancellation, or an empty handle for an empty slot.
     *
     * The connection is removed before invoking user code. Concurrent and recursive
     * emissions cannot invoke it twice, even if the callback throws.
     */
    Connection connectOnce(Slot slot)
    {
        return subscribe(std::move(slot), {}, true);
    }

    /**
     * \brief Subscribes a slot until its first delivery on the selected thread.
     * \param loop Destination for queued calls.
     * \param slot Callback to invoke once.
     * \param type Delivery policy evaluated for each emission.
     * \return A cancellable handle, empty if the slot or destination is unavailable.
     *
     * A queued subscription remains active until delivery. Disconnecting it
     * before the loop dispatches the first call cancels all pending calls.
     */
    Connection connectOnce(EventLoop& loop, Slot slot, ConnectionType type = ConnectionType::Auto)
    {
        return subscribeToLoop(loop.handle(), std::move(slot), {}, type, true);
    }

    /**
     * \brief Returns the number of active subscriptions at the time of the check.
     *
     * Expired receivers and stopped destinations are excluded. Each subscription
     * counts separately, even if several refer to the same callable.
     */
    std::size_t connectionCount() const
    {
        std::lock_guard<std::mutex> lock(m_state->mutex);

        return std::count_if(m_state->entries.begin(), m_state->entries.end(), [](const std::shared_ptr<Entry>& entry) {
            return entry && entry->isActive();
        });
    }

    /** \brief Returns true if any subscription is active, even while emissions are blocked. */
    bool hasConnections() const
    {
        std::lock_guard<std::mutex> lock(m_state->mutex);

        return std::any_of(m_state->entries.begin(), m_state->entries.end(), [](const std::shared_ptr<Entry>& entry) {
            return entry && entry->isActive();
        });
    }

    /**
     * \brief Disconnects all current slots. Future subscriptions are unaffected.
     *
     * An earlier slot may call this function to skip the remaining slots
     * in the current emission. It does not wait for concurrent invocations
     * already in progress. Outstanding handles report a disconnected state.
     */
    void disconnectAll()
    {
        Entries retired;

        {
            std::lock_guard<std::mutex> lock(m_state->mutex);
            retired.swap(m_state->entries);
            m_state->holes = 0;
            m_state->snapshot.reset();

            for (const auto& entry : retired)
            {
                if (entry)
                {
                    entry->connected = false;
                }
            }
        }
    }

    /** \brief Returns true while any SignalBlocker suppresses emissions from this signal. */
    bool isBlocked() const
    {
        return m_state->blocks.load() != 0;
    }

    /**
     * \brief Emits the signal unless blocked.
     * \param args Arguments passed to each active slot.
     *
     * Exceptions from direct or blocking calls propagate to the emitter and end this emission.
     * A queued call rechecks the connection and receiver before delivery.
     *
     * A blocked emission is discarded. Blocking the signal from inside a
     * slot affects subsequent emissions, including recursive ones. It does
     * not interrupt the current traversal. A slot disconnected before its
     * turn is skipped.
     *
     * \throws std::logic_error If a blocking call would wait on the emitting
     * thread itself or complete a cycle of blocking Qotik calls.
     */
    void operator()(Args... args) const
    {
        if (isBlocked())
        {
            return;
        }

        std::shared_ptr<const Entries> current;

        {
            std::lock_guard<std::mutex> lock(m_state->mutex);

            if (m_state->entries.empty())
            {
                return;
            }

            if (!m_state->snapshot)
            {
                if (m_state->holes)
                {
                    m_state->compact();
                }

                m_state->snapshot = std::make_shared<const Entries>(m_state->entries);
            }

            current = m_state->snapshot;
        }

        // Keep the snapshot alive even if a callback destroys the signal.
        for (const auto& entry : *current)
        {
            if (!entry->isActive())
            {
                entry->disconnect();
                continue;
            }

            if (entry->deliver)
            {
                entry->deliver(args...);
            }
            else
            {
                entry->invoke(args...);
            }
        }
    }

private:
    QOTIK_DISABLE_COPY_MOVE(Signal)

    friend class SignalBlocker;

    struct Entry : Connection::Record
    {
        Slot        slot;
        Slot        deliver;
        std::size_t index = 0;
        bool        once  = false;

        void invoke(Args&... args)
        {
            if (once && !this->disconnect())
            {
                return;
            }

            slot(args...);
        }
    };

    using Entries = std::vector<std::shared_ptr<Entry>>;

    struct State
    {
        std::mutex                     mutex;
        Entries                        entries;
        std::shared_ptr<const Entries> snapshot;
        std::atomic<unsigned>          blocks {0};
        std::size_t                    holes = 0;

        // Indices belong to the mutable list only. Existing snapshots retain
        // their entries in subscription order and never inspect the indices.
        void compact()
        {
            std::size_t next = 0;
            for (auto& entry : entries)
            {
                if (!entry)
                {
                    continue;
                }

                if (next != entry->index)
                {
                    entry->index  = next;
                    entries[next] = std::move(entry);
                }

                ++next;
            }

            entries.resize(next);
            holes = 0;
        }

        void remove(Entry* entry)
        {
            std::lock_guard<std::mutex> lock(mutex);
            const auto                  index = entry->index;
            if (index >= entries.size() || entries[index].get() != entry)
            {
                // disconnectAll may have replaced the list since the atomic claim.
                return;
            }

            snapshot.reset();
            if (index + 1 == entries.size())
            {
                entries.pop_back();
            }
            else
            {
                entries[index].reset();
                ++holes;
            }

            // At half occupancy the work is proportional to removals since
            // the last compaction. A new snapshot can also force compaction.
            if (holes && holes >= entries.size() - holes)
            {
                compact();
            }
        }
    };

    std::shared_ptr<State> m_state;

    Connection subscribeContext(const std::shared_ptr<Object>& context, Slot slot, ConnectionType type, bool once)
    {
        if (!context || !slot)
        {
            return {};
        }

        std::weak_ptr<Object> weak = context;

        return subscribeTracked(
            context->m_route,
            [weak, slot](Args... args) {
                if (auto owner = weak.lock())
                {
                    slot(args...);
                }
            },
            [weak] { return weak.expired(); },
            type,
            once);
    }

    Connection subscribeTracked(const std::shared_ptr<Object::Route>& route,
                                Slot                                  slot,
                                std::function<bool()>                 expired,
                                ConnectionType                        type,
                                bool                                  once = false)
    {
        if (type == ConnectionType::Direct)
        {
            return subscribe(std::move(slot), std::move(expired), once);
        }

        if (route->handle().isStopped())
        {
            return {};
        }

        auto entry     = std::make_shared<Entry>();
        entry->once    = once;
        entry->slot    = std::move(slot);
        entry->expired = [route, expired] { return expired() || route->handle().isStopped(); };

        std::weak_ptr<Entry> pending = entry;
        entry->deliver               = [route, pending, type](Args... args) {
            if (type == ConnectionType::Auto)
            {
                std::unique_lock<std::mutex> lock(route->mutex);

                if (route->loop.isCurrentThread())
                {
                    Object::Reservation pin(*route);
                    lock.unlock();

                    if (auto current = pending.lock())
                    {
                        current->invoke(args...);
                    }

                    return;
                }
            }

            EventLoop::Delivery delivery {pending, [args...](Connection::Record& record) mutable {
                                              static_cast<Entry&>(record).invoke(args...);
                                          }};

            if (type == ConnectionType::BlockingQueued)
            {
                std::unique_lock<std::mutex> lock(route->mutex);
                Object::Reservation          pin(*route);
                auto                         loop = route->loop;
                lock.unlock();

                loop.invokeBlocking(std::move(delivery));
            }
            else
            {
                Object::enqueue(route, std::move(delivery));
            }
        };

        return attach(entry);
    }

    Connection subscribeToLoop(EventLoop::Handle     target,
                               Slot                  slot,
                               std::function<bool()> expired,
                               ConnectionType        type,
                               bool                  once = false)
    {
        if (type == ConnectionType::Direct)
        {
            return subscribe(std::move(slot), std::move(expired), once);
        }

        if (!slot || target.isStopped())
        {
            return {};
        }

        auto entry     = std::make_shared<Entry>();
        entry->once    = once;
        entry->slot    = std::move(slot);
        entry->expired = [target, expired] { return target.isStopped() || (expired && expired()); };

        std::weak_ptr<Entry> pending = entry;
        entry->deliver               = [pending, target, type](Args... args) {
            if (type == ConnectionType::Auto && target.isCurrentThread())
            {
                if (auto current = pending.lock())
                {
                    current->invoke(args...);
                }

                return;
            }

            // Value captures own queued arguments, including const references.
            EventLoop::Delivery delivery {pending, [args...](Connection::Record& record) mutable {
                                              static_cast<Entry&>(record).invoke(args...);
                                          }};

            if (type == ConnectionType::BlockingQueued)
            {
                target.invokeBlocking(std::move(delivery));
            }
            else
            {
                target.enqueue(std::move(delivery));
            }
        };

        return attach(entry);
    }

    Connection subscribe(Slot slot, std::function<bool()> expired, bool once = false)
    {
        if (!slot)
        {
            return {};
        }

        auto entry     = std::make_shared<Entry>();
        entry->once    = once;
        entry->slot    = std::move(slot);
        entry->expired = std::move(expired);

        return attach(entry);
    }

    Connection attach(const std::shared_ptr<Entry>& entry)
    {
        std::weak_ptr<State> weak = m_state;
        entry->remove             = [weak](Connection::Record* record) {
            if (auto state = weak.lock())
            {
                state->remove(static_cast<Entry*>(record));
            }
        };

        std::lock_guard<std::mutex> lock(m_state->mutex);
        entry->index = m_state->entries.size();
        m_state->entries.push_back(entry);
        m_state->snapshot.reset();

        return Connection(entry);
    }
};

/** \} */
} // namespace qotik
