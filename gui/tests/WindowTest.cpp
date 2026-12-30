#include <qotik/core/Application.h>
#include <qotik/gui/Window.h>
#include <stdexcept>

int main()
{
    try
    {
        qotik::Window invalid;
        return 1;
    }
    catch (const std::logic_error&)
    {
    }

    qotik::Application app;
    qotik::Window      window;
    window.setTitle(u8"Qotik \u041e\u043a\u043d\u043e");
    window.resize(320, 200);
    window.move(80, 90);
    if (window.size() != qotik::Size(320, 200) || window.position() != qotik::Point(80, 90) || window.isVisible())
    {
        return 2;
    }

    window.show();
    window.hide();
    window.show();
    if (!window.isVisible())
    {
        return 3;
    }

    window.close();
    return window.isVisible() ? 4 : app.exec();
}
