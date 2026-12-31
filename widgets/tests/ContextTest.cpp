#include <qotik/core/Application.h>
#include <qotik/widgets/Button.h>
#include <qotik/widgets/WidgetWindow.h>

using namespace qotik;
struct Host : WidgetWindow
{
    using WidgetWindow::keyPressEvent;
    using WidgetWindow::mousePressEvent;
    using WidgetWindow::mouseReleaseEvent;
};

int main()
{
    Application app;
    Host        host;
    host.resize(300, 200);
    Button button(&host.root());
    button.setGeometry({10, 20, 90, 30});
    Point point;
    int   count = 0;
    host.contextMenuRequested.connect([&](Widget* target, Point where) {
        if (target == &button)
        {
            point = where;
            ++count;
        }
    });

    MouseEvent e = {
        {24, 32},
        MouseButton::Right,
        0
    };

    host.mousePressEvent(e);
    host.mouseReleaseEvent(e);
    if (count != 1 || point != e.position)
    {
        return 1;
    }

    button.setFocus();
    host.keyPressEvent({KeyEvent::F10, false, true, false, false});
    return count == 2 && point == button.geometry().center() ? 0 : 2;
}
