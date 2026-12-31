/**
 * \file
 * \brief Explicit subscription lifetime control.
 */

#pragma once

#include <atomic>
#include <functional>
#include <memory>

namespace qotik
{
/** \addtogroup connections */
/** \{ */

template <typename... Args>
class Signal;

/**
 * \brief Copyable, non-owning handle to one signal subscription.
 *
 * Destroying a handle leaves the slot connected. Copies refer to the same
 * subscription. Use ScopedConnection for automatic disconnection.
 *
 * A default-constructed handle and a handle returned by a failed
 * subscription are both safe to query and disconnect. Include
 * Signal.h to create a signal as shown below.
 *
 * \code{.cpp}
 * qotik::Signal<> ready;
 * int calls = 0;
 * auto first = ready.connect([&] { ++calls; });
 * auto second = first;
 *
 * ready();
 * second.disconnect();
 * ready();
 *
 * assert(!first.isConnected());
 * assert(calls == 1);
 * \endcode
 */
class Connection
{
public:
    /** \brief Creates a disconnected handle. */
    Connection() = default;

    /**
     * \brief Returns true if the subscription is active and any tracked destination is available.
     *
     * A stopped loop invalidates loop-dependent connections. A direct
     * connection can remain active independently of that loop. Another
     * thread can disconnect the slot immediately after this check.
     */
    bool isConnected() const
    {
        auto record = m_record.lock();
        return record && record->isActive();
    }

    /**
     * \brief Disables this subscription for all copies of the handle.
     *
     * Repeated calls are safe. Pending callbacks check the connection again at
     * delivery. A callback already past that check may finish after this call.
     */
    void disconnect() const
    {
        if (auto record = m_record.lock())
        {
            record->disconnect();
        }
    }

private:
    friend class EventLoop;

    template <typename...>
    friend class Signal;

    struct Record
    {
        std::atomic<bool>            connected {true};
        std::function<void(Record*)> remove;
        std::function<bool()>        expired;

        // The caller keeps this record alive until removal has released the state lock.
        bool disconnect()
        {
            if (!connected.exchange(false))
            {
                return false;
            }

            remove(this);
            return true;
        }

        bool isActive() const
        {
            return connected.load() && (!expired || !expired());
        }
    };

    explicit Connection(const std::shared_ptr<Record>& record)
        : m_record(record)
    {
    }

    std::weak_ptr<Record> m_record;
};

/** \} */
} // namespace qotik
