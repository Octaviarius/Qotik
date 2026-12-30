#include <qotik/core/Application.h>
#include <qotik/gui/Gradient.h>
#include <qotik/gui/Painter.h>
#include <qotik/gui/PainterPath.h>
#include <qotik/gui/Window.h>

using namespace qotik;

#include <stdexcept>
struct Probe : Window
{
    bool ok = false;
    void paintEvent(const PaintEvent&) override
    {
        Painter     p(*this);
        PainterPath path;
        path.arcTo({1, 1, 80, 80}, 0, 360);
        Gradient g = {
            {1, 1},
            {81, 81},
            0,
            {{0, Color::Blue}, {.5f, Color::Green}, {1, Color::Red}}
        };

        p.fillPath(path, g);
        g.radius = 45;
        p.fillPath(path, g);
        g.stops[2].position = .2f;
        try
        {
            p.fillPath(path, g);
        }
        catch (const std::invalid_argument&)
        {
            ok = true;
        }
    }
};

int main()
{
    Application app;
    Probe       w;
    w.show();
    app.eventLoop().processEvents();
    return w.ok ? 0 : 1;
}
