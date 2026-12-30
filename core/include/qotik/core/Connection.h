#ifndef QOTIK_CORE_CONNECTION_H
#define QOTIK_CORE_CONNECTION_H

#include <atomic>
#include <functional>
#include <memory>

namespace qotik
{
template <typename... Args>
class Signal;

class Connection
{
public:
    Connection() = default;

    bool isConnected() const
    {
        auto record = m_record.lock();
        return record && record->isActive();
    }

    void disconnect() const
    {
        auto record = m_record.lock();
        if (record && record->connected.exchange(false))
        {
            record->remove(record.get());
        }
    }

private:
    template <typename...>
    friend class Signal;
    struct Record
    {
        std::atomic<bool>            connected {true};
        std::function<void(Record*)> remove;
        std::function<bool()>        expired;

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
} // namespace qotik

#endif // QOTIK_CORE_CONNECTION_H
