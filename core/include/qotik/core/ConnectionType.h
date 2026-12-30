#ifndef QOTIK_CORE_CONNECTION_TYPE_H
#define QOTIK_CORE_CONNECTION_TYPE_H

namespace qotik
{
enum class ConnectionType
{
    Auto,
    Direct,
    Queued,
    BlockingQueued
};
} // namespace qotik

#endif // QOTIK_CORE_CONNECTION_TYPE_H
