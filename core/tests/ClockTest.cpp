#include <qotik/core/DeadlineTimer.h>
#include <qotik/core/ElapsedTimer.h>
#include <thread>

int main()
{
    using namespace std::chrono;
    qotik::ElapsedTimer  elapsed;
    qotik::DeadlineTimer deadline;

    if (elapsed.isValid() || elapsed.elapsed().count() != 0 || !deadline.hasExpired())
    {
        return 1;
    }

    elapsed.start();
    deadline.setRemainingTime(milliseconds(4));
    std::this_thread::sleep_for(milliseconds(7));

    if (!deadline.hasExpired() || deadline.remainingTime().count() != 0 || elapsed.restart().count() < 4)
    {
        return 2;
    }

    elapsed.invalidate();
    deadline.setRemainingTime(milliseconds(-1));

    if (elapsed.isValid() || !deadline.hasExpired())
    {
        return 3;
    }

    qotik::DeadlineTimer later(60000);
    return !later.hasExpired() && later.remainingTime().count() > 0 && later.remainingTime().count() <= 60000 ? 0 : 4;
}
