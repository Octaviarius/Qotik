#include <atomic>
#include <qotik/core/Signal.h>
#include <thread>
#include <vector>

namespace
{
using namespace qotik;

bool checkMixedRetirement()
{
    EventLoop               loop;
    Signal<>                signal;
    auto                    context = std::make_shared<Object>(loop);
    std::vector<int>        calls;
    std::vector<int>        expected;
    std::vector<Connection> survivors;

    for (int i = 0; i < 512; ++i)
    {
        const auto record = [&, i] { calls.push_back(i); };
        signal.connectOnce(record);
        expected.push_back(i);
        signal.connect(context, record, ConnectionType::Direct);
        if (i % 4 == 0)
        {
            survivors.push_back(signal.connect(record));
            expected.push_back(i);
        }
    }

    context.reset();
    signal();
    if (calls != expected || signal.connectionCount() != survivors.size())
    {
        return false;
    }

    calls.clear();
    expected.clear();
    for (std::size_t i = 0; i < survivors.size(); ++i)
    {
        if (i % 3 == 0)
        {
            survivors[i].disconnect();
        }
        else
        {
            expected.push_back(static_cast<int>(4 * i));
        }
    }

    signal();
    if (calls != expected || signal.connectionCount() != expected.size())
    {
        return false;
    }

    survivors[1].disconnect();
    signal.disconnectAll();
    return !signal.hasConnections() && !survivors[2].isConnected();
}

bool checkQueuedRetirement()
{
    EventLoop               loop;
    Signal<>                signal;
    int                     calls = 0;
    std::vector<Connection> handles;
    for (int i = 0; i < 512; ++i)
    {
        handles.push_back(signal.connectOnce(loop, [&] { ++calls; }));
    }

    signal();
    signal();
    for (std::size_t i = 1; i < handles.size(); i += 2)
    {
        handles[i].disconnect();
    }

    return signal.connectionCount() == 256 && loop.processEvents() && calls == 256 && !signal.hasConnections();
}

bool checkReentrantRelease()
{
    bool     released = false;
    Signal<> signal;
    auto     probe = std::shared_ptr<int>(new int(0), [&](int* value) {
        delete value;
        released = signal.connectionCount() == 3;
    });

    auto first = signal.connect([probe] { });
    probe.reset();
    for (int i = 0; i < 3; ++i)
    {
        signal.connect([] { });
    }

    signal();
    first.disconnect();
    return released;
}
} // namespace

int main()
{
    if (!checkMixedRetirement() || !checkQueuedRetirement() || !checkReentrantRelease())
    {
        return 7;
    }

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
