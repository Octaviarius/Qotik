#include <qotik/core/Application.h>
#include <qotik/widgets/ScrollArea.h>
#include <qotik/widgets/WidgetWindow.h>

using namespace qotik;
struct Host : WidgetWindow
{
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
        || area.verticalBar().handleRect().height() != 25)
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

    area.horizontalBar().setValue(10);
    area.resize({500, 500});
    return !area.verticalBar().isVisible() && !area.horizontalBar().isVisible()
                && area.content().geometry().topLeft() == Point() ?
               0 :
               3;
}
