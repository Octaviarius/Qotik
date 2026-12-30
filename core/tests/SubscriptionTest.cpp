#include <atomic>
#include <qotik/core/Signal.h>
#include <thread>

int main()
{
    qotik::Signal<>  signal;
    std::atomic<int> calls {0};
    auto             once = signal.connectOnce([&] {
        ++calls;
        signal();
    });

    if (!signal.hasConnections() || signal.connectionCount() != 1)
    {
        return 1;
    }

    std::thread other([&] { signal(); });
    signal();
    other.join();

    if (calls != 1 || once.isConnected() || signal.hasConnections())
    {
        return 2;
    }

    qotik::EventLoop loop;
    auto             queued = signal.connectOnce(loop, [&] { ++calls; });
    signal();
    signal();

    auto normal = signal.connect([] { });

    if (signal.connectionCount() != 2)
    {
        return 3;
    }

    loop.post([&] { loop.stop(); });
    loop.run();

    if (calls != 2 || queued.isConnected() || signal.connectionCount() != 1)
    {
        return 4;
    }

    normal.disconnect();
    signal.connectOnce([] { throw 1; });

    try
    {
        signal();
    }
    catch (int)
    {
        return signal.hasConnections() ? 5 : 0;
    }

    return 6;
}
