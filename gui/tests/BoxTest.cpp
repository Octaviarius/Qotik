#include <qotik/core/Application.h>
#include <qotik/gui/Box.h>
#include <qotik/gui/Image.h>
#include <qotik/gui/Painter.h>

using namespace qotik;

int main()
{
    Application app;
    Box         box;
    const RectF r(4, 4, 32, 20);
    if (!box.visualBounds(r).isEmpty())
    {
        return 1;
    }

    box.background = Color::Blue;
    box.border     = Pen(Color::Red, 3);
    box.opacity    = 0.5f;
    if (box.visualBounds(r) != r)
    {
        return 2;
    }

    Image image(Size(80, 40));
    {
        Painter p(image);
        p.drawBox(r, box);
        box.opacity = 1;
        box.shape   = Shape::capsule();
        p.drawBox({40, 4, 32, 20}, box);
        if (p.pen().color() != Color::Black || p.brush().isEnabled())
        {
            return 3;
        }
    }

    if (image.pixel({3, 6}).alpha() || image.pixel({40, 4}).alpha() || image.pixel({41, 14}) != Color::Red
        || image.pixel({56, 14}) != Color::Blue)
    {
        return 4;
    }

    for (const int x : {5, 16})
    {
        const int a = image.pixel({x, 14}).alpha();
        if (a < 127 || a > 128)
        {
            return 5;
        }
    }

    const auto path = Shape::rectangle().outline({1, 1, 16, 16});
    box.shape       = Shape::path(path);
    if (box.visualBounds(r) != RectF(1, 1, 16, 16))
    {
        return 6;
    }

    {
        Painter p(image);
        p.drawBox(r, box);
        box.shape = Shape::slanted(4, 3);
        p.drawBox({40, 26, 30, 12}, box);
    }

    if (image.pixel({2, 2}) != Color::Red || image.pixel({55, 32}) != Color::Blue)
    {
        return 7;
    }
}
