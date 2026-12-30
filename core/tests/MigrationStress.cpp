#include <array>
#include <atomic>
#include <cstdlib>
#include <iostream>
#include <qotik/core/Thread.h>
#include <qotik/core/Timer.h>
#include <random>
#include <vector>

namespace
{
using namespace qotik;
constexpr int workers   = 8;
constexpr int senders   = 8;
constexpr int movers    = 4;
constexpr int receivers = 24;

struct Results
{
    explicit Results(int count)
        : seen(count)
    {
        for (auto& mask : seen)
        {
            mask = 0;
        }
    }

    std::vector<std::atomic<unsigned>> seen;
    std::atomic<int>                   errors {0};
    std::atomic<int>                   delivered {0};
};

struct Receiver : Object
{
    Receiver(EventLoop& loop, Results& results)
        : Object(loop)
        , results(results)
    {
        last.fill(-1);
    }

    void check(int id, unsigned kind)
    {
        if (busy.exchange(true))
        {
            ++results.errors;
            return;
        }

        if (!eventLoop().isCurrentThread() || (results.seen[id].fetch_or(kind) & kind))
        {
            ++results.errors;
        }

        if (kind <= 4)
        {
            const int producer = id % senders;
            const int key      = id * 8 + static_cast<int>(kind);

            if (last[producer] >= key)
            {
                ++results.errors;
            }

            last[producer] = key;
        }

        if ((id % 127) == 0)
        {
            std::this_thread::yield();
        }

        ++results.delivered;
        busy = false;
    }

    void receive(int id)
    {
        check(id, 1);
    }

    void event(const Event& value) override
    {
        check(value.type(), 4);
    }

    Results&                 results;
    std::array<int, senders> last;
    std::atomic<bool>        busy {false};
    Signal<int>              signal;
    Signal<int>              blocking;
};
} // namespace

int main(int argc, char** argv)
{
    const unsigned seed   = argc > 1 ? static_cast<unsigned>(std::strtoul(argv[1], nullptr, 10)) : 81723;
    const int      rounds = argc > 2 ? std::atoi(argv[2]) : 500;

    if (rounds < 1 || rounds > 1000000)
    {
        return 2;
    }

    Results                                          results(rounds * senders);
    std::array<Thread, workers>                      pool;
    std::array<std::shared_ptr<Receiver>, receivers> objects;

    for (auto& worker : pool)
    {
        worker.start();
    }

    for (int i = 0; i < receivers; ++i)
    {
        auto& object       = objects[i];
        object             = std::make_shared<Receiver>(pool[i % workers].eventLoop(), results);
        Receiver* receiver = object.get();
        object->signal.connect(object, &Receiver::receive);
        object->signal.connect(object, [receiver](int id) { receiver->check(id, 2); }, ConnectionType::Queued);
        object->blocking
            .connect(object, [receiver](int id) { receiver->check(id, 8); }, ConnectionType::BlockingQueued);
    }

    std::vector<std::thread>        threads;
    std::atomic<int>                ready {0};
    std::atomic<int>                finished {0};
    std::atomic<bool>               go {false};
    std::atomic<unsigned long long> transfers {0};
    std::atomic<unsigned long long> rejected {0};
    std::atomic<unsigned long long> contested {0};
    auto                            start = [&] {
        ++ready;

        while (!go.load())
        {
            std::this_thread::yield();
        }
    };

    for (int i = 0; i < movers; ++i)
    {
        threads.emplace_back([&, i] {
            std::mt19937               random(seed + 100 + i);
            std::array<int, receivers> current {};

            for (int j = 0; j < receivers; ++j)
            {
                current[j] = j % workers;
            }

            start();

            while (finished.load() < senders)
            {
                // Sixteen receivers have exactly one mover, so successful changes
                // can be counted separately from requests racing on the other eight.
                const bool shared = random() % 4 == 0;
                const int  index  = shared ? 16 + random() % 8 : i + movers * (random() % 4);
                const int  next   = (current[index] + 1 + random() % (workers - 1)) % workers;

                if (!objects[index]->moveToThread(pool[next]))
                {
                    ++rejected;
                }
                else if (shared)
                {
                    ++contested;
                }
                else
                {
                    current[index] = next;
                    ++transfers;
                }

                if (random() % 8 == 0)
                {
                    std::this_thread::yield();
                }
            }
        });
    }

    for (int i = 0; i < senders; ++i)
    {
        threads.emplace_back([&, i] {
            std::mt19937 random(seed + i);
            start();

            for (int j = 0; j < rounds; ++j)
            {
                const int   id     = j * senders + i;
                const auto& object = objects[random() % receivers];
                auto&       signal = object->signal;

                if (j % 11 == 0)
                {
                    auto temporary = signal.connect([](int) { });
                    signal(id);
                    temporary.disconnect();
                }
                else
                {
                    signal(id);
                }

                if (!object->postEvent(std::make_shared<Event>(id)))
                {
                    ++results.errors;
                }

                if (j % 16 == 0)
                {
                    object->blocking(id);

                    if ((results.seen[id].load() & 15) != 15)
                    {
                        ++results.errors;
                    }
                }

                if (j % 32 == 0)
                {
                    Receiver* receiver = object.get();

                    if (!Timer::singleShot(random() % 3, object, [receiver, id] { receiver->check(id, 16); }))
                    {
                        ++results.errors;
                    }
                }

                // Keep the backlog bounded even under a sanitizer.
                while (j * senders * 3 > results.delivered.load() + 1024 && !results.errors.load())
                {
                    std::this_thread::yield();
                }
            }

            ++finished;
        });
    }

    while (ready.load() < senders + movers)
    {
        std::this_thread::yield();
    }

    go = true;

    for (auto& thread : threads)
    {
        thread.join();
    }

    const int  expected = senders * (3 * rounds + (rounds + 15) / 16 + (rounds + 31) / 32);
    const auto limit    = std::chrono::steady_clock::now() + std::chrono::seconds(5);

    while (results.delivered.load() < expected && std::chrono::steady_clock::now() < limit)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }

    for (auto& worker : pool)
    {
        worker.stop();
    }

    for (auto& worker : pool)
    {
        worker.join();
    }

    for (int id = 0; id < rounds * senders; ++id)
    {
        const int      round = id / senders;
        const unsigned mask  = 7u | (round % 16 == 0 ? 8u : 0u) | (round % 32 == 0 ? 16u : 0u);

        if (results.seen[id] != mask)
        {
            ++results.errors;
        }
    }

    std::cout << "seed=" << seed << " rounds=" << rounds << " transfers=" << transfers << " contested=" << contested
              << " rejected=" << rejected << " delivered=" << results.delivered << "/" << expected
              << " errors=" << results.errors << std::endl;

    return results.errors || results.delivered != expected || transfers == 0 ? 1 : 0;
}
