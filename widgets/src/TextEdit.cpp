#include <cmath>
#include <qotik/gui/Painter.h>
#include <qotik/widgets/TextEdit.h>
namespace qotik
{
TextEdit::TextEdit(Widget* parent)
    : LineEdit(parent, true)
{
    bar.setFocusable(false);
    bar.setVisible(false);
    bar.valueChanged.connect([this](int) { update(); });
    textChanged.connect([this](const std::string&) { reflow(); });
    reflow();
}

TextEdit::~TextEdit() = default;

Size TextEdit::sizeHint() const
{
    const auto field = LineEdit::sizeHint();
    return {field.width() * 2, field.height() + style().textSize("M").height() * 5};
}

void TextEdit::reflow()
{
    auto      area = style().partRect(Control::LineEdit, StylePart::Contents, styleOption());
    const int pad  = (std::max)(0, area.x() - area.y());
    viewport       = area.adjusted(0, pad, 0, -pad);
    if (viewport.isEmpty())
    {
        paragraph.reset();
        bar.setVisible(false);
        return;
    }

    auto shape = [this]() {
        paragraph.reset(new TextLayout(text(), style().font, static_cast<float>(viewport.width())));
    };

    shape();
    const int  width    = bar.sizeHint().width();
    const bool overflow = paragraph->size().height() > viewport.height() && width > 0 && width < viewport.width();
    if (overflow)
    {
        bar.setGeometry({viewport.right() - width, viewport.y(), width, viewport.height()});
        viewport = viewport.adjusted(0, 0, -width, 0);
        shape();
    }

    bar.setPageSize(viewport.height());
    bar.setRange(0, (std::max)(0, static_cast<int>(std::ceil(paragraph->size().height())) - viewport.height()));
    bar.setVisible(overflow);
    cursorChangeEvent();
    update();
}

void TextEdit::cursorChangeEvent()
{
    preferredX = -1;
    if (!paragraph)
    {
        return;
    }

    const auto caret = paragraph->caret(cursorPosition());
    const int  top = static_cast<int>(std::floor(caret.y())), bottom = static_cast<int>(std::ceil(caret.bottom()));
    bar.setValue((std::min)(top, (std::max)(bar.value(), bottom - viewport.height())));
}

std::size_t TextEdit::positionAt(Point point) const
{
    if (!paragraph)
    {
        return 0;
    }

    return paragraph->hitTest(
        {static_cast<float>(point.x() - viewport.x()), static_cast<float>(point.y() - viewport.y() + bar.value())});
}

Rect TextEdit::inputMethodRect() const
{
    if (!paragraph || isReadOnly())
    {
        return {};
    }

    const auto caret = paragraph->caret(cursorPosition());
    return Rect(viewport.x() + (std::min)(viewport.width() - 1, static_cast<int>(std::round(caret.x()))),
                viewport.y() + static_cast<int>(std::floor(caret.y())) - bar.value(),
                1,
                static_cast<int>(std::ceil(caret.height())))
        .intersected(viewport);
}

void TextEdit::keyPressEvent(const KeyEvent& e)
{
    if (e.key == KeyEvent::Enter && !e.control)
    {
        textInputEvent("\n");
        return;
    }

    if (paragraph
        && (e.key == KeyEvent::Up || e.key == KeyEvent::Down
            || (!e.control && (e.key == KeyEvent::Home || e.key == KeyEvent::End))))
    {
        auto       caret    = paragraph->caret(cursorPosition());
        float      x        = preferredX < 0 ? caret.x() : preferredX;
        float      y        = caret.center().y();
        const bool vertical = e.key == KeyEvent::Up || e.key == KeyEvent::Down;
        if (vertical)
        {
            y = e.key == KeyEvent::Up ? caret.y() - 1 : caret.bottom() + 1;
        }
        else
        {
            x = e.key == KeyEvent::Home ? 0 : static_cast<float>(viewport.width());
        }

        auto pos = paragraph->hitTest({x, y});
        setSelection(e.shift ? textCursor().anchor() : pos, pos);
        if (vertical)
        {
            preferredX = x;
        }

        return;
    }

    LineEdit::keyPressEvent(e);
}

void TextEdit::paintEvent(Painter& painter)
{
    style().drawPrimitive(painter, Primitive::Field, styleOption());
    if (!paragraph)
    {
        return;
    }

    painter.save();
    painter.intersectClipRect(viewport);
    PointF origin(static_cast<float>(viewport.x()), static_cast<float>(viewport.y() - bar.value()));
    auto   current = textCursor();
    if (hasFocus() && current.hasSelection())
    {
        for (auto r : paragraph->selection(current.anchor(), current.position()))
        {
            painter.fillRect(RectF(origin + r.topLeft(), r.size()), palette().textSelection);
        }
    }

    painter.setPen(text().empty() || !isEnabled() ? palette().muted : palette().text);
    if (text().empty() && !placeholderText().empty())
    {
        painter.drawTextLayout(origin,
                               TextLayout(placeholderText(), style().font, static_cast<float>(viewport.width())));
    }
    else
    {
        painter.drawTextLayout(origin, *paragraph);
    }

    if (hasFocus() && !isReadOnly())
    {
        painter.fillRect(inputMethodRect(), palette().caret);
    }

    painter.restore();
}
} // namespace qotik
