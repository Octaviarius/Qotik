#include <qotik/core/Application.h>
#include <qotik/gui/Box.h>
#include <qotik/gui/Image.h>
#include <qotik/gui/Painter.h>

using namespace qotik;

int main()
{
    Application app;
    Box         b;
    BoxEffects  fx;
    b.effects    = &fx;
    b.background = Color::White;
    Shadow outer;
    outer.offset = {4, 5};
    outer.spread = 2;
    outer.blur   = 6;
    outer.color  = Color::Black;
    Shadow inner;
    inner.inset  = true;
    inner.offset = {0, 5};
    inner.color  = Color::Red;
    inner.blur   = 3;
    fx.shadows   = {outer, inner};
    RectF r(12, 12, 46, 26);
    if (b.visualBounds(r) != RectF(8, 9, 62, 42))
    {
        return 1;
    }

    Image im(Size(80, 60));
    for (int i = 0; i < 2; ++i)
    {
        Painter p(im);
        p.clear(Color::Transparent);
        p.drawBox(r, b);
    }

    if (im.pixel({32, 12}).green() > 10 || im.pixel({32, 26}) != Color::White
        || im.pixel({32, 40}).alpha() <= im.pixel({32, 47}).alpha() || im.pixel({32, 52}).alpha())
    {
        return 2;
    }

    fx.shadows[0].blur = 0;
    fx.shadows[1].blur = 0;
    {
        Painter p(im);
        p.clear(Color::Transparent);
        p.drawBox(r, b);
    }

    if (im.pixel({32, 41}) != Color::Black || im.pixel({32, 12}) != Color::Red || im.pixel({32, 48}).alpha())
    {
        return 3;
    }
}
