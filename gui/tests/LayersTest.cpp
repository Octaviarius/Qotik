#include <qotik/core/Application.h>
#include <qotik/gui/Box.h>
#include <qotik/gui/Image.h>
#include <qotik/gui/Painter.h>

using namespace qotik;

int main()
{
    Application app;
    Image       im(Size(80, 40));
    Gradient    g = {
        {               0,                 0},
        {              80,                 0},
        0,
        {{0, Color::Blue}, {1, Color::Green}}
    };

    BoxEffects fx;
    fx.backgrounds = {g, Color(255, 0, 0, 128)};
    Box box;
    box.effects = &fx;
    box.shape   = Shape::capsule();
    box.border  = Pen(Color::White, 2);
    {
        Painter painter(im);
        painter.drawBox({0, 0, 80, 40}, box);
    }

    auto a = im.pixel({10, 20}), b = im.pixel({70, 20});
    if (a.blue() <= a.green() || b.green() <= b.blue() || a.red() < 125 || b.red() < 125)
    {
        return 1;
    }

    if (im.pixel({0, 0}).alpha() || im.pixel({40, 1}) != Color::White)
    {
        return 2;
    }
}
