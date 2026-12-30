#include <qotik/core/Application.h>
#include <qotik/widgets/ComboBox.h>
#include <qotik/widgets/WidgetWindow.h>

using namespace qotik;
struct Host : WidgetWindow
{
    using WidgetWindow::keyPressEvent;
    using WidgetWindow::mousePressEvent;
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
    return box.currentIndex() == 2 ? 0 : 4;
}
