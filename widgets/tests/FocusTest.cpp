#include <qotik/core/Application.h>
#include <qotik/widgets/WidgetWindow.h>

using namespace qotik;

struct Host : WidgetWindow
{
    using WidgetWindow::focusEvent;
    using WidgetWindow::mousePressEvent;
};

struct Probe : Widget
{
    using Widget::Widget;
    int  count = 0;
    void focusInEvent() override
    {
        ++count;
    }

    void focusOutEvent() override
    {
        --count;
    }
};

int main()
{
    Application app;
    Host        host;
    Widget      group(&host.root());
    group.resize({200, 100});
    Probe a(&group), b(&group);
    a.setFocus();
    if (host.focusWidget())
    {
        return 1;
    }

    a.setFocusable(true);
    b.setFocusable(true);
    b.setGeometry({50, 0, 50, 50});
    a.setFocus();
    a.setFocus();
    host.mousePressEvent({
        {60, 10},
        MouseButton::Left,
        0
    });

    if (a.count || !b.hasFocus() || host.focusWidget() != &b)
    {
        return 2;
    }

    group.setEnabled(false);
    if (host.focusWidget() || b.count || host.mouseGrabber())
    {
        return 3;
    }

    group.setEnabled(true);
    a.setFocus();
    host.focusEvent({false});
    if (a.count || host.focusWidget())
    {
        return 4;
    }

    b.setFocus();
    b.setParent(nullptr);
    return b.hasFocus() || host.focusWidget() ? 5 : 0;
}
