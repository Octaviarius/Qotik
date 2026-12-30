#include <qotik/core/ConnectionType.h>
#include <qotik/core/ScopedConnection.h>
#include <qotik/core/SignalBlocker.h>
#include <string>
#include <utility>

using namespace qotik;

namespace
{
struct Receiver
{
    void increment(int value)
    {
        total += value;
    }

    int total = 0;
};
} // namespace

int main()
{
    Signal<int> signal;
    std::string log;
    Connection  later;

    signal.connect([&](int value) {
        log += 'a';

        if (value == 1)
        {
            later.disconnect();
            signal.connect([&](int) { log += 'c'; });
            signal(2);
        }
    });

    later = signal.connect([&](int) { log += 'b'; });

    signal(1);
    later.disconnect();

    if (log != "aac" || later.isConnected())
    {
        return 1;
    }

    {
        SignalBlocker outer(signal);

        {
            SignalBlocker inner(signal);
            signal(0);
        }

        signal(0);

        if (!signal.isBlocked() || log != "aac")
        {
            return 2;
        }
    }

    signal(0);

    if (log != "aacac")
    {
        return 3;
    }

    signal.disconnectAll();

    auto receiver = std::make_shared<Receiver>();
    auto tracked  = signal.connect(receiver, &Receiver::increment);

    signal(4);

    if (receiver->total != 4)
    {
        return 4;
    }

    receiver.reset();
    signal(5);

    if (tracked.isConnected())
    {
        return 5;
    }

    int calls = 0;

    {
        ScopedConnection first  = signal.connect([&](int) { ++calls; });
        ScopedConnection second = signal.connect([&](int) { calls += 2; });
        second                  = std::move(first);
        signal(0);
    }

    signal(0);

    if (calls != 1)
    {
        return 6;
    }

    std::unique_ptr<Signal<>> temporary(new Signal<>);
    auto                      self = temporary->connect([&] { temporary.reset(); });
    temporary->connect([&] { ++calls; });
    (*temporary)();

    if (calls != 1 || self.isConnected())
    {
        return 7;
    }

    return 0;
}
