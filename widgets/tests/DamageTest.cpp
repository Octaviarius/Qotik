#include <qotik/core/Application.h>
#include <qotik/widgets/WidgetWindow.h>

using namespace qotik;

#include <qotik/gui/Painter.h>

struct Probe : Widget
{
    using Widget::Widget;
    int   count = 0;
    RectF area;

    void paintEvent(Painter& painter) override
    {
        ++count;
        area = painter.clipRect();
    }
};

int main()
{
    Application  app;
    WidgetWindow w;
    Widget       container(&w.root());
    container.setGeometry({10, 10, 100, 100});
    Probe p(&container), other(&w.root());
    p.setGeometry({20, 20, 100, 100});
    other.setGeometry({170, 100, 50, 50});
    auto pump = [&] { app.eventLoop().processEvents(); };
    w.show();
    pump();
    pump();
    p.count = other.count = 0;
    p.update({10, 10, 40, 40});
    p.update({30, 35, 100, 100});
    if (p.count)
    {
        return 1;
    }

    pump();
    if (p.count != 1 || p.area != RectF(10, 10, 70, 70) || other.count)
    {
        return 2;
    }

    container.setVisible(false);
    pump();
    p.update();
    pump();
    return p.count == 1 ? 0 : 3;
}
