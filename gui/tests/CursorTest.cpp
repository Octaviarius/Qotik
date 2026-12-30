#include <qotik/core/Application.h>
#include <qotik/gui/Window.h>

using namespace qotik;

int main()
{
    Application app;
    Window      w;
    if (w.cursor() != Cursor::Arrow)
    {
        return 1;
    }

    for (auto shape : {Cursor::Hand,
                       Cursor::Text,
                       Cursor::Cross,
                       Cursor::Wait,
                       Cursor::Move,
                       Cursor::HorizontalResize,
                       Cursor::VerticalResize,
                       Cursor::Arrow})
    {
        w.setCursor(shape);
        if (w.cursor() != shape)
        {
            return 2;
        }
    }

    return 0;
}
