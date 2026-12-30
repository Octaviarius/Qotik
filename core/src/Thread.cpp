#include <qotik/core/Thread.h>
#include <stdexcept>

namespace qotik
{
Thread::Thread()
    : m_loop(std::make_shared<EventLoop>())
{
}

Thread::~Thread()
{
    stop();
    if (m_thread.joinable())
    {
        // A final owner can be released inside a worker callback.
        if (m_thread.get_id() == std::this_thread::get_id())
        {
            m_thread.detach();
        }
        else
        {
            m_thread.join();
        }
    }
}

void Thread::start()
{
    if (m_thread.joinable() || m_loop->handle().isStopped())
    {
        throw std::logic_error("Thread cannot be restarted");
    }
    auto                      loop    = m_loop;
    auto                      started = std::make_shared<std::promise<void>>();
    auto                      ready   = started->get_future();
    std::packaged_task<int()> task([loop, started] { return loop->run(started.get()); });
    m_result = task.get_future();
    m_thread = std::thread(std::move(task));
    started.reset();
    ready.get();
}

void Thread::join()
{
    if (!m_thread.joinable())
    {
        return;
    }
    if (m_thread.get_id() == std::this_thread::get_id())
    {
        throw std::logic_error("Cannot join the current thread");
    }
    m_thread.join();
    m_result.get();
}
} // namespace qotik
