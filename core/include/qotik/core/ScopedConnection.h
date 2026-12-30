#ifndef QOTIK_CORE_SCOPED_CONNECTION_H
#define QOTIK_CORE_SCOPED_CONNECTION_H

#include <qotik/core/ClassMacros.h>
#include <qotik/core/Connection.h>
#include <utility>

namespace qotik
{
class ScopedConnection
{
public:
    ScopedConnection() = default;
    ScopedConnection(Connection connection)
        : m_connection(std::move(connection))
    {
    }
    ~ScopedConnection()
    {
        disconnect();
    }
    ScopedConnection(ScopedConnection&& other) noexcept = default;
    ScopedConnection& operator=(ScopedConnection&& other) noexcept
    {
        if (this != &other)
        {
            disconnect();
            m_connection = std::move(other.m_connection);
        }
        return *this;
    }
    bool isConnected() const
    {
        return m_connection.isConnected();
    }
    void disconnect() const
    {
        m_connection.disconnect();
    }

private:
    QOTIK_DISABLE_COPY(ScopedConnection)
    Connection m_connection;
};
} // namespace qotik

#endif // QOTIK_CORE_SCOPED_CONNECTION_H
