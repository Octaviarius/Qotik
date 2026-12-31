#include <qotik/core/Application.h>
#include <qotik/widgets/Button.h>
#include <qotik/widgets/WidgetWindow.h>

using namespace qotik;
#include <qotik/core/Timer.h>
struct Host : WidgetWindow
{
    using WidgetWindow::mouseLeaveEvent;
    using WidgetWindow::mouseMoveEvent;
};

int main()
{
    Application app;
    Host        host;
    host.resize(300, 200);
    Button button(&host.root());
    button.setGeometry({10, 10, 110, 40});
    button.setToolTip("Test");
    host.mouseMoveEvent({
        {15, 15},
        MouseButton::None,
        0
    });

    if (host.isToolTipVisible())
    {
        return 1;
    }

    Timer::singleShot(600, app.eventLoop(), [&] {
        bool shown = host.isToolTipVisible() && !host.focusWidget();
        host.mouseLeaveEvent();
        app.quit(shown && !host.isToolTipVisible() ? 0 : 2);
    });

    return app.exec();
}
