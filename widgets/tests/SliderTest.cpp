#include <qotik/core/Application.h>
#include <qotik/widgets/Slider.h>
#include <qotik/widgets/WidgetWindow.h>

using namespace qotik;

struct Host : WidgetWindow
{
    using WidgetWindow::keyPressEvent;
    using WidgetWindow::mouseMoveEvent;
    using WidgetWindow::mousePressEvent;
    using WidgetWindow::mouseReleaseEvent;
};

int main()
{
    Application app;
    Host        w;
    Slider      s(&w.root());
    s.resize({120, 20});
    if (s.hitTest({10, 10}) != Slider::Handle || s.hitTest({60, 10}) != Slider::Track)
    {
        return 1;
    }

    w.mousePressEvent({
        {5, 10},
        MouseButton::Left,
        0
    });

    w.mouseMoveEvent({
        {55, 10},
        MouseButton::None,
        0
    });

    if (s.value() != 50)
    {
        return 2;
    }

    w.mouseMoveEvent({
        {300, 10},
        MouseButton::None,
        0
    });

    w.mouseReleaseEvent({
        {300, 10},
        MouseButton::Left,
        0
    });

    if (s.value() != 100 || s.states().testFlag(State::Pressed))
    {
        return 3;
    }

    w.keyPressEvent({KeyEvent::Left, false, false, false, false});
    return s.value() == 99 ? 0 : 4;
}
