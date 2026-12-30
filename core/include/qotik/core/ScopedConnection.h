/**
 * \file
 * \brief Scope-bound subscription ownership.
 */

#ifndef QOTIK_CORE_SCOPED_CONNECTION_H
#define QOTIK_CORE_SCOPED_CONNECTION_H

#include <qotik/core/ClassMacros.h>
#include <qotik/core/Connection.h>
#include <utility>

namespace qotik
{
/** \addtogroup connections */
/** \{ */

/**
 * \brief Owns a subscription and disconnects it when the owner leaves scope.
 *
 * Moving the owner transfers responsibility for disconnecting the slot.
 *
 * Give the owner a name. An unnamed temporary disconnects the slot at
 * the end of the statement. A copied Connection can still disconnect
 * the same slot early. Include Signal.h for the signal in this example.
 *
 * \code{.cpp}
 * qotik::Signal<> ready;
 * int calls = 0;
 *
 * {
 *     qotik::ScopedConnection subscription(ready.connect([&] { ++calls; }));
 *     ready();
 * }
 *
 * ready();
 * assert(calls == 1);
 * \endcode
 */
class ScopedConnection
{
public:
    /** \brief Creates an empty owner. */
    ScopedConnection() = default;

    /**
     * \brief Takes responsibility for disconnecting a subscription.
     * \param connection Handle to the subscription to manage.
     *
     * The handle may already be disconnected. Wrapping the same active
     * subscription in two owners lets the first destructor disconnect it
     * for both owners.
     */
    ScopedConnection(Connection connection)
        : m_connection(std::move(connection))
    {
    }

    /** \brief Disconnects the managed subscription if it is still active. */
    ~ScopedConnection()
    {
        disconnect();
    }

    /**
     * \brief Takes ownership from another handle.
     * \param other Owner left empty after the move.
     */
    ScopedConnection(ScopedConnection&& other) noexcept = default;

    /**
     * \brief Disconnects the current subscription and takes ownership of another.
     * \param other Owner to move from. Self-assignment has no effect.
     * \return This owner.
     */
    ScopedConnection& operator=(ScopedConnection&& other) noexcept
    {
        if (this != &other)
        {
            disconnect();
            m_connection = std::move(other.m_connection);
        }

        return *this;
    }

    /** \brief Returns true if the managed subscription is still active. */
    bool isConnected() const
    {
        return m_connection.isConnected();
    }

    /** \brief Disconnects the managed subscription. Repeated calls are safe. */
    void disconnect() const
    {
        m_connection.disconnect();
    }

private:
    QOTIK_DISABLE_COPY(ScopedConnection)

    Connection m_connection;
};

/** \} */
} // namespace qotik

#endif // QOTIK_CORE_SCOPED_CONNECTION_H
