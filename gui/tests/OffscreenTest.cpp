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
    Image       source(Size(8, 8));
    Image       dest(Size(16, 16));
    if (source.pixel({}) != Color::Transparent)
    {
        return 1;
    }

    {
        Painter p(source);
        p.fillRect({0, 0, 8, 8}, Color::Blue);
        try
        {
            source.pixel({});
            return 2;
        }
        catch (const std::logic_error&)
        {
        }

        try
        {
            Painter nested(source);
            return 3;
        }
        catch (const std::logic_error&)
        {
        }
    }

    {
        Painter p(dest);
        p.drawImage({0, 0, 16, 16}, source);
        p.translate(8, 8);
        p.rotate(90);
        p.fillRect({0, 0, 4, 4}, Color::Green);
    }

    if (dest.pixel({5, 9}) != Color::Green || dest.pixel({10, 10}) != Color::Blue)
    {
        return 4;
    }

    {
        Painter     p(source);
        PainterPath path;
        path.moveTo(0, 0);
        path.lineTo(8, 0);
        path.lineTo(8, 8);
        path.lineTo(0, 8);
        path.closeSubpath();
        Gradient fill = {
            {              0,                0},
            {              8,                0},
            0,
            {{0, Color::Red}, {1, Color::Blue}}
        };

        p.fillPath(path, fill);
    }

    return source.pixel({1, 1}).red() > source.pixel({6, 1}).red() ? 0 : 5;
}
