#include <qotik/core/Application.h>
#include <qotik/gui/Painter.h>
#include <qotik/gui/Window.h>
#include <stdexcept>
using namespace qotik;

struct Probe : Window
{
    bool valid = false;

    void paintEvent(const PaintEvent& event) override
    {
        Painter p(*this);
        p.clear(Color::White);
        const auto initial = p.clipRect();
        p.save();
        p.setPen(Color::Blue);
        p.setBrush(Color::Green);
        p.translate(5, 10);
        p.intersectClipRect({0, 0, 20, 25});
        p.fillRect({0, 0, 80, 40}, Color::Blue);
        if (p.clipRect() != RectF(0, 0, 20, 25) || p.origin() != PointF(5, 10))
        {
            return;
        }

        p.restore();
        valid = p.clipRect() == initial && initial == RectF(event.rect) && p.origin() == PointF()
             && !p.brush().isEnabled() && p.pen().color() == Color::Black;
    }
};

int main()
{
    Application app;
    Probe       w;
    try
    {
        Painter invalid(w);
        return 1;
    }
    catch (const std::logic_error&)
    {
    }

    w.show();
    app.eventLoop().processEvents();
    app.eventLoop().processEvents();
    if (!w.valid)
    {
        return 2;
    }

    w.valid = false;
    w.resize(310, 180);
    app.eventLoop().processEvents();
    return w.valid ? 0 : 3;
}
