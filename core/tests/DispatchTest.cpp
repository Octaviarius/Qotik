#include <qotik/core/Timer.h>
#include <stdexcept>

int main()
{
    qotik::EventLoop loop;
    int              calls = 0;

    if (loop.processEvents())
    {
        return 1;
    }

    loop.post([&] {
        if (!loop.isCurrentThread() || loop.isRunning() || loop.handle().invokeBlocking([] { }))
        {
            throw std::runtime_error("Invalid dispatch state");
        }

        loop.post([&] { calls += 10; });

        try
        {
            loop.processEvents();
        }
        catch (const std::logic_error&)
        {
            ++calls;
        }
    });

    qotik::Timer::singleShot(0, loop, [&] { calls += 2; });

    if (!loop.processEvents() || calls != 3 || loop.isCurrentThread() || !loop.hasPendingEvents())
    {
        return 2;
    }

    if (!loop.processEvents() || calls != 13 || loop.processEvents())
    {
        return 3;
    }

    loop.post([&] { loop.stop(5); });
    loop.post([&] { ++calls; });

    if (!loop.processEvents() || loop.processEvents() || calls != 13 || loop.run() != 5)
    {
        return 4;
    }

    qotik::EventLoop failing;
    failing.post([] { throw 1; });

    try
    {
        failing.processEvents();
    }
    catch (int)
    {
        return failing.handle().isStopped() && failing.run() == 1 ? 0 : 5;
    }

    return 6;
}
