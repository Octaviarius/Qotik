#include <qotik/core/Application.h>
#include <qotik/gui/Box.h>
#include <qotik/gui/Image.h>
#include <qotik/gui/Painter.h>

using namespace qotik;

int main()
{
    Application app;
    Image       im(Size(160, 24));
    Box         b;
    BoxEffects  fx;
    b.effects      = &fx;
    b.background   = Color::fromRgb(0x808080);
    fx.bevel.width = 6;
    {
        Painter p(im);
        for (int i = 0; i < 4; i++)
        {
            fx.bevel.type = Bevel::Type(i);
            p.drawBox(Rect(40 * i, 0, 40, 24), b);
        }
    }

    for (int i = 0; i < 4; i++)
    {
        const auto top    = im.pixel({40 * i + 20, 1}).red();
        const auto bottom = im.pixel({40 * i + 20, 22}).red();
        if ((i % 2 == 0) != (top > bottom) || top == bottom)
        {
            return 1;
        }

        const auto mid = im.pixel({40 * i + 20, 4}).red();
        if ((mid > 128) == (top > 128) && i >= 2)
        {
            return 2;
        }
    }
}
