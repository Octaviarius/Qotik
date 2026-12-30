#include <qotik/core/Application.h>
#include <qotik/widgets/Widgets.h>
#include <thread>

int main()
{
    for (int i = 0; i < 2; ++i)
    {
        if (qotik::widgetsAvailable())
        {
            return 1;
        }

        qotik::Application app;
        bool               worker = true;
        std::thread([&] { worker = qotik::widgetsAvailable(); }).join();

        if (!qotik::widgetsAvailable() || worker)
        {
            return 2;
        }
    }

    return qotik::widgetsAvailable() ? 3 : 0;
}
