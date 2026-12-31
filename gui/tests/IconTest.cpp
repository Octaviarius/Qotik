#include <qotik/core/Application.h>
#include <qotik/gui/Icon.h>
#include <qotik/gui/Painter.h>

using namespace qotik;

int main()
{
    Application app;
    Image       a(Size(16, 16)), b(Size(32, 32)), off(Size(16, 16)), target(Size(40, 40));
    {
        Painter p(a);
        p.clear(Color::Red);
    }

    {
        Painter p(b);
        p.clear(Color::Green);
    }

    Icon icon;
    if (icon.image({16, 16}, 1))
    {
        return 1;
    }

    icon.add(b);
    icon.add(a);
    icon.add(off, IconMode::Disabled);
    if (icon.image({16, 16}, 1) != &a || icon.image({16, 16}, 1.5f, IconMode::Pressed) != &b
        || icon.image({16, 16}, 3) != &b || icon.image({16, 16}, 2, IconMode::Disabled) != &off)
    {
        return 2;
    }

    {
        Painter p(target);
        p.scale(2, 2);
        p.drawIcon({0, 0, 16, 16}, icon);
    }

    if (target.pixel({10, 10}) != Color::Green)
    {
        return 3;
    }
}
