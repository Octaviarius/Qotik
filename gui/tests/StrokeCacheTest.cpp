#include <qotik/core/Application.h>
#include <qotik/gui/Image.h>
#include <qotik/gui/Painter.h>
#include <qotik/gui/PainterPath.h>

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
