#include <qotik/core/Application.h>
#include <qotik/gui/Box.h>
#include <qotik/gui/Image.h>
#include <qotik/gui/Painter.h>

using namespace qotik;

int main()
{
    Application app;
    Image       im(Size(100, 60));
    Box         b;
    BoxEffects  fx;
    Borders     sides;
    sides.top         = Pen(Color::Blue, 3);
    sides.bottom      = Pen(Color::Red, 4);
    sides.left        = Pen(Color::Green, 2);
    fx.borders        = &sides;
    fx.outline.offset = 3;
    fx.outline.pen    = Pen(Color::Black, 3);
    b.effects         = &fx;
    b.shape           = Shape::rectangle(8);
    const RectF r(10, 10, 80, 40);
    if (b.visualBounds(r) != RectF(4, 4, 92, 52))
    {
        return 1;
    }

    {
        Painter p(im);
        p.drawBox(r, b);
    }

    if (im.pixel({50, 5}) != Color::Black || im.pixel({50, 8}).alpha() || im.pixel({50, 11}) != Color::Blue
        || im.pixel({50, 48}) != Color::Red || im.pixel({10, 30}) != Color::Green || im.pixel({89, 30}).alpha())
    {
        return 2;
    }
}
