#include <qotik/core/Application.h>
#include <qotik/widgets/LineEdit.h>
#include <qotik/widgets/WidgetWindow.h>

using namespace qotik;
#include <stdexcept>
struct Host : WidgetWindow
{
    using WidgetWindow::keyPressEvent;
    using WidgetWindow::textInputEvent;
};

int main()
{
    Application app;
    Host        w;
    LineEdit    field(&w.root());
    field.resize({90, 32});
    field.setFocus();
    int changes = 0;
    field.textChanged.connect([&](std::string) { ++changes; });
    w.textInputEvent(u8"A\u044F\U0001f600");
    w.keyPressEvent({KeyEvent::Left, false, false, false, false});
    if (field.cursorPosition() != 3)
    {
        return 1;
    }

    w.keyPressEvent({KeyEvent::Backspace, false, false, false, false});
    if (field.text() != u8"A\U0001f600")
    {
        return 2;
    }

    field.selectAll();
    w.textInputEvent("abc");
    w.keyPressEvent({KeyEvent::Left, false, true, false, false});
    w.keyPressEvent({KeyEvent::Delete, false, false, false, false});
    if (field.text() != "ab" || changes != 4)
    {
        return 3;
    }

    try
    {
        field.setText("a\nb");
        return 4;
    }
    catch (const std::invalid_argument&)
    {
    }

    w.show();
    app.eventLoop().processEvents();
    return 0;
}
