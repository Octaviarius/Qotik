#include <qotik/core/Application.h>
#include <qotik/widgets/Popup.h>

using namespace qotik;
struct Host : WidgetWindow
{
    using WidgetWindow::keyPressEvent;
    using WidgetWindow::mousePressEvent;
};

int main()
{
    Application app;
    Host        host;
    host.resize(300, 200);
    Widget anchor(&host.root());
    anchor.setGeometry({225, 160, 50, 20});
    Popup popup(&anchor);
    if (!popup.open({225, 160, 50, 20}, {100, 60}) || popup.popupRect() != Rect(200, 100, 100, 60))
    {
        return 1;
    }

    if (host.widgetAt({201, 103}).widget != &popup)
    {
        return 2;
    }

    host.keyPressEvent({KeyEvent::Escape, false, false, false, false});
    if (popup.isOpen() || popup.isVisible())
    {
        return 3;
    }

    popup.open(anchor.geometry(), {80, 80});
    host.mousePressEvent({
        {5, 5},
        MouseButton::Left,
        0
    });

    return popup.isOpen() ? 4 : 0;
}
