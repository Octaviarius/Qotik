#include <array>
#include <list>
#include <qotik/core/Thread.h>
#include <qotik/core/Timer.h>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace
{
using namespace qotik;

void check(bool valid)
{
    if (!valid)
    {
        throw std::runtime_error("Queue invariant failed");
    }
}

// A deliberately simple FIFO model checks heap positions after arbitrary
// removals, repeated transfers, interleaved posts and partial drains.
void checkOrder()
{
    const int                                     count = 48;
    std::array<EventLoop, 4>                      loops;
    std::array<std::shared_ptr<Object>, count>    receivers;
    std::array<Signal<int>, count>                signals;
    std::array<int, count>                        locations {};
    std::array<std::list<std::pair<int, int>>, 4> expected;
    std::vector<int>                              observed;
    std::mt19937                                  random(43197);

    for (int i = 0; i < count; ++i)
    {
        receivers[i] = std::make_shared<Object>(loops[0]);
        signals[i].connect(
            receivers[i],
            [&, i](int value) {
                check(loops[locations[i]].isCurrentThread());
                observed.push_back(value);
            },
            ConnectionType::Queued);
    }

    auto drain = [&](int index) {
        auto& queue = expected[index];
        auto& loop  = loops[index];
        observed.clear();
        check(loop.hasPendingEvents() == !queue.empty());
        check(loop.processEvents() == !queue.empty());
        check(queue.size() == observed.size());

        for (int id : observed)
        {
            check(queue.front().second == id);
            queue.pop_front();
        }

        check(!loop.hasPendingEvents());
    };

    for (int id = 0; id < 30000; ++id)
    {
        const int receiver = random() % count;
        const int target   = random() % loops.size();
        auto&     source   = locations[receiver];
        const int action   = random() % 100;

        if (action < 55)
        {
            signals[receiver](id);
            expected[source].emplace_back(receiver, id);
        }
        else if (action < 68)
        {
            loops[target].post([&, id] { observed.push_back(id); });
            expected[target].emplace_back(-1, id);
        }
        else if (action < 99)
        {
            check(receivers[receiver]->moveToThread(loops[target]));

            if (source != target)
            {
                auto& queue = expected[source];

                for (auto it = queue.begin(); it != queue.end();)
                {
                    auto current = it++;

                    if (current->first == receiver)
                    {
                        expected[target].splice(expected[target].end(), queue, current);
                    }
                }

                source = target;
            }
        }
        else
        {
            drain(target);
        }
    }

    for (int i = 0; i < 4; ++i)
    {
        drain(i);
    }
}

void checkBacklog()
{
    const int                  count = 25000;
    Thread                     first;
    Thread                     second;
    auto                       receiver = std::make_shared<Object>(first.eventLoop());
    Signal<int, int>           signal;
    std::array<int, 4>         next {};
    std::array<std::thread, 4> senders;

    signal.connect(
        receiver,
        [&](int source, int number) {
            check(second.eventLoop().isCurrentThread());
            check(next[source]++ == number);
        },
        ConnectionType::Queued);

    // Fill idle workers from multiple producers. After the final transfer,
    // shut down the old loop before the new worker begins to drain the queue.
    for (int i = 0; i < 4; ++i)
    {
        senders[i] = std::thread([&, i] {
            for (int j = 0; j < count; ++j)
            {
                signal(i, j);
            }
        });
    }

    for (int i = 0; i < 1000; ++i)
    {
        check(receiver->moveToThread(i % 2 == 0 ? second : first));
    }

    for (auto& sender : senders)
    {
        sender.join();
    }

    for (int i = 0; i < 1001; ++i)
    {
        check(receiver->moveToThread(i % 2 == 0 ? second : first));
    }

    check(!first.eventLoop().hasPendingEvents());
    first.stop();
    second.eventLoop().post([&] { second.stop(); });
    second.start();
    second.join();

    for (int total : next)
    {
        check(total == count);
    }
}

// Posting from a slot leaves a partially consumed block for the next loop.
void checkRefill()
{
    EventLoop   first;
    EventLoop   second;
    auto        receiver = std::make_shared<Object>(first);
    Signal<int> signal;
    int         next   = 0;
    int         refill = 0;

    signal.connect(
        receiver,
        [&](int value) {
            check(value == next++);

            if (refill)
            {
                signal(value + refill);
            }
        },
        ConnectionType::Queued);

    for (int depth : {1, 2, 3, 31, 32, 33, 65, 257, 1})
    {
        const int start = next;
        refill          = depth;

        for (int i = 0; i < depth; ++i)
        {
            signal(start + i);
        }

        check(first.processEvents() && next == start + depth);
        check(receiver->moveToThread(second));
        check(!first.hasPendingEvents());
        refill = 0;
        check(second.processEvents() && next == start + depth * 2);
        check(!second.hasPendingEvents());
        check(receiver->moveToThread(first));
    }
}

void checkPayload()
{
    EventLoop                       first;
    EventLoop                       second;
    auto                            receiver = std::make_shared<Object>(first);
    Signal<const std::string&, int> signal;
    int                             hits    = 0;
    auto                            receive = [&](const std::string& text, int value) {
        check(text == std::string(4096, 'a') && value == 42);
        ++hits;
    };

    signal.connect(receiver, receive, ConnectionType::Queued);
    auto cancelled = signal.connect(receiver, receive, ConnectionType::Queued);

    {
        std::string text(4096, 'a');
        signal(text, 42);
        text.clear();
    }

    Timer::singleShot(0, receiver, [&] { ++hits; });
    check(receiver->moveToThread(second));
    check(receiver->moveToThread(first));
    check(receiver->moveToThread(second));
    cancelled.disconnect();
    first.stop();
    check(second.processEvents() && hits == 2);

    Signal<std::shared_ptr<int>> owning;
    owning.connect(receiver, [](std::shared_ptr<int>) { }, ConnectionType::Queued);
    auto               data = std::make_shared<int>(42);
    std::weak_ptr<int> weak = data;
    owning(data);
    data.reset();

    check(!weak.expired());
    second.stop();
    check(weak.expired());
}
} // namespace

int main()
{
    checkOrder();
    checkRefill();
    checkPayload();
    checkBacklog();

    return 0;
}
