#include <qotik/core/Application.h>
#include <qotik/widgets/LineEdit.h>

using namespace qotik;
struct Editor : LineEdit
{
    using LineEdit::keyPressEvent;
    using LineEdit::textInputEvent;
};

int main()
{
    Application app;
    Editor      e;
    e.setPlaceholderText("Start typing");
    if (e.placeholderText().empty() || !e.text().empty())
    {
        return 1;
    }

    e.setMaxLength(3);
    e.setText(u8"A\U0001f600\u044fB");
    e.setPassword(true);
    if (e.displayText() != u8"\u2022\u2022\u2022" || e.cursorPosition() != 7)
    {
        return 2;
    }

    e.selectAll();
    e.setReadOnly(true);
    e.textInputEvent("bad");
    e.keyPressEvent({KeyEvent::Backspace, false, false, false, false});
    if (e.cut() || e.paste() || e.selectedText() != u8"A\U0001f600\u044f")
    {
        return 3;
    }

    e.setReadOnly(false);
    e.setSelection(1, 5);
    e.textInputEvent("xy");
    if (e.text() != u8"Ax\u044f" || e.cursorPosition() != 2)
    {
        return 4;
    }

    e.setMaxLength(0);
    return !e.text().empty() || e.model()->canUndo();
}
