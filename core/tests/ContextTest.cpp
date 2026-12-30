#include <qotik/core/Signal.h>

struct Receiver : qotik::Object
{
    using Object::Object;
};

int main()
{
    qotik::EventLoop   loop;
    auto               receiver = std::make_shared<Receiver>(loop);
    auto               expired  = std::make_shared<Receiver>(loop);
    qotik::Signal<int> signal;
    int                count = 0;

    auto skipped = signal.connect(expired, [&](int) { ++count; });
    signal.connect(receiver, [&](int value) {
        if (loop.isCurrentThread())
        {
            count += value;
        }
    });

    signal.connectOnce(receiver, [&](int) { count += 10; });

    signal(2);
    signal(3);
    expired.reset();

    if (skipped.isConnected() || signal.connectionCount() != 2 || count != 0)
    {
        return 1;
    }

    loop.post([&] { loop.stop(); });
    loop.run();

    if (count != 15 || signal.hasConnections())
    {
        return 2;
    }

    auto direct = signal.connect(receiver, [&](int) { receiver.reset(); }, qotik::ConnectionType::Direct);
    signal(1);

    return receiver || direct.isConnected() ? 3 : 0;
}
