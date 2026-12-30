#include <qotik/core/Thread.h>
#include <qotik/core/Timer.h>
#include <vector>

int main()
{
    using namespace qotik;
    EventLoop        first;
    EventLoop        second;
    auto             receiver = std::make_shared<Object>(first);
    Signal<int>      signal;
    std::vector<int> values;
    bool             wrong = false;

    signal.connect(receiver, [&](int value) {
        wrong |= !second.isCurrentThread() || receiver->moveToThread(first);
        values.push_back(value);
    });

    signal.connectOnce(receiver, [&](int value) { values.push_back(value + 10); });

    signal(1);
    signal(2);
    Timer::singleShot(0, receiver, [&] { values.push_back(4); });

    if (!receiver->moveToThread(second) || first.hasPendingEvents())
    {
        return 1;
    }

    signal(3);
    first.stop();

    if (!second.processEvents() || wrong || values != std::vector<int>({1, 11, 2, 3, 4})
        || receiver->moveToThread(first))
    {
        return 2;
    }

    Thread worker;
    worker.start();

    if (!receiver->moveToThread(worker))
    {
        return 3;
    }

    Signal<>           blocked;
    std::promise<void> entered;
    std::promise<void> resume;
    auto               gate = resume.get_future();

    blocked.connect(
        receiver,
        [&] {
            entered.set_value();
            gate.wait();
        },
        ConnectionType::BlockingQueued);

    auto pending = std::async(std::launch::async, [&] { blocked(); });
    entered.get_future().wait();
    const bool moved = receiver->moveToThread(second);
    resume.set_value();
    pending.get();

    if (moved || !receiver->moveToThread(second))
    {
        return 4;
    }

    signal(5);
    receiver.reset();
    second.processEvents();
    worker.stop();
    worker.join();

    return signal.hasConnections() || values.size() != 5 ? 5 : 0;
}
