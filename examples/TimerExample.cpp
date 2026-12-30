#include <qotik/core/Application.h>
#include <qotik/core/Timer.h>

int main()
{
    qotik::Application app;
    qotik::Timer       timer(app.eventLoop());
    int                calls = 0;

    timer.timeout.connect(
        app.eventLoop(),
        [&] {
            ++calls;
            app.quit();
        },
        qotik::ConnectionType::Queued);

    if (!timer.start(10, true))
    {
        return 1;
    }

    const int result = app.exec();

    return result == 0 && calls == 1 ? 0 : 2;
}
