#include <qotik/core/Application.h>
#include <qotik/gui/Image.h>
#include <qotik/gui/Painter.h>
#include <qotik/gui/PainterPath.h>
#include <qotik/gui/Shape.h>

using namespace qotik;

PainterPath rectangle(float x)
{
    PainterPath path;
    path.moveTo(x, 1);
    path.lineTo(21, 1);
    path.lineTo(21, 21);
    path.lineTo(x, 21);
    path.closeSubpath();
    return path;
}

int main()
{
    Application app;
    Image       image(Size(96, 48));
    auto        path = rectangle(1);
    {
        Painter painter(image);
        painter.clear(Color::Transparent);
        painter.strokePathInside(path, Pen(Color::Blue, 2));
        painter.translate(24, 0);
        painter.strokePathInside(rectangle(1), Pen(Color::Red, 2));
        painter.translate(24, 0);
        painter.strokePathInside(path, Pen(Color::Blue, 5));
        path.clear();
        path = rectangle(6);
        painter.translate(24, 0);
        painter.strokePathInside(path, Pen(Color::Red, 2));
    }

    if (image.pixel({2, 10}) != Color::Blue || image.pixel({26, 10}) != Color::Red
        || image.pixel({52, 10}) != Color::Blue)
    {
        return 1;
    }

    if (image.pixel({4, 10}).alpha() || image.pixel({74, 10}).alpha() || image.pixel({79, 10}) != Color::Red)
    {
        return 2;
    }

    // Reuse both bands after the previous target and its brushes are gone.
    for (int x : {0, 8, 1})
    {
        Image       target(Size(56, 32));
        const auto  outline = Shape::rectangle(1).outline({0, 0, 40, 24});
        const Color edge    = x ? Color::Red : Color::Blue;
        {
            Painter painter(target);
            painter.clear(Color::White);
            painter.translate(static_cast<float>(x), 0);
            painter.strokePathInside(outline, Pen(Color::Black, 2));
            painter.strokePathInside(outline, Pen(edge, 1));
        }

        if (target.pixel({x, 12}) != edge || target.pixel({x + 1, 12}) != Color::Black
            || target.pixel({x + 2, 12}) != Color::White || target.pixel({x + 40, 12}) != Color::White)
        {
            return 3;
        }
    }

    {
        Painter painter(image);
        painter.clear(Color::Transparent);
        for (int i = 0; i < 80; ++i)
        {
            painter.strokePathInside(rectangle(1 + i / 100.f), Pen(Color::Blue, 1));
        }

        // Revisit both bands after streaming distinct widths of the same contour.
        const auto fixed = rectangle(1);
        for (int i = 0; i < 130; ++i)
        {
            painter.strokePathInside(fixed, Pen(Color::Blue, 1 + i / 32.f));
        }

        painter.translate(0, 24);
        painter.strokePathInside(fixed, Pen(Color::Red, 3));
        painter.strokePathInside(fixed, Pen(Color::Blue, 1));
    }

    return image.pixel({1, 34}) != Color::Blue || image.pixel({3, 34}) != Color::Red || image.pixel({4, 34}).alpha();
}
