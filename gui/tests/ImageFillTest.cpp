#include <qotik/core/Application.h>
#include <qotik/gui/Box.h>
#include <qotik/gui/Image.h>
#include <qotik/gui/Painter.h>

using namespace qotik;
#include <stdexcept>
int main()
{
    Application app;
    Image       source(Size(12, 12)), out(Size(40, 20));
    {
        Painter p(source);
        p.clear(Color::Red);
        p.fillRect({2, 2, 8, 8}, Color::Blue);
    }

    ImageBrush brush(source);
    brush.slices = {2, 2, 2, 2};
    Box        b;
    BoxEffects fx;
    fx.backgrounds   = {brush};
    b.effects        = &fx;
    const auto paint = [&](ImageFit fit) {
        brush.fit = fit;
        Painter p(out);
        p.clear(Color::Transparent);
        p.drawBox({0, 0, 40, 20}, b);
    };

    paint(ImageFit::Original);
    if (out.pixel({12, 10}).alpha() || out.pixel({15, 10}) != Color::Red)
    {
        return 1;
    }

    paint(ImageFit::Contain);
    if (out.pixel({8, 10}).alpha() || out.pixel({11, 10}).red() < 200)
    {
        return 2;
    }

    paint(ImageFit::Cover);
    if (out.pixel({20, 1}).blue() < 240)
    {
        return 3;
    }

    paint(ImageFit::Tile);
    if (out.pixel({13, 5}) != Color::Red || out.pixel({16, 5}) != Color::Blue)
    {
        return 4;
    }

    paint(ImageFit::NineSlice);
    if (out.pixel({1, 1}) != Color::Red || out.pixel({5, 5}) != Color::Blue || out.pixel({38, 11}) != Color::Red)
    {
        return 5;
    }

    paint(ImageFit::Stretch);
    if (out.pixel({3, 5}).red() < 240)
    {
        return 6;
    }

    brush.slices = {7, 7, 7, 7};
    try
    {
        paint(ImageFit::NineSlice);
        return 7;
    }
    catch (const std::invalid_argument&)
    {
    }
}
