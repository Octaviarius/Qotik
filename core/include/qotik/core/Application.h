#ifndef QOTIK_CORE_APPLICATION_H
#define QOTIK_CORE_APPLICATION_H

#include <qotik/core/EventLoop.h>

namespace qotik
{
class Application
{
public:
    EventLoop& eventLoop()
    {
        return m_loop;
    }
    int exec()
    {
        return m_loop.run();
    }
    void quit(int exitCode = 0)
    {
        m_loop.stop(exitCode);
    }

private:
    EventLoop m_loop;
};
} // namespace qotik

#endif // QOTIK_CORE_APPLICATION_H
