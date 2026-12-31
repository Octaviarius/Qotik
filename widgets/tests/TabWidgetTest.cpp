#include <qotik/core/Application.h>
#include <qotik/widgets/TabWidget.h>
#include <qotik/widgets/WidgetWindow.h>

using namespace qotik;
struct Host : WidgetWindow
{
    using WidgetWindow::mousePressEvent;
    using WidgetWindow::mouseReleaseEvent;
};

int main()
{
    Application app;
    Host        host;
    host.resize(360, 250);
    TabWidget tabs(&host.root());
    Widget    one, two;
    tabs.setGeometry(host.rect());
    tabs.addTab(one, "One");
    tabs.addTab(two, "Two");
    tabs.activateLayout();
    const auto p = tabs.tabBar().tabRect(1).center();
    host.mousePressEvent({p, MouseButton::Left, 0});
    host.mouseReleaseEvent({p, MouseButton::Left, 0});
    if (tabs.currentIndex() != 1 || one.isVisible() || !two.isVisible())
    {
        return 1;
    }

    if (tabs.takeTab(1) != &two || tabs.currentIndex() != 0 || !one.isVisible())
    {
        return 2;
    }

    return tabs.takeTab(0) == &one && tabs.currentIndex() == -1 ? 0 : 3;
}
