#ifndef QOTIK_CORE_THREAD_H
#define QOTIK_CORE_THREAD_H

#include <qotik/core/EventLoop.h>
#include <thread>

namespace qotik
{
class QOTIK_EXPORT Thread
{
public:
    Thread();
    ~Thread();
    EventLoop& eventLoop()
    {
        return *m_loop;
    }
    void start();
    void stop()
    {
        m_loop->stop();
    }
    void join();
    bool isRunning() const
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
