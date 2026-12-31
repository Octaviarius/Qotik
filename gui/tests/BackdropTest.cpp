#include <qotik/core/Application.h>
#include <qotik/gui/Box.h>
#include <qotik/gui/Image.h>
#include <qotik/gui/Painter.h>
#include <qotik/gui/Window.h>

using namespace qotik;

struct Host : Window
{
    bool drawn = false;
    void paintEvent(const PaintEvent&) override
    {
        Painter p(*this);
        p.clear(Color::Red);
        BoxEffects fx;
        fx.backdropBlur = 6;
        Box b;
        b.effects = &fx;
        p.drawBox({0, 0, 90, 90}, b);
        drawn = true;
    }
};

int main()
{
    Application app;
    Host        host;
    host.show();
    app.eventLoop().processEvents();
    if (!host.drawn)
    {
        return 2;
    }

    Image      target(Size(96, 64));
    BoxEffects fx;
    fx.backdropBlur = 8;
    Box glass;
    glass.shape   = Shape::rectangle(12);
    glass.effects = &fx;
    {
        Painter p(target);
        p.clear(Color::Black);
        for (int i = 0; i < 96; i += 4)
        {
            p.fillRect(Rect(i, 0, 2, 64), Color::White);
        }

        p.translate(16, 12);
        p.drawBox({0, 0, 64, 40}, glass);
    }

    const int center = target.pixel({48, 32}).red();
    if (center < 90 || center > 170 || target.pixel({16, 12}) != Color::White || target.pixel({2, 20}) != Color::Black)
    {
        return 1;
    }

    for (int i = 0; i < 32; ++i)
    {
        const auto color = i % 2 ? Color::Blue : Color::Red;
        {
            Painter p(target);
            p.clear(Color::Black);
            const int width = 32 + 2 * (i % 16);
            p.drawBox({16, 12, float(width), 40}, glass);
            p.fillRect({0, 0, 96, 64}, color);
            p.drawBox({16, 12, float(width), 40}, glass);
        }

        if (target.pixel({32, 32}) != color)
        {
            return 3;
        }
    }

    {
        Painter p(target);
        p.clear(Color::Black);
        p.save();
        p.intersectClipRect({0, 0, 72, 64});
        p.save();
        p.save();
        p.intersectClipRect({0, 0, 32, 64});
        p.translate(1, 0);
        p.drawBox({0, 0, 64, 40}, glass);
        p.fillRect({0, 0, 95, 64}, Color::Blue);
        p.restore();
        p.drawBox({0, 0, 64, 40}, glass);
        p.restore();
        p.fillRect({40, 0, 56, 64}, Color::Red);
        p.restore();
        p.fillRect({80, 0, 16, 64}, Color::Green);
    }

    if (target.pixel({10, 50}) != Color::Blue || target.pixel({36, 50}) != Color::Black
        || target.pixel({60, 50}) != Color::Red || target.pixel({75, 50}) != Color::Black
        || target.pixel({90, 50}) != Color::Green)
    {
        return 4;
    }
}
