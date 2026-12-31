#include <qotik/core/Application.h>
#include <qotik/gui/Image.h>
#include <qotik/gui/Painter.h>
#include <qotik/gui/Shape.h>

using namespace qotik;

int main()
{
    Application app;
    Image       im(Size(50, 40));
    {
        Painter p(im);
        p.save();
        p.translate(5, 5);
        p.clipPath(Shape::ellipse().outline({0, 0, 30, 30}));
        p.translate(-5, -5);
        if (p.clipRect() != RectF(5, 5, 30, 30))
        {
            return 1;
        }

        p.fillRect({0, 0, 50, 40}, Color::Blue);
        p.save();
        p.clipPath(Shape::rectangle().outline({0, 0, 20, 40}));
        p.intersectClipRect({0, 0, 50, 20});
        p.fillRect({0, 0, 50, 40}, Color::Red);
        p.restore();
        p.fillRect({20, 20, 30, 20}, Color::Green);
        p.restore();
        p.fillRect({40, 0, 10, 40}, Color::White);
        p.clipPath(PainterPath());
        p.fillRect({0, 0, 50, 40}, Color::Black);
    }

    if (im.pixel({6, 6}).alpha() || im.pixel({15, 15}) != Color::Red || im.pixel({25, 15}) != Color::Blue
        || im.pixel({25, 25}) != Color::Green || im.pixel({42, 20}) != Color::White || im.pixel({33, 33}).alpha())
    {
        return 2;
    }

    {
        Painter p(im);
        p.clear(Color::White);
        p.save();
        p.intersectClipRect({0, 0, 20, 40});
        p.intersectClipRect({0, 0, 20, 30});
        p.clipPath(Shape::rectangle().outline({0, 0, 20, 30}));
        p.save();
        p.translate(5, 0);
        p.intersectClipRect({0, 0, 10, 40});
        p.fillRect({0, 0, 50, 40}, Color::Blue);
        p.restore();
        p.fillRect({0, 0, 4, 40}, Color::Red);
        p.restore();
        p.fillRect({25, 0, 25, 40}, Color::Green);

        // Destruction must also unwind unbalanced saved scopes.
        p.save();
        p.clipPath(Shape::ellipse().outline({0, 0, 30, 30}));
        p.save();
        p.intersectClipRect({0, 0, 5, 5});
    }

    if (im.pixel({2, 4}) != Color::Red || im.pixel({8, 4}) != Color::Blue || im.pixel({17, 4}) != Color::White
        || im.pixel({2, 35}) != Color::White || im.pixel({35, 35}) != Color::Green)
    {
        return 3;
    }
}
