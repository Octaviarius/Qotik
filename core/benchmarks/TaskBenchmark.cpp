#include "Allocation.h"

#include <chrono>
#include <iostream>
#include <qotik/core/Task.h>
#include <qotik/core/Thread.h>
#include <stdexcept>
#include <vector>

namespace
{
using namespace qotik;
using Clock = std::chrono::steady_clock;

void check(bool valid)
{
    if (!valid)
    {
        throw std::runtime_error("Task benchmark invariant failed");
    }
}

Task<int> immediate(int value)
{
    co_return value;
}

Task<int> pending(EventLoop& loop, int value)
{
    co_await loop;
    co_return value;
}

Task<> repeat(EventLoop& first, EventLoop& second, int count)
{
    for (int i = 0; i < count; ++i)
    {
        if (i % 2)
        {
            co_await first;
        }
        else
        {
            co_await second;
        }
    }
}

double elapsed(Clock::time_point start, int count)
{
    return std::chrono::duration<double, std::nano>(Clock::now() - start).count() / count;
}

void measure()
{
    const int              count = 100000;
    EventLoop              loop;
    std::vector<Task<int>> tasks;
    tasks.reserve(count);

    requests   = 0;
    auto start = Clock::now();

    for (int i = 0; i < count; ++i)
    {
        check(immediate(i).result() == i);
    }

    auto duration = elapsed(start, count);
    auto calls    = requests;
    std::cout << "immediate_ns," << duration << '\n' << "immediate_allocations," << double(calls) / count << '\n';

    requests     = 0;
    auto initial = live;
    peak         = live;

    for (int i = 0; i < count; ++i)
    {
        tasks.push_back(pending(loop, i));
    }

    const auto bytes = peak - initial;
    const auto frame = firstRequest;
    calls            = requests;
    check(loop.processEvents());

    for (int i = 0; i < count; ++i)
    {
        check(tasks[i].result() == i);
    }

    std::cout << "first_bytes," << frame << '\n'
              << "pending_bytes," << bytes << '\n'
              << "pending_allocations," << double(calls) / count << '\n';

    requests  = 0;
    start     = Clock::now();
    auto work = repeat(loop, loop, count);
    loop.post([&] { check(!work.isFinished()); });

    while (loop.processEvents())
    {
    }

    work.result();
    duration = elapsed(start, count);
    calls    = requests;
    std::cout << "yield_ns," << duration << '\n' << "yield_allocations," << double(calls) / count << '\n';
}
} // namespace

int main()
{
    measure();

    // Disable the single-threaded counters before launching either worker.
    counting = false;
    Thread first;
    Thread second;
    first.start();
    second.start();
    const int count = 10000;
    auto      start = Clock::now();
    repeat(first.eventLoop(), second.eventLoop(), count).result();
    const auto duration = elapsed(start, count);
    first.stop();
    second.stop();
    first.join();
    second.join();

    std::cout << "switch_ns," << duration << '\n';
    return 0;
}
