#include <qotik/core/Application.h>
#include <qotik/widgets/Popup.h>
#include <qotik/widgets/WidgetWindow.h>

using namespace qotik;

struct Host : WidgetWindow
{
    using WidgetWindow::mouseCaptureLostEvent;
    using WidgetWindow::mouseMoveEvent;
    using WidgetWindow::mousePressEvent;
    using WidgetWindow::mouseReleaseEvent;
};

struct Probe : Widget
{
    using Widget::Widget;
    WidgetMouseEvent last      = {};
    bool             released  = false;
    int              cancelled = 0;
    void             mouseMoveEvent(const WidgetMouseEvent& e) override
    {
        last = e;
    }

    void mouseReleaseEvent(const WidgetMouseEvent& e) override
    {
        last     = e;
        released = true;
    }

    void mouseCancelEvent() override
    {
        ++cancelled;
    }
};

struct Overlay : Popup
{
    using Popup::Popup;
    WidgetMouseEvent last {};

    void mouseMoveEvent(const WidgetMouseEvent& event) override
    {
        last = event;
    }
};

bool checkNestedCapture(Host& host)
{
    Widget outer(&host.root()), inner(&outer);
    Probe  child(&inner);
    outer.setGeometry({30, 20, 90, 70});
    inner.setGeometry({-10, 8, 80, 100});
    child.setGeometry({5, -12, 90, 100});
    host.mousePressEvent({
        {35, 35},
        MouseButton::Left,
        0
    });

    if (host.mouseGrabber() != &child)
    {
        return false;
    }

    // Window-space origin (25,16). The outer viewport clips the left
    // and bottom, while the inner one clips the top and right.
    for (const auto point :
         {Point(29, 35), Point(30, 27), Point(30, 28), Point(99, 89), Point(100, 35), Point(35, 90), Point(10, 8)})
    {
        host.mouseMoveEvent({point, MouseButton::None, 0});
        const bool inside = Rect(30, 28, 70, 62).contains(point);
        if (child.last.position != point - Point(25, 16) || child.last.part != (inside ? Widget::Body : Widget::None)
            || child.isHovered() != inside || host.mouseGrabber() != &child)
        {
            return false;
        }
    }

    // A scroll can move an ancestor without releasing capture.
    inner.move({-15, 12});
    host.mouseMoveEvent({
        {35, 35},
        MouseButton::None,
        0
    });

    if (child.last.position != Point(15, 15) || child.last.part != Widget::Body)
    {
        return false;
    }

    host.mouseReleaseEvent({
        {29, 35},
        MouseButton::Left,
        0
    });

    if (!child.released || child.last.position != Point(9, 15) || child.last.part || host.mouseGrabber())
    {
        return false;
    }

    Overlay popup(&inner);
    if (!popup.open({125, 40, 20, 16}, {64, 40}))
    {
        return false;
    }

    const auto start = popup.popupRect().topLeft();
    host.mousePressEvent({start + Point(1, 1), MouseButton::Left, 0});
    host.mouseMoveEvent({start + Point(30, 20), MouseButton::None, 0});
    if (host.mouseGrabber() != &popup || popup.last.position != Point(30, 20) || popup.last.part != Widget::Body)
    {
        return false;
    }

    host.mouseMoveEvent({start + Point(64, 20), MouseButton::None, 0});
    host.mouseReleaseEvent({start + Point(64, 20), MouseButton::Left, 0});
    return !host.mouseGrabber() && popup.last.position == Point(64, 20) && !popup.last.part;
}

int main()
{
    Application app;
    Host        host;
    host.resize(300, 200);
    if (!checkNestedCapture(host))
    {
        return 6;
    }

    Probe p(&host.root());
    p.setGeometry({20, 20, 50, 50});
    const MouseEvent press = {
        {26, 26},
        MouseButton::Left,
        0
    };

    host.mousePressEvent(press);
    if (host.mouseGrabber() != &p)
    {
        return 1;
    }

    host.mouseMoveEvent({
        {5, 5},
        MouseButton::None,
        0
    });

    if (p.last.position != Point(-15, -15) || p.last.part || p.isHovered())
    {
        return 2;
    }

    host.mouseReleaseEvent({
        {5, 5},
        MouseButton::Left,
        0
    });

    if (!p.released || host.mouseGrabber())
    {
        return 3;
    }

    host.mousePressEvent(press);
    p.setEnabled(false);
    if (host.mouseGrabber() || p.cancelled != 1)
    {
        return 4;
    }

    p.setEnabled(true);
    host.mousePressEvent(press);
    host.mouseCaptureLostEvent();
    return !host.mouseGrabber() && p.cancelled == 2 ? 0 : 5;
}
