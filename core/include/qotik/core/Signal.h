#ifndef QOTIK_CORE_SIGNAL_H
#define QOTIK_CORE_SIGNAL_H

#include <algorithm>
#include <mutex>
#include <qotik/core/ClassMacros.h>
#include <qotik/core/Connection.h>
#include <utility>
#include <vector>

namespace qotik
{
template <typename... Args>
class Signal
{
public:
    using Slot = std::function<void(Args...)>;
    Signal()
        : m_state(std::make_shared<State>())
    {
    }
    ~Signal()
    {
        disconnectAll();
    }

    Connection connect(Slot slot)
    {
        return subscribe(std::move(slot), {});
    }

    template <typename T, typename Method>
    Connection connect(const std::shared_ptr<T>& receiver, Method method)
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

    void disconnectAll()
    {
        Entries retired;
        {
            std::lock_guard<std::mutex> lock(m_state->mutex);
            retired.swap(m_state->entries);
            for (const auto& entry : retired)
            {
                entry->connected = false;
            }
        }
    }

    bool isBlocked() const
    {
        return m_state->blocks.load() != 0;
    }

    void operator()(Args... args) const
    {
        if (isBlocked())
        {
            return;
        }
        Entries current;
        {
            std::lock_guard<std::mutex> lock(m_state->mutex);
            current = m_state->entries;
        }
        // Keep the snapshot alive even if a callback destroys the signal.
        for (const auto& entry : current)
        {
            if (!entry->isActive())
            {
                Connection(entry).disconnect();
                continue;
            }
            entry->slot(args...);
        }
    }

private:
    QOTIK_DISABLE_COPY_MOVE(Signal)
    friend class SignalBlocker;
    struct Entry : Connection::Record
    {
        Slot slot;
    };
    using Entries = std::vector<std::shared_ptr<Entry>>;
    struct State
    {
        std::mutex            mutex;
        Entries               entries;
        std::atomic<unsigned> blocks {0};
    };
    std::shared_ptr<State> m_state;

    Connection subscribe(Slot slot, std::function<bool()> expired)
    {
        if (!slot)
        {
            return {};
        }
        auto entry                = std::make_shared<Entry>();
        entry->slot               = std::move(slot);
        entry->expired            = std::move(expired);
        std::weak_ptr<State> weak = m_state;
        entry->remove             = [weak](Connection::Record* record) {
            if (auto state = weak.lock())
            {
                std::lock_guard<std::mutex> lock(state->mutex);
                auto&                       list = state->entries;
                auto it = std::find_if(list.begin(), list.end(), [record](const std::shared_ptr<Entry>& item) {
                    return item.get() == record;
                });
                if (it != list.end())
                {
                    list.erase(it);
                }
            }
        };
        std::lock_guard<std::mutex> lock(m_state->mutex);
        m_state->entries.push_back(entry);
        return Connection(entry);
    }
};
} // namespace qotik

#endif // QOTIK_CORE_SIGNAL_H
