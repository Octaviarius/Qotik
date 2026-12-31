#include <qotik/core/Application.h>
#include <qotik/widgets/ScrollArea.h>
#include <qotik/widgets/WidgetWindow.h>

using namespace qotik;
struct Host : WidgetWindow
{
    using WidgetWindow::mouseMoveEvent;
    using WidgetWindow::mousePressEvent;
    using WidgetWindow::mouseReleaseEvent;
    using WidgetWindow::wheelEvent;
};

int main()
{
    Application app;
    Host        w;
    ScrollArea  area(&w.root());
    area.resize({120, 120});
    area.setContentSize({110, 400});
    Widget child(&area.content());
    child.resize({110, 400});
    if (area.horizontalBar().maximum() != 10 || area.verticalBar().maximum() != 300
        || area.verticalBar().handleRect() != Rect(0, 20, 20, 20))
    {
        return 1;
    }

    w.wheelEvent({
        {10, 10},
        MouseButton::None,
        -120
    });

    if (area.content().geometry().y() != -20 || w.widgetAt({110, 10}).widget == &child)
    {
        return 2;
    }

    const auto step = [&](Point position) {
        w.mousePressEvent({position, MouseButton::Left, 0});
        w.mouseMoveEvent({
            {50, 50},
            MouseButton::None,
            0
        });

        w.mouseReleaseEvent({
            {50, 50},
            MouseButton::Left,
            0
        });
    };

    step({110, 90});
    step({90, 110});
    if (area.verticalBar().value() != 21 || area.horizontalBar().value() != 1)
    {
        return 4;
    }

    step({110, 10});
    step({10, 110});
    step({10, 110});
    if (area.verticalBar().value() != 20 || area.horizontalBar().value() != 0)
    {
        return 5;
    }

    const auto start = area.horizontalBar().mapToWindow(area.horizontalBar().handleRect().center());
    w.mousePressEvent({start, MouseButton::Left, 0});
    w.mouseMoveEvent({
        {start.x() + 5, start.y()},
        MouseButton::None,
        0
    });

    w.mouseReleaseEvent({
        {start.x() + 5, start.y()},
        MouseButton::Left,
        0
    });

    if (area.horizontalBar().value() != 10 || area.horizontalBar().handleRect().right() != 80)
    {
        return 6;
    }

    area.resize({500, 500});
    return !area.verticalBar().isVisible() && !area.horizontalBar().isVisible()
                && area.content().geometry().topLeft() == Point() ?
               0 :
               3;
}
