#ifndef QOTIK_CORE_EVENT_LOOP_H
#define QOTIK_CORE_EVENT_LOOP_H

#include <chrono>
#include <functional>
#include <future>
#include <memory>
#include <qotik/core/ClassMacros.h>
#include <qotik/core/Export.h>
#include <utility>

namespace qotik
{
class QOTIK_EXPORT EventLoop
{
    struct State;
    using Clock = std::chrono::steady_clock;

public:
    using Task = std::function<void()>;

    // A non-owning endpoint can outlive the loop that created it.
    class QOTIK_EXPORT Handle
    {
    public:
        bool post(Task task) const;
        bool invokeBlocking(Task task) const;
        bool isCurrentThread() const;
        bool isRunning() const;
        bool isStopped() const;

    private:
        friend class EventLoop;
        friend class Timer;
        explicit Handle(const std::shared_ptr<State>& state)
            : m_state(state)
        {
        }
        bool                 schedule(Clock::time_point deadline, const std::shared_ptr<Task>& task) const;
        void                 cancel(Clock::time_point deadline, const std::shared_ptr<Task>& task) const;
        std::weak_ptr<State> m_state;
    };

    EventLoop();
    ~EventLoop();
    Handle handle() const
    {
        return Handle(m_state);
    }
    bool post(Task task)
    {
        return handle().post(std::move(task));
    }
    bool isRunning() const
    {
        return handle().isRunning();
    }
    bool isCurrentThread() const
    {
        return handle().isCurrentThread();
    }
    bool hasPendingEvents() const;
    int  run();
    void stop(int exitCode = 0);

private:
    QOTIK_DISABLE_COPY_MOVE(EventLoop)
    friend class Thread;
    int                    run(std::promise<void>* started);
    std::shared_ptr<State> m_state;
};
} // namespace qotik

#endif // QOTIK_CORE_EVENT_LOOP_H
