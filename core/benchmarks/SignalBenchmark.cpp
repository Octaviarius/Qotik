#include <chrono>
#include <iostream>
#include <qotik/core/Signal.h>
#include <qotik/core/Thread.h>
#include <stdexcept>
#include <thread>
#include <vector>

namespace
{
using Clock                         = std::chrono::steady_clock;
thread_local unsigned long long sum = 0;

void report(const char* mode, int slots, int producers, int iterations, Clock::time_point start)
{
    const auto time = std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - start);

    std::cout << mode << ',' << slots << ',' << producers << ',' << double(time.count()) / (iterations * producers)
              << '\n';
}

void direct(int slots, int producers)
{
    qotik::Signal<unsigned> signal;

    for (int i = 0; i < slots; ++i)
    {
        signal.connect([](unsigned value) { sum += value; });
    }

    const int                iterations = 400000 / producers;
    std::vector<std::thread> senders;
    std::atomic<int>         ready {0};
    std::atomic<bool>        go {false};

    for (int i = 0; i < producers; ++i)
    {
        senders.emplace_back([&] {
            ++ready;

            while (!go.load())
            {
                std::this_thread::yield();
            }

            for (int j = 0; j < iterations; ++j)
            {
                signal(1);
            }

            if (sum != static_cast<unsigned>(iterations * slots))
            {
                throw std::runtime_error("Invalid direct count");
            }
        });
    }

    while (ready.load() != producers)
    {
        std::this_thread::yield();
    }

    const auto start = Clock::now();
    go               = true;

    for (auto& sender : senders)
    {
        sender.join();
    }

    report("direct", slots, producers, iterations, start);
}

void queued()
{
    qotik::Thread           worker;
    qotik::Signal<unsigned> signal;
    auto                    receiver   = std::make_shared<qotik::Object>(worker.eventLoop());
    int                     calls      = 0;
    const int               iterations = 60000;

    signal.connect(receiver, [&](unsigned value) { calls += value; });
    worker.start();
    const auto start = Clock::now();

    for (int i = 0; i < iterations; ++i)
    {
        signal(1);
    }

    worker.eventLoop().handle().invokeBlocking([] { });
    report("queued", 1, 1, iterations, start);
    worker.stop();
    worker.join();

    if (calls != iterations)
    {
        throw std::runtime_error("Invalid queued count");
    }
}
} // namespace

int main()
{
    std::cout << "mode,slots,producers,ns_per_emission\n";

    for (int producers : {1, 4})
    {
        for (int slots : {0, 1, 8, 32})
        {
            direct(slots, producers);
        }
    }

    queued();
}
