#include <qotik/core/Timer.h>

int main()
{
    using namespace qotik;
    EventLoop loop;
    Timer     timer(loop);
    int       calls = 0;
    auto      owner = std::make_shared<Object>(loop);

    if (timer.remainingTime().count() != -1 || !timer.start(5000) || timer.remainingTime().count() <= 0)
    {
        return 1;
    }

    timer.start(0, true);

    if (timer.remainingTime().count() != 0 || Timer::singleShot(-1, loop, [] { }) || Timer::singleShot(0, loop, {}))
    {
        return 2;
    }

    Timer::singleShot(0, owner, [&] { ++calls; });
    owner.reset();
    auto live = std::make_shared<Object>(loop);
    Timer::singleShot(0, live, [&] { calls += 10; });

    if (!Timer::singleShot(std::chrono::milliseconds(2), loop, [&] { loop.stop(); }) || calls != 0)
    {
        return 3;
    }

    loop.run();

    return calls == 10 && timer.remainingTime().count() == -1 && !Timer::singleShot(1, loop, [] { }) ? 0 : 4;
}
