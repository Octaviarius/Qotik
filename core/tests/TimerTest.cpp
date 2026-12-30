#include <future>
#include <qotik/core/Thread.h>
#include <qotik/core/Timer.h>
#include <stdexcept>

using namespace qotik;

int main()
{
    EventLoop loop;
    Timer     timer(loop);

    if (timer.start(-1) || timer.start(0))
    {
        return 1;
    }

    int ticks = 0;

    timer.timeout.connect([&] {
        ++ticks;

        if (ticks == 1)
        {
            if (timer.isActive() || !timer.isSingleShot())
            {
                throw std::logic_error("Invalid one-shot state");
            }

            timer.start(std::chrono::milliseconds(2));
        }
        else if (ticks == 3)
        {
            timer.stop();
            loop.stop();
        }
    });

    // The first timer is already in the ready queue when the restart runs.
    loop.post([&] {
        timer.start(0, true);

        loop.post([&] {
            if (ticks != 0)
            {
                throw std::logic_error("Stale callback");
            }
        });
    });

    timer.start(0, true);
    loop.run();

    if (ticks != 3 || timer.isActive() || timer.start(1))
    {
        return 2;
    }

    Thread             worker;
    Timer              distant(worker.eventLoop());
    Timer              early(worker.eventLoop());
    std::promise<bool> done;

    early.timeout.connect([&] { done.set_value(worker.eventLoop().isCurrentThread()); });
    distant.start(60000, true);
    worker.start();

    auto result = done.get_future();

    if (!early.start(2, true))
    {
        return 3;
    }

    if (result.wait_for(std::chrono::seconds(3)) != std::future_status::ready || !result.get())
    {
        return 4;
    }

    worker.stop();
    worker.join();

    if (distant.isActive())
    {
        return 5;
    }

    Thread failing;
    failing.eventLoop().post([] { throw std::runtime_error("Worker failure"); });
    failing.start();

    try
    {
        failing.join();

        return 6;
    }
    catch (const std::runtime_error&)
    {
    }

    return 0;
}
