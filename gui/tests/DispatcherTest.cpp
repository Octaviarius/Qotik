#include <qotik/core/Application.h>
#include <qotik/core/Timer.h>
#include <qotik/gui/Gui.h>
#include <thread>
#include <windows.h>

int main()
{
    {
        qotik::Application app;
        PostQuitMessage(42);
        if (!app.eventLoop().processEvents() || app.exec() != 42)
        {
            return 1;
        }
    }

    {
        qotik::Application app;
        qotik::Timer       timer(app.eventLoop());
        timer.timeout.connect([] { PostQuitMessage(17); });
        if (!timer.start(5, true) || app.exec() != 17)
        {
            return 2;
        }
    }

    qotik::Application app;
    std::thread        worker([&] {
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        app.eventLoop().post([&] { app.quit(7); });
    });

    int status = app.exec();
    worker.join();
    return status == 7 ? 0 : 3;
}
