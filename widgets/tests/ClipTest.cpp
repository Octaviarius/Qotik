#include <qotik/core/Application.h>
#include <qotik/widgets/WidgetWindow.h>

using namespace qotik;

#include <qotik/gui/Painter.h>

struct Probe : Widget
{
    using Widget::Widget;
    PointF origin;
    RectF  area;

    void paintEvent(Painter& painter) override
    {
        origin = painter.origin();
        area   = painter.clipRect();
    }
};

int main()
{
    Application  app;
    WidgetWindow w;
    Widget       container(&w.root());
    container.setGeometry({10, 12, 100, 80});
    Probe p(&container), outside(&container);
    p.setGeometry({-5, 50, 40, 60});
    outside.setGeometry({101, 0, 10, 10});
    w.show();
    app.eventLoop().processEvents();
    return p.origin == PointF(5, 62) && p.area == RectF(5, 0, 35, 30) && outside.area.isEmpty() ? 0 : 1;
}
