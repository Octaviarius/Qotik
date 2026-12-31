#include <array>
#include <qotik/core/Thread.h>
#include <qotik/core/Timer.h>
#include <random>
#include <stdexcept>
#include <vector>

namespace
{
using namespace qotik;

void check(bool valid)
{
    if (!valid)
    {
        throw std::runtime_error("Timer dispatch invariant failed");
    }
}

void checkTransfers()
{
    std::array<EventLoop, 4>                loops;
    std::array<std::shared_ptr<Object>, 64> receivers;
    std::array<int, 64>                     location {};
    std::vector<int>                        owners;
    std::vector<int>                        delivered;
    std::mt19937                            random(1807);

    for (auto& receiver : receivers)
    {
        receiver = std::make_shared<Object>(loops[0]);
    }

    for (int id = 0; id < 10000; ++id)
    {
        const int index    = random() % receivers.size();
        const int target   = random() % loops.size();
        auto&     receiver = receivers[index];

        if (random() % 2)
        {
            check(receiver->moveToThread(loops[target]));
            location[index] = target;
        }

        owners.push_back(index);
        check(Timer::singleShot(0, receiver, [&, id, index] {
            check(loops[location[index]].isCurrentThread());
            delivered.push_back(id);
        }));
    }

    for (int i = 0; i < 4; ++i)
    {
        std::vector<int> expected;

        for (int id = 0; id < static_cast<int>(owners.size()); ++id)
        {
            if (location[owners[id]] == i)
            {
                expected.push_back(id);
            }
        }

        delivered.clear();
        check(loops[i].processEvents());
        check(delivered == expected && !loops[i].hasPendingEvents());
    }
}

void checkDeadlineChanges()
{
    EventLoop        source;
    EventLoop        target;
    auto             receiver = std::make_shared<Object>(source);
    auto             other    = std::make_shared<Object>(target);
    std::vector<int> observed;
    Timer            cancelled(target);

    check(Timer::singleShot(60000, receiver, [] { check(false); }));
    check(Timer::singleShot(0, other, [&] { observed.push_back(1); }));
    check(cancelled.start(0, true));
    check(Timer::singleShot(0, receiver, [&] { observed.push_back(2); }));
    check(Timer::singleShot(0, target, [&] { observed.push_back(3); }));

    cancelled.stop();
    check(receiver->moveToThread(target));
    source.stop();

    check(target.processEvents());
    check(observed == std::vector<int>({1, 2, 3}));
    check(!target.hasPendingEvents());
}

void checkMixedDeadlines()
{
    EventLoop loop;
    int       delivered = 0;
    for (int i = 0; i < 4096; ++i)
    {
        if (i % 64 == 0)
        {
            check(Timer::singleShot(60000 - i, loop, [] { check(false); }));
        }

        check(Timer::singleShot(0, loop, [&, i] {
            check(delivered == i);
            ++delivered;
        }));
    }

    check(loop.processEvents());
    check(delivered == 4096);
    loop.stop();
}

void checkWakeup()
{
    EventLoop          source;
    Thread             worker;
    auto               receiver = std::make_shared<Object>(source);
    std::promise<bool> done;
    auto               result = done.get_future();

    check(Timer::singleShot(60000, worker.eventLoop(), [] { check(false); }));
    worker.start();
    check(Timer::singleShot(1, receiver, [&] { done.set_value(worker.eventLoop().isCurrentThread()); }));
    check(receiver->moveToThread(worker));
    source.stop();

    check(result.wait_for(std::chrono::seconds(3)) == std::future_status::ready && result.get());
    worker.stop();
    worker.join();
}
} // namespace

int main()
{
    checkTransfers();
    checkDeadlineChanges();
    checkMixedDeadlines();
    checkWakeup();

    return 0;
}
