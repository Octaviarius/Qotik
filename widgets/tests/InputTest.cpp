#include <qotik/core/Application.h>
#include <qotik/widgets/WidgetWindow.h>

using namespace qotik;

struct Host : WidgetWindow
{
    using WidgetWindow::mouseLeaveEvent;
    using WidgetWindow::mouseMoveEvent;
    using WidgetWindow::mousePressEvent;
    using WidgetWindow::wheelEvent;
};

struct Probe : Widget
{
    using Widget::Widget;
    int              enters = 0, leaves = 0;
    mutable int      calls = 0;
    WidgetMouseEvent last  = {};
    PartId           hitTest(Point p) const override
    {
        ++calls;
        return rect().contains(p) ? 7 : 0;
    }

    void enterEvent() override
    {
        ++enters;
    }

    void leaveEvent() override
    {
        ++leaves;
    }

    void mousePressEvent(const WidgetMouseEvent& e) override
    {
        last = e;
    }

    void wheelEvent(const WidgetMouseEvent& e) override
    {
        last = e;
    }
};

int main()
{
    Application app;
    Host        w;
    Probe       p(&w.root());
    p.setGeometry({10, 20, 60, 30});
    w.mouseMoveEvent({
        {21, 22},
        MouseButton::None,
        0
    });

    if (!p.isHovered() || p.enters != 1 || p.calls != 1)
    {
        return 1;
    }

    w.mousePressEvent({
        {22, 23},
        MouseButton::Left,
        0
    });

    if (p.last.position != Point(12, 3) || p.last.part != 7 || p.calls != 2)
    {
        return 2;
    }

    w.wheelEvent({
        {20, 23},
        MouseButton::None,
        120
    });

    if (p.last.wheelDelta != 120 || p.calls != 3)
    {
        return 3;
    }

    w.mouseLeaveEvent();
    if (p.isHovered() || p.leaves != 1)
    {
        return 4;
    }

    w.mouseMoveEvent({
        {21, 22},
        MouseButton::None,
        0
    });

    p.setVisible(false);
    return !p.isHovered() && p.leaves == 2 ? 0 : 5;
}
