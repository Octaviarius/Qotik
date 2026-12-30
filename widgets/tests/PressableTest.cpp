#include <qotik/core/Application.h>
#include <qotik/widgets/Pressable.h>
#include <qotik/widgets/WidgetWindow.h>

using namespace qotik;

struct Host : WidgetWindow
{
    using WidgetWindow::keyPressEvent;
    using WidgetWindow::keyReleaseEvent;
    using WidgetWindow::mouseMoveEvent;
    using WidgetWindow::mousePressEvent;
    using WidgetWindow::mouseReleaseEvent;
};

struct Probe : Pressable
{
    using Pressable::Pressable;
    std::string log;
    void        activate() override
    {
        log += "A";
    }
};

int main()
{
    Application app;
    Host        w;
    Probe       p(&w.root());
    p.resize({100, 40});
    p.pressed.connect([&] { p.log += "P"; });
    p.released.connect([&] { p.log += "R"; });
    p.clicked.connect([&] { p.log += "C"; });
    const MouseEvent in = {
        {10, 10},
        MouseButton::Left,
        0
    };

    const MouseEvent out = {
        {110, 10},
        MouseButton::Left,
        0
    };

    w.mousePressEvent(in);
    if (!p.isPressed())
    {
        return 1;
    }

    w.mouseMoveEvent(out);
    if (p.isPressed())
    {
        return 2;
    }

    w.mouseMoveEvent(in);
    if (!p.isPressed())
    {
        return 3;
    }

    w.mouseReleaseEvent(in);
    if (p.log != "PRAC")
    {
        return 4;
    }

    p.log.clear();
    w.mousePressEvent(in);
    w.mouseReleaseEvent(out);
    if (p.log != "PR" || p.isPressed())
    {
        return 5;
    }

    p.log.clear();
    const KeyEvent space = {KeyEvent::Space, false, false, false, false};
    w.keyPressEvent(space);
    w.keyPressEvent({KeyEvent::Space, true, false, false, false});
    w.keyReleaseEvent(space);
    if (p.log != "PRAC")
    {
        return 6;
    }

    p.log.clear();
    w.keyPressEvent(space);
    p.setEnabled(false);
    w.keyReleaseEvent(space);
    p.click();
    if (p.isPressed() || p.log != "PR")
    {
        return 7;
    }

    p.setEnabled(true);
    p.click();
    return p.log == "PRAC" ? 0 : 8;
}
