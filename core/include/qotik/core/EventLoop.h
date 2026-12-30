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
class EventLoop
{
    struct State;
    using Clock = std::chrono::steady_clock;

public:
    using Task = std::function<void()>;

    // A non-owning endpoint can outlive the loop that created it.
    class Handle
    {
    public:
        QOTIK_EXPORT bool post(Task task) const;
        QOTIK_EXPORT bool invokeBlocking(Task task) const;
        QOTIK_EXPORT bool isCurrentThread() const;
        QOTIK_EXPORT bool isRunning() const;
        QOTIK_EXPORT bool isStopped() const;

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

    QOTIK_EXPORT EventLoop();
    QOTIK_EXPORT ~EventLoop();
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
    QOTIK_EXPORT bool hasPendingEvents() const;
    QOTIK_EXPORT int  run();
    QOTIK_EXPORT void stop(int exitCode = 0);

private:
    QOTIK_DISABLE_COPY_MOVE(EventLoop)
    friend class Thread;
    int                    run(std::promise<void>* started);
    std::shared_ptr<State> m_state;
};
} // namespace qotik

#endif // QOTIK_CORE_EVENT_LOOP_H
