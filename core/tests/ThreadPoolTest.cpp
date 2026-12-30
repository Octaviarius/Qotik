#include <atomic>
#include <future>
#include <qotik/core/ThreadPool.h>
#include <stdexcept>

namespace
{
using namespace qotik;

void check(bool valid)
{
    if (!valid)
    {
        throw std::runtime_error("Worker pool invariant failed");
    }
}

void checkLimit()
{
    ThreadPool         pool(2);
    std::promise<void> release;
    auto               gate = release.get_future().share();
    std::promise<void> full;
    std::atomic<int>   calls {0};

    for (int i = 0; i < 1000; ++i)
    {
        check(pool.post([&] {
            if (++calls == 2)
            {
                full.set_value();
            }

            gate.wait();
        }));
    }

    full.get_future().wait();
    check(pool.threadCount() == 2 && calls == 2);
    release.set_value();
    pool.waitForDone();
    check(calls == 1000);
}

void checkShutdown()
{
    ThreadPool pool(1);
    check(!pool.post({}));
    check(pool.post([&] { pool.waitForDone(); }));

    try
    {
        pool.waitForDone();
        check(false);
    }
    catch (const std::logic_error&)
    {
    }

    std::promise<void> release;
    std::promise<void> started;
    check(pool.post([&] {
        started.set_value();
        release.get_future().wait();
    }));

    started.get_future().wait();
    bool ran = false;
    check(pool.post([&] { ran = true; }));
    pool.stop();
    release.set_value();
    pool.waitForDone();
    check(!ran && !pool.post([] { }));
}
} // namespace

int main()
{
    checkLimit();
    checkShutdown();

    return 0;
}
