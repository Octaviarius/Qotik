#include <qotik/core/Application.h>
#include <qotik/gui/Gradient.h>
#include <qotik/gui/Image.h>
#include <qotik/gui/Painter.h>
#include <qotik/gui/PainterPath.h>

using namespace qotik;
#include <stdexcept>
int main()
{
    Application app;
    Image       image(Size(20, 20));
    PainterPath path;
    path.moveTo(0, 0);
    path.lineTo(20, 0);
    path.lineTo(20, 20);
    path.lineTo(0, 20);
    path.closeSubpath();
    Gradient fill = {
        {              0,                0},
        {             20,                0},
        0,
        {{0, Color::Red}, {1, Color::Blue}}
    };

    auto render = [&](Image& target) {
        {
            Painter p(target);
            p.clear(Color::White);
            p.fillPath(path, fill);
        }

        return target.pixel({10, 10});
    };

    const auto initial = render(image);
    for (int i = 0; i < 24; ++i)
    {
        Image reference(Size(20, 20));
        fill.stops[1].position = 1.f - i * .02f;
        if (render(image) != render(reference) || render(image) != render(reference))
        {
            return 1;
        }
    }

    fill.stops[1].position = 1;
    if (render(image) != initial)
    {
        return 2;
    }

    fill.radius = 10;
    if (render(image) == initial)
    {
        return 3;
    }

    fill.stops[1].color = Color::Red;
    if (render(image) != Color::Red)
    {
        return 4;
    }

    fill.stops[1].position = -1;
    try
    {
        render(image);
        return 5;
    }
    catch (const std::invalid_argument&)
    {
    }

    return 0;
}
