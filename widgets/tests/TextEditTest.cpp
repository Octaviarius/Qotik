#include <cmath>
#include <qotik/core/Application.h>
#include <qotik/core/SignalBlocker.h>
#include <qotik/gui/Image.h>
#include <qotik/gui/Painter.h>
#include <qotik/widgets/CommonStyle.h>
#include <qotik/widgets/TextEdit.h>
#include <qotik/widgets/WidgetWindow.h>

using namespace qotik;
struct Editor : TextEdit
{
    using TextEdit::inputMethodRect;
    using TextEdit::keyPressEvent;
    using TextEdit::paintEvent;
    using TextEdit::positionAt;
    using TextEdit::styleOption;
    using TextEdit::TextEdit;
    using TextEdit::textInputEvent;
};

// Compare the visible document to one unsplit native layout. Include the
// newline at a block boundary and the empty line after the last break.
bool matchesNative(Editor& e, std::size_t at)
{
    e.setSelection(at - 1, at);
    if (!e.hasFocus() || !e.verticalBar().isVisible() || e.selectedText() != "\n")
    {
        return false;
    }

    const auto       area  = e.verticalBar().geometry();
    const auto       field = e.style().partRect(Control::LineEdit, StylePart::Contents, e.styleOption());
    const Rect       view(field.x(), area.y(), area.x() - field.x(), area.height());
    const TextLayout reference(e.text(), e.style().font, static_cast<float>(view.width()));
    if (e.verticalBar().maximum() != int(std::ceil(reference.size().height())) - view.height())
    {
        return false;
    }

    const auto caret  = reference.caret(at);
    const int  offset = e.verticalBar().value();
    const Rect expected(view.x(), view.y() + int(std::floor(caret.y())) - offset, 1, int(std::ceil(caret.height())));
    if (expected.intersected(view) != e.inputMethodRect())
    {
        return false;
    }

    for (int y = 0; y < view.height(); ++y)
    {
        for (int x : {0, view.width() / 2, view.width() - 1})
        {
            if (e.positionAt({view.x() + x, view.y() + y}) != reference.hitTest({float(x), float(y + offset)}))
            {
                return false;
            }
        }
    }

    Image actual(e.size()), baseline(e.size());
    {
        Painter p(actual);
        e.paintEvent(p);
    }

    {
        Painter p(baseline);
        e.style().drawPrimitive(p, Primitive::Field, e.styleOption());
        p.intersectClipRect(view);
        const PointF origin(float(view.x()), float(view.y() - offset));
        for (const auto& r : reference.selection(at - 1, at))
        {
            p.fillRect({origin + r.topLeft(), r.size()}, e.palette().textSelection);
        }

        p.setPen(e.palette().text);
        p.drawTextLayout(origin, reference);
        p.fillRect(expected.intersected(view), e.palette().caret);
    }

    for (int y = view.top(); y < view.bottom(); ++y)
    {
        for (int x = view.left(); x < view.right(); ++x)
        {
            if (baseline.pixel({x, y}) != actual.pixel({x, y}))
            {
                return false;
            }
        }
    }

    return true;
}

bool checkBlocks()
{
    CommonStyle theme;
    theme.font = Font("Segoe UI", 13.5f);
    WidgetWindow window;
    Editor       document(&window.root());
    document.setStyle(&theme);
    document.resize({175, 98});
    document.setFocus();

    std::string text;
    std::size_t boundary = 0;
    for (int i = 0; i < 64; ++i)
    {
        text += i < 32 ? "repeating line\n" : "longer wrapping text for line " + std::to_string(i) + "\n";
        if (i == 15)
        {
            boundary = text.size();
        }
    }

    document.setText(text);
    if (!matchesNative(document, boundary) || !matchesNative(document, text.size()))
    {
        return false;
    }

    document.setSelection(0, 0);
    document.textInputEvent("extra line\n");
    if (!matchesNative(document, document.text().size()) || !document.model()->undo()
        || !matchesNative(document, boundary))
    {
        return false;
    }

    document.resize({213, 128});
    if (!matchesNative(document, text.size()))
    {
        return false;
    }

    document.setText(u8"\u05d0\u05d1\r\n" + text);
    return matchesNative(document, document.text().size());
}

int main()
{
    Application app;
    if (!checkBlocks())
    {
        return 20;
    }

    Editor blocked;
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
