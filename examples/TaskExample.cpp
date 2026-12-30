#include <chrono>
#include <iostream>
#include <qotik/core/Task.h>
#include <qotik/core/Thread.h>

using namespace std::chrono_literals;

qotik::Task<int> readValue(qotik::EventLoop::Handle worker)
{
    co_await worker;
    co_await 10ms;
    co_return 42;
}

qotik::Task<> refresh(qotik::EventLoop& mainLoop, qotik::EventLoop::Handle worker)
{
    co_await mainLoop;

    try
    {
        int value = co_await readValue(worker);
        std::cout << value << '\n';
        mainLoop.stop();
    }
    catch (...)
    {
        mainLoop.stop(1);
        throw;
    }
}

int main()
{
    qotik::EventLoop mainLoop;
    qotik::Thread    worker;
    worker.start();

    qotik::Task work = refresh(mainLoop, worker.eventLoop().handle());
    mainLoop.run();
    worker.stop();
    worker.join();
    work.result();

    return 0;
}
