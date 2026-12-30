#include <qotik/core/Application.h>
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

    void mouseReleaseEvent(const WidgetMouseEvent&) override
    {
        released = true;
    }

    void mouseCancelEvent() override
    {
        ++cancelled;
    }
};

int main()
{
    Application app;
    Host        host;
    Probe       p(&host.root());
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
