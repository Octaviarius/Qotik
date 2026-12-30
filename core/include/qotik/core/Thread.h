#ifndef QOTIK_CORE_THREAD_H
#define QOTIK_CORE_THREAD_H

#include <qotik/core/EventLoop.h>
#include <thread>

namespace qotik
{
class Thread
{
public:
    QOTIK_EXPORT Thread();
    QOTIK_EXPORT ~Thread();
    EventLoop& eventLoop()
    {
        return *m_loop;
    }
    QOTIK_EXPORT void start();
    void              stop()
    {
        m_loop->stop();
    }
    QOTIK_EXPORT void join();
    bool              isRunning() const
    {
        return m_loop->isRunning();
    }

private:
    QOTIK_DISABLE_COPY_MOVE(Thread)
    std::shared_ptr<EventLoop> m_loop;
    std::future<int>           m_result;
    std::thread                m_thread;
};
} // namespace qotik

#endif // QOTIK_CORE_THREAD_H
