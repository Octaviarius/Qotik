#include <qotik/core/Application.h>
#include <qotik/widgets/Splitter.h>
#include <qotik/widgets/WidgetWindow.h>

using namespace qotik;
struct Host : WidgetWindow
{
    using WidgetWindow::mouseMoveEvent;
    using WidgetWindow::mousePressEvent;
    using WidgetWindow::mouseReleaseEvent;
};

int main()
{
    Application app;
    Host        host;
    host.resize(450, 200);
    Splitter s(&host.root());
    s.resize({408, 140});
    host.mousePressEvent({
        {202, 30},
        MouseButton::Left,
        0
    });

    host.mouseMoveEvent({
        {102, 30},
        MouseButton::None,
        0
    });

    host.mouseReleaseEvent({
        {102, 30},
        MouseButton::Left,
        0
    });

    if (s.first().size().width() != 100 || s.second().size().width() != 300)
    {
        return 1;
    }

    s.resize({208, 100});
    if (s.first().size().width() != 50)
    {
        return 2;
    }

    Splitter other(nullptr, Orientation::Vertical);
    other.resize({120, 150});
    other.setPosition(1000);
    return other.second().size().height() == 0 && other.first().size().height() == 142 ? 0 : 3;
}
