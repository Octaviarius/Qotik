#include <qotik/core/Application.h>
#include <qotik/widgets/ComboBox.h>
#include <qotik/widgets/WidgetWindow.h>

using namespace qotik;
struct Host : WidgetWindow
{
    using WidgetWindow::keyPressEvent;
    using WidgetWindow::mouseCaptureLostEvent;
    using WidgetWindow::mouseMoveEvent;
    using WidgetWindow::mousePressEvent;
    using WidgetWindow::mouseReleaseEvent;
    using WidgetWindow::wheelEvent;
};

int main()
{
    Application app;
    Host        w;
    ComboBox    box(&w.root());
    box.resize({150, 36});
    box.setItems({"A", "B", "C"});
    w.show();
    box.setFocus();
    const auto key = [&](unsigned k) { w.keyPressEvent({k, false, false, false, false}); };
    key(KeyEvent::Space);
    key(KeyEvent::Down);
    key(KeyEvent::Escape);
    if (box.isOpen() || box.currentIndex() != 0)
    {
        return 1;
    }

    key(KeyEvent::Enter);
    app.eventLoop().processEvents();
    if (w.widgetAt({10, 80}).widget != &box)
    {
        return 2;
    }

    w.mousePressEvent({
        {10, 80},
        MouseButton::Left,
        0
    });

    if (box.isOpen() || box.currentText() != "B")
    {
        return 3;
    }

    key(KeyEvent::Space);
    key(KeyEvent::Down);
    key(KeyEvent::Enter);

    if (box.currentIndex() != 2)
    {
        return 4;
    }

    w.mouseReleaseEvent({
        {10, 80},
        MouseButton::Left,
        0
    });

    w.resize(300, 144);
    box.setItems({"A", "B", "C", "D", "E", "F", "G", "H", "I", "J"});
    key(KeyEvent::Space);
    w.mousePressEvent({
        {140, 66},
        MouseButton::Left,
        0
    });

    w.mouseMoveEvent({
        {170, 156},
        MouseButton::None,
        0
    });

    w.mouseReleaseEvent({
        {170, 156},
        MouseButton::Left,
        0
    });

    if (!box.isOpen() || box.currentIndex() != 0)
    {
        return 6;
    }

    w.mousePressEvent({
        {10, 120},
        MouseButton::Left,
        0
    });

    w.mouseReleaseEvent({
        {10, 120},
        MouseButton::Left,
        0
    });

    if (box.isOpen() || box.currentText() != "J")
    {
        return 7;
    }

    key(KeyEvent::Space);
    w.mousePressEvent({
        {140, 59},
        MouseButton::Left,
        0
    });

    w.mouseCaptureLostEvent();
    w.mouseMoveEvent({
        {140, 136},
        MouseButton::None,
        0
    });

    w.mousePressEvent({
        {10, 48},
        MouseButton::Left,
        0
    });

    w.mouseReleaseEvent({
        {10, 48},
        MouseButton::Left,
        0
    });

    if (box.isOpen() || box.currentText() != "A")
    {
        return 8;
    }

    key(KeyEvent::Space);
    const auto click = [&](Point point) {
        w.mousePressEvent({point, MouseButton::Left, 0});
        w.mouseReleaseEvent({point, MouseButton::Left, 0});
    };

    click({140, 136});
    click({140, 136});
    click({140, 46});
    if (!box.isOpen() || box.currentIndex() != 0)
    {
        return 9;
    }

    click({10, 48});
    if (box.currentText() != "B")
    {
        return 10;
    }

    key(KeyEvent::Space);
    for (int i = 0; i < 12; ++i)
    {
        w.wheelEvent({
            {10, 60},
            MouseButton::None,
            -120
        });
    }

    w.mousePressEvent({
        {10, 120},
        MouseButton::Left,
        0
    });

    return box.currentText() == "J" ? 0 : 5;
}
