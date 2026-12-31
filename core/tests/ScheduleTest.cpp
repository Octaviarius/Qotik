#include <array>
#include <atomic>
#include <memory>
#include <qotik/core/Thread.h>
#include <qotik/core/Timer.h>
#include <random>
#include <stdexcept>
#include <thread>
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

struct CountingDispatcher : EventDispatcher
{
    std::atomic<int> wakes {0};
    EventLoop::Task  beforeWait;

    bool processEvents() override
    {
        return false;
    }

    void waitUntil(std::chrono::steady_clock::time_point deadline) override
    {
        check(deadline != std::chrono::steady_clock::time_point::max() && beforeWait);
        EventLoop::Task callback;
        callback.swap(beforeWait);
        callback();
    }

    void wakeUp() noexcept override
    {
        ++wakes;
    }
};

void checkTimerNotifications()
{
    EventLoop                           loop;
    std::unique_ptr<CountingDispatcher> dispatcher(new CountingDispatcher);
    auto&                               counter = *dispatcher;
    loop.installDispatcher(std::move(dispatcher));
    auto first  = std::make_shared<Object>(loop);
    auto second = std::make_shared<Object>(loop);

    // No runner consumes timers during the burst. Only the first deadline
    // can tighten the wait, even when a new receiver gains a schedule.
    int delivered = 0;
    for (int i = 0; i < 4096; ++i)
    {
        auto callback = [&, i] { check(delivered++ == i); };
        check(i % 2 ? Timer::singleShot(0, first, callback) : Timer::singleShot(0, loop, callback));
    }

    check(counter.wakes == 1);
    check(loop.processEvents() && delivered == 4096);

    // Start again on an empty timer heap. Advancing one receiver's first
    // deadline alone must not interrupt an earlier wait on another route.
    auto unexpected = [] { check(false); };
    check(Timer::singleShot(600000, first, unexpected));
    check(Timer::singleShot(800000, loop, unexpected));
    check(Timer::singleShot(900000, second, unexpected));
    check(Timer::singleShot(700000, second, unexpected));
    check(counter.wakes == 2);

    check(Timer::singleShot(500000, loop, unexpected));
    check(counter.wakes == 3);
    check(Timer::singleShot(0, second, [&] { ++delivered; }));
    check(counter.wakes == 4);
    check(loop.processEvents() && delivered == 4097);

    // A producer inserts an earlier timer after the runner chose its deadline
    // and released the mutex, just before the dispatcher would enter a wait.
    counter.beforeWait = [&] {
        bool        accepted = false;
        std::thread producer([&] {
            accepted = Timer::singleShot(0, first, [&] {
                ++delivered;
                loop.stop();
            });
        });

        producer.join();
        check(accepted && counter.wakes == 5);
    };

    check(loop.run() == 0 && delivered == 4098);
    check(counter.wakes == 6);
    check(!Timer::singleShot(0, first, unexpected) && !Timer::singleShot(0, loop, unexpected));
    check(counter.wakes == 6);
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
    checkTimerNotifications();
    checkWakeup();

    return 0;
}
