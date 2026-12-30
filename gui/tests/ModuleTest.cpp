#include <qotik/core/Application.h>
#include <qotik/gui/Gui.h>
#include <thread>

int main()
{
    for (int i = 0; i < 2; ++i)
    {
        if (qotik::isGuiThread())
        {
            return 1;
        }

        qotik::Application app;
        bool               worker = true;
        std::thread([&] { worker = qotik::isGuiThread(); }).join();

        if (!qotik::isGuiThread() || worker)
        {
            return 2;
        }
    }

    return qotik::isGuiThread() ? 3 : 0;
}
