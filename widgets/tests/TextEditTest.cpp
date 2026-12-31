#include <algorithm>
#include <cmath>
#include <qotik/core/Application.h>
#include <qotik/core/SignalBlocker.h>
#include <qotik/gui/Image.h>
#include <qotik/gui/Painter.h>
#include <qotik/widgets/CommonStyle.h>
#include <qotik/widgets/TextEdit.h>
#include <qotik/widgets/WidgetWindow.h>
#include <stdexcept>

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

// Compare the entire visible region, selection and IME caret with one native layout.
bool matchesNative(Editor& e, std::size_t at, const std::string& selected = "\n", bool scrolling = true)
{
    if (at < selected.size() || at > e.text().size())
    {
        return false;
    }

    const auto anchor = at - selected.size();
    e.setSelection(anchor, at);
    if (!e.hasFocus() || e.verticalBar().isVisible() != scrolling || e.selectedText() != selected)
    {
        return false;
    }

    const auto       area  = e.verticalBar().geometry();
    const auto       field = e.style().partRect(Control::LineEdit, StylePart::Contents, e.styleOption());
    const int        pad   = (std::max)(0, field.x() - field.y());
    const Rect       view  = scrolling ? Rect(field.x(), area.y(), area.x() - field.x(), area.height()) :
                                         field.adjusted(0, pad, 0, -pad);
    const TextLayout reference(e.text(), e.style().font, static_cast<float>(view.width()));
    if (e.verticalBar().maximum() != (std::max)(0, int(std::ceil(reference.size().height())) - view.height()))
    {
        return false;
    }

    const auto caret  = reference.caret(at);
    const int  offset = e.verticalBar().value();
    const int  left   = (std::min)(view.width() - 1, int(std::round(caret.x())));
    const Rect expected(view.x() + left,
                        view.y() + int(std::floor(caret.y())) - offset,
                        1,
                        int(std::ceil(caret.height())));
    if (expected.intersected(view) != e.inputMethodRect())
    {
        return false;
    }

    // Check both sides of every glyph on the caret line, including trailing
    // hit positions of multibyte characters and supplementary code points.
    const int row = int(std::floor(caret.center().y())) - offset;
    for (int x = 0; x < view.width(); ++x)
    {
        const auto pos = e.positionAt({view.x() + x, view.y() + row});
        if (pos != reference.hitTest({float(x), float(row + offset)}) || pos > e.text().size()
            || (pos < e.text().size() && (e.text()[pos] & 0xc0) == 0x80))
        {
            return false;
        }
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
        for (const auto& r : reference.selection(anchor, at))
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

bool checkShortDocuments()
{
    CommonStyle theme;
    theme.font = Font("Segoe UI", 13.5f);
    WidgetWindow window;
    Editor       document(&window.root());
    document.setStyle(&theme);
    document.resize({215, 100});
    document.setFocus();

    // An edit can introduce or remove wrapping even with the same number
    // of hard lines. Switching back must restore both layout and viewport.
    const std::string small = "short\n";
    std::string       wide;
    for (int i = 0; i < 30; ++i)
    {
        wide += "wrapped ";
    }

    wide += "\n";
    for (int i = 0; i < 2; ++i)
    {
        document.setText(small);
        if (document.verticalBar().isVisible() || document.verticalBar().maximum() != 0
            || document.inputMethodRect().isEmpty())
        {
            return false;
        }

        document.setText(wide);
        if (!matchesNative(document, wide.size()))
        {
            return false;
        }
    }

    // Vary the leading paragraph without repeating a revision, then edit
    // below the measured region and exercise both directions of history.
    std::string lines;
    for (int i = 1; i < 32; ++i)
    {
        lines += "row " + std::to_string(i) + "\n";
    }

    for (int i = 1; i <= 4; ++i)
    {
        const std::string first = wide.substr(0, i * 17) + "\n";
        document.setText(first + lines);
        if (!matchesNative(document, first.size()) || !matchesNative(document, document.text().size()))
        {
            return false;
        }
    }

    document.setSelection(document.text().size() - 1, document.text().size() - 1);
    document.textInputEvent("last paragraph wraps after this insertion");
    if (!matchesNative(document, document.text().size()) || !document.model()->undo()
        || !matchesNative(document, document.text().size()) || !document.model()->redo()
        || !matchesNative(document, document.text().size()))
    {
        return false;
    }

    // At exactly the measured height the full-width document fits. Losing
    // one pixel or adding a terminal LF must invalidate a prior decision.
    const std::string exact = "one\ntwo\nthree\n";
    document.setText(exact);
    const auto       field = theme.partRect(Control::LineEdit, StylePart::Contents, document.styleOption());
    const int        pad   = (std::max)(0, field.x() - field.y());
    const TextLayout layout(exact, theme.font, float(field.width()));
    const int        fit = document.size().height() - field.height() + 2 * pad + int(std::ceil(layout.size().height()));
    document.resize({215, fit});
    if (document.verticalBar().isVisible() || document.verticalBar().maximum() != 0)
    {
        return false;
    }

    document.setText(wide + "two\nthree\n");
    if (!matchesNative(document, document.text().size()))
    {
        return false;
    }

    document.setText("one\ntwo\nthree");
    if (document.verticalBar().isVisible())
    {
        return false;
    }

    document.setText(exact);
    document.resize({215, fit - 1});
    if (document.verticalBar().maximum() != 1 || !matchesNative(document, exact.size()))
    {
        return false;
    }

    document.setText(exact.substr(0, exact.size() - 1));
    if (document.verticalBar().isVisible())
    {
        return false;
    }

    document.setText(exact);
    if (!matchesNative(document, exact.size()))
    {
        return false;
    }

    document.resize({215, fit});
    document.setText(exact.substr(0, exact.size() - 1));
    document.setText(exact);
    return !document.verticalBar().isVisible() && document.verticalBar().maximum() == 0;
}

bool rejectsInteriorByte(Editor& document, std::size_t at)
{
    try
    {
        document.setSelection(at, at);
    }
    catch (const std::out_of_range&)
    {
        return true;
    }

    return false;
}

bool checkCyrillic()
{
    CommonStyle theme;
    theme.font = Font("Segoe UI", 13.5f);
    WidgetWindow window;
    Editor       document(&window.root());
    document.setStyle(&theme);
    document.resize({195, 99});
    document.setFocus();

    const std::string first     = u8"\u0401";
    const std::string last      = u8"\u0436";
    const std::string word      = first + last;
    const std::string shortText = "A" + word + "!";
    document.setText(shortText);
    if (!matchesNative(document, 1 + first.size(), first, false) || !rejectsInteriorByte(document, 2))
    {
        return false;
    }

    document.setText("B" + word);
    document.setText(shortText);
    if (!matchesNative(document, 1 + word.size(), last, false))
    {
        return false;
    }

    std::string text;
    std::size_t start = 0;
    for (int i = 0; i < 32; ++i)
    {
        if (i == 16)
        {
            start = text.size();
        }

        text += word + u8" row \u041a\u0438\u0457\u0432 " + std::to_string(i) + "\n";
    }

    document.setText(text);
    if (!matchesNative(document, start + first.size(), first)
        || !matchesNative(document, start + word.size(), "\n" + word))
    {
        return false;
    }

    // Change the byte length before an unchanged suffix, then revisit the
    // prior revision. Both the caret and retained block starts must move.
    document.setSelection(0, first.size());
    document.textInputEvent("ASCII");
    const auto shifted = start + 5 - first.size();
    if (!matchesNative(document, shifted + word.size(), last) || !document.model()->undo()
        || !matchesNative(document, start + word.size(), last))
    {
        return false;
    }

    std::string large;
    for (int i = 0; i < 10; ++i)
    {
        large += text;
    }

    document.setText(large);
    const auto middle = 5 * text.size() + start;
    if (!matchesNative(document, middle + first.size(), first) || !matchesNative(document, large.size()))
    {
        return false;
    }

    // A directional run, a control or a combining sequence anywhere in
    // the document must retain native shaping and native hit testing.
    for (const auto* context : {u8"\u05d0\u05d1", "\t", "\r\n", u8"\u0301", u8"\u0483", u8"\u2067x\u2069"})
    {
        const auto prefix = word + context + " ";
        document.setText(prefix + text);
        if (!matchesNative(document, prefix.size() + first.size(), first))
        {
            return false;
        }
    }

    const std::string supplementary = u8"\U0001f642";
    document.setText(word + supplementary + text);
    const auto after = word.size() + supplementary.size();
    return matchesNative(document, after, supplementary) && rejectsInteriorByte(document, after - 1)
        && matchesNative(document, after + first.size(), first);
}

int main()
{
    Application app;
    if (!checkBlocks())
    {
        return 20;
    }

    if (!checkShortDocuments())
    {
        return 21;
    }

    if (!checkCyrillic())
    {
        return 22;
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
