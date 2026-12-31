#include <qotik/core/Application.h>
#include <qotik/widgets/LineEdit.h>

using namespace qotik;

struct Editor : LineEdit
{
    using LineEdit::keyPressEvent;
    using LineEdit::mouseCancelEvent;
    using LineEdit::mouseMoveEvent;
    using LineEdit::mousePressEvent;
    using LineEdit::textInputEvent;
};

int main()
{
    Application app;
    Editor      a, b;
    a.resize({220, 40});
    a.setText(u8"A\u044fB");
    b.setModel(a.model());
    b.setSelection(4, 3);
    a.setSelection(1, 3);
    a.textInputEvent("abc");
    if (b.selectedText() != "B" || a.cursorPosition() != 4 || !a.selectedText().empty())
    {
        return 1;
    }

    a.keyPressEvent({'Z', false, false, true, false});
    if (b.text() != u8"A\u044fB" || b.selectedText() != "B")
    {
        return 2;
    }

    a.mousePressEvent({
        {205, 15},
        MouseButton::Left,
        0,
        1
    });

    a.mouseMoveEvent({
        {-1, 15},
        MouseButton::None,
        0,
        0
    });

    if (a.selectedText() != a.text() || a.cursorPosition() != 0)
    {
        return 3;
    }

    a.mouseCancelEvent();
    a.mouseMoveEvent({
        {210, 15},
        MouseButton::None,
        0,
        1
    });

    if (a.cursorPosition() != 0)
    {
        return 4;
    }

    b.setModel(nullptr);
    a.setText("ok");
    return !b.text().empty();
}
