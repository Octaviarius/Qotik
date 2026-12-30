#include <qotik/core/Application.h>
#include <qotik/widgets/WidgetWindow.h>

using namespace qotik;

struct Host : WidgetWindow
{
    using WidgetWindow::keyPressEvent;
    using WidgetWindow::keyReleaseEvent;
};

struct Probe : Widget
{
    explicit Probe(Widget* parent)
        : Widget(parent)
    {
        setFocusable(true);
    }

    unsigned press = 0, release = 0;
    void     keyPressEvent(const KeyEvent& e) override
    {
        press = e.key;
    }

    void keyReleaseEvent(const KeyEvent& e) override
    {
        release = e.key;
    }
};

int main()
{
    Application app;
    Host        w;
    Probe       a(&w.root()), hidden(&w.root()), b(&w.root());
    hidden.setVisible(false);
    KeyEvent tab = {KeyEvent::Tab, false, false, false, false};
    w.keyPressEvent(tab);
    if (!a.hasFocus())
    {
        return 1;
    }

    w.keyPressEvent(tab);
    if (!b.hasFocus())
    {
        return 2;
    }

    w.keyPressEvent(tab);
    if (!a.hasFocus())
    {
        return 3;
    }

    tab.shift = true;
    w.keyPressEvent(tab);
    if (!b.hasFocus())
    {
        return 4;
    }

    KeyEvent key = {'A', false, false, false, false};
    w.keyPressEvent(key);
    w.keyReleaseEvent(key);
    if (b.press != 'A' || b.release != 'A' || a.press)
    {
        return 5;
    }

    b.setEnabled(false);
    w.keyPressEvent(tab);
    return a.hasFocus() ? 0 : 6;
}
