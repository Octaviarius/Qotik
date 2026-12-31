#include <qotik/core/Application.h>
#include <qotik/core/SignalBlocker.h>
#include <qotik/widgets/TextEdit.h>

using namespace qotik;
struct Editor : TextEdit
{
    using TextEdit::inputMethodRect;
    using TextEdit::keyPressEvent;
    using TextEdit::textInputEvent;
};

int main()
{
    Application app;
    Editor      blocked;
    blocked.resize({220, 100});
    blocked.setText("x");
    {
        SignalBlocker guard(blocked.textChanged);
        blocked.setText("a\nb\nc\nd\ne\nf\ng\nh\ni\nj\nk\nl");
    }

    if (!blocked.verticalBar().isVisible() || blocked.inputMethodRect().isEmpty())
    {
        return 9;
    }

    Editor e;
    e.resize({220, 100});
    e.textInputEvent("abc");
    e.keyPressEvent({KeyEvent::Enter, false, false, false, false});
    e.textInputEvent(u8"\u042f");
    if (e.text() != u8"abc\n\u042f" || e.inputMethodRect().isEmpty())
    {
        return 1;
    }

    e.keyPressEvent({KeyEvent::Up, false, true, false, false});
    if (e.cursorPosition() > 3 || e.selectedText().empty())
    {
        return 2;
    }

    e.setText("a\nb\nc\nd\ne\nf\ng\nh\ni\nj\nk\nl");
    if (!e.verticalBar().isVisible() || e.verticalBar().value() == 0)
    {
        return 3;
    }

    e.setSelection(0, 0);
    if (e.verticalBar().value() != 0)
    {
        return 4;
    }

    e.setSelection(0, e.text().size());
    e.textInputEvent("abc");
    if (e.verticalBar().isVisible() || e.cursorPosition() != 3)
    {
        return 6;
    }

    e.model()->undo();
    if (!e.verticalBar().isVisible())
    {
        return 7;
    }

    e.resize({450, 600});
    if (e.verticalBar().isVisible())
    {
        return 5;
    }

    e.setReadOnly(true);
    e.keyPressEvent({KeyEvent::Enter, false, false, false, false});
    return e.text().front() != 'a' || !e.inputMethodRect().isEmpty();
}
