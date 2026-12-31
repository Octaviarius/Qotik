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

    // The first draw must keep its endpoints when the second draw changes
    // direction in the same BeginDraw/EndDraw batch.
    fill.radius   = 0;
    fill.stops[1] = {1, Color::Blue};
    {
        Painter p(image);
        p.save();
        p.intersectClipRect(Rect(0, 0, 20, 10));
        p.fillPath(path, fill);
        p.restore();
        fill.start = {20, 0};
        fill.end   = {0, 0};
        p.intersectClipRect(Rect(0, 10, 20, 10));
        p.fillPath(path, fill);
    }

    Image reference(image.size());
    {
        Painter p(reference);
        p.fillPath(path, fill);
    }

    for (int x = 0; x < 20; ++x)
    {
        if (image.pixel({x, 15}) != reference.pixel({x, 15}))
        {
            return 6;
        }
    }

    fill.start = {0, 0};
    fill.end   = {20, 0};
    if (image.pixel({10, 5}) != initial)
    {
        return 7;
    }

    // Cycle beyond the working set, then reuse a smaller sequence across
    // eviction and growth. Include changes of brush type and endpoints.
    for (int pass = 0; pass < 4; ++pass)
    {
        for (int i = 0; i < (pass ? 40 : 120); ++i)
        {
            fill.stops[1].color = Color(14, i, 244);
            fill.radius         = (i % 3 == 0) ? 10.f : 0.f;
            fill.start          = {float(pass), 0};
            Image fresh(image.size());
            if (render(image) != render(fresh))
            {
                return 8;
            }
        }
    }

    return 0;
}
