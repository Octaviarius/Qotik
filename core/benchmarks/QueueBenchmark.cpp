#include <chrono>
#include <cstdlib>
#include <iostream>
#include <new>
#include <qotik/core/Signal.h>
#include <qotik/core/Timer.h>
#include <stdexcept>

namespace
{
thread_local bool        counting    = false;
thread_local std::size_t allocations = 0;

void check(bool ok)
{
    if (!ok)
    {
        throw std::runtime_error("Queue benchmark invariant failed");
    }
}
} // namespace

// Count scalar C++ allocation requests on the submitting thread in a static build.
void* operator new(std::size_t size)
{
    if (counting)
    {
        ++allocations;
    }

    if (void* data = std::malloc(size ? size : 1))
    {
        return data;
    }

    throw std::bad_alloc();
}

void operator delete(void* data) noexcept
{
    std::free(data);
}

#if defined(__cpp_sized_deallocation)
void operator delete(void* data, std::size_t) noexcept
{
    std::free(data);
}
#endif

namespace
{
using namespace qotik;
using Clock = std::chrono::steady_clock;

void measureAllocations(bool tracked)
{
    const int   count = 100000;
    EventLoop   loop;
    auto        receiver = std::make_shared<Object>(loop);
    Signal<int> signal;
    int         calls = 0;
    auto        slot  = [&](int id) { check(calls++ == id); };

    if (tracked)
    {
        signal.connect(receiver, slot, ConnectionType::Queued);
    }
    else
    {
        signal.connect(loop, slot, ConnectionType::Queued);
    }

    signal(0);
    check(loop.processEvents());
    calls       = 0;
    allocations = 0;
    counting    = true;

    for (int i = 0; i < count; ++i)
    {
        signal(i);
    }

    counting            = false;
    const auto requests = allocations;
    check(loop.processEvents() && calls == count);

    std::cout << (tracked ? "object" : "loop") << ",allocations," << count << ',' << double(requests) / count << '\n';
}

void measureMove(int count, int stride)
{
    EventLoop   source;
    EventLoop   destination;
    auto        receiver = std::make_shared<Object>(source);
    Signal<int> signal;
    int         moved = 0;
    int         other = 0;

    signal.connect(
        receiver,
        [&](int id) { check(destination.isCurrentThread() && id == moved++); },
        ConnectionType::Queued);

    int submitted = 0;

    for (int i = 0; i < count; ++i)
    {
        if (i % stride == 0)
        {
            signal(submitted++);
        }
        else
        {
            source.post([&] { ++other; });
        }
    }

    // Make even the fastest case run well beyond the clock resolution.
    int        repeats = 0;
    const auto start   = Clock::now();

    do
    {
        for (int i = 0; i < 32; ++i)
        {
            check(receiver->moveToThread(repeats % 2 == 0 ? destination : source));
            ++repeats;
        }
    } while (Clock::now() - start < std::chrono::milliseconds(25));

    check(receiver->moveToThread(destination));
    ++repeats;
    const auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - start).count();

    destination.processEvents();
    source.processEvents();
    check(moved == submitted && other == count - submitted);

    std::cout << (stride == 1 ? "dense" : "mixed") << ",move_ns," << count << ',' << double(ns) / repeats << '\n';
}

void measureDeadlines(int count, int moving)
{
    EventLoop source;
    EventLoop destination;
    auto      receiver   = std::make_shared<Object>(source);
    auto      stationary = std::make_shared<Object>(source);
    int       delivered  = 0;
    int       remaining  = 0;

    // Leave both loops idle so even due timers stay in the deadline index.
    for (int i = 0; i < count; ++i)
    {
        if (i < moving)
        {
            check(Timer::singleShot(0, receiver, [&] {
                check(destination.isCurrentThread());
                ++delivered;
            }));
        }
        else
        {
            check(Timer::singleShot(0, stationary, [&] {
                check(source.isCurrentThread());
                ++remaining;
            }));
        }
    }

    int        repeats = 0;
    const auto start   = Clock::now();

    do
    {
        for (int i = 0; i < 4; ++i)
        {
            check(receiver->moveToThread(repeats % 2 == 0 ? destination : source));
            ++repeats;
        }
    } while (Clock::now() - start < std::chrono::milliseconds(25));

    check(receiver->moveToThread(destination));
    ++repeats;
    const auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - start).count();

    destination.processEvents();
    source.processEvents();
    check(delivered == moving && remaining == count - moving);

    std::cout << (moving == 1 ? "one_timer" : "all_timers") << ",move_ns," << count << ',' << double(ns) / repeats
              << '\n';
}
} // namespace

int main()
{
    std::cout << "mode,metric,jobs,value\n";
    measureAllocations(false);
    measureAllocations(true);

    for (int count : {1000, 100000})
    {
        measureMove(count, 1);
        measureMove(count, 4);
        measureDeadlines(count, 1);
        measureDeadlines(count, count);
    }
}
