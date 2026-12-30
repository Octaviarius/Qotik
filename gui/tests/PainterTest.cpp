#include <qotik/core/Application.h>
#include <qotik/gui/Painter.h>
#include <qotik/gui/PainterPath.h>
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
        p.setBrush(Color(10, 20, 30, 128));
        p.setPen(Pen(Color::Green, 2));
        p.save();
        PainterPath circle;
        circle.arcTo({100, 70, 50, 50}, 0, 360);
        p.fillPath(circle, Brush(Color::Green));
        p.strokePath(circle, Pen(Color::Blue, 3));
        p.strokePathInside(circle, Pen(Color::Red, 1.5f));
        p.strokePathInside(PainterPath(), Pen(Color::Blue));
        p.strokePathInside(circle, Pen(Color::Blue, 0));
        p.drawLine({0, 0}, {15, 15});
        p.drawEllipse({20, 20, 40, 30});
        p.drawRect(Rect(40, 40, 20, 20));
        p.drawRoundedRect({60, 60, 30, 30}, 50);
        p.save();
        p.rotate(30);
        p.shear(.1f, 0);
        p.scale(2, 1);
        p.drawRect({1, 1, 10, 10});
        p.restore();
        p.drawPolygon({
            {120, 10},
            {170, 10},
            {150, 35},
            {100, 35}
        });

        p.restore();
        if (p.pen().width() != 2 || p.brush().color().alpha() != 128)
        {
            return;
        }

        p.setPen(Pen());
        p.setBrush(Brush());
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
