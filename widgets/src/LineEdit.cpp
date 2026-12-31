#include "TextOffsets.h"

#include <cmath>
#include <qotik/gui/Painter.h>
#include <qotik/gui/TextLayout.h>
#include <qotik/widgets/LineEdit.h>
#include <qotik/widgets/WidgetWindow.h>

namespace qotik
{
LineEdit::LineEdit(Widget* parent)
    : Widget(parent)
{
    setFocusable(true);
    setModel(nullptr);
}

LineEdit::~LineEdit()
{
    connection.disconnect();
}

void LineEdit::setModel(std::shared_ptr<TextModel> model)
{
    if (!model)
    {
        model = std::make_shared<TextModel>();
    }

    if (model->isMultiline())
    {
        throw std::invalid_argument("Incompatible text model");
    }

    if (model == source)
    {
        return;
    }

    const bool changed = source && text() != model->text();
    connection.disconnect();
    source = std::move(model);
    cursor.moveTo(text(), text().size());
    scroll     = 0;
    connection = source->changed.connect([this](std::size_t start, std::size_t removed, std::size_t inserted) {
        auto map = [=](std::size_t pos) {
            if (pos < start)
            {
                return pos;
            }

            return pos <= start + removed ? start + inserted : pos - removed + inserted;
        };

        setSelection(map(cursor.anchor()), map(cursor.position()));
        textChanged(text());
    });

    update();
    if (changed)
    {
        textChanged(text());
    }
}

void LineEdit::setText(const std::string& value)
{
    auto model = source;
    if (value == text())
    {
        setSelection(value.size(), value.size());
    }

    model->setText(value);
}

void LineEdit::replace(const std::string& value)
{
    auto model = source;
    if (text().compare(cursor.start(), cursor.end() - cursor.start(), value) == 0)
    {
        setSelection(cursor.end(), cursor.end());
        return;
    }

    model->replace(cursor, value);
}

void LineEdit::textInputEvent(const std::string& value)
{
    if (!readOnly && !value.empty())
    {
        replace(value);
    }
}

void LineEdit::keyPressEvent(const KeyEvent& e)
{

    if (readOnly
        && (e.key == KeyEvent::Backspace || e.key == KeyEvent::Delete || (e.control && (e.key == 'Z' || e.key == 'Y'))))
    {
        return;
    }

    if (e.control)
    {
        auto model = source;
        switch (e.key)
        {
            case 'X':
                cut();
                return;
            case 'C':
                copy();
                return;
            case 'V':
                paste();
                return;

            case 'A':
                selectAll();
                return;
            case 'Z':
                if (e.shift)
                {
                    model->redo();
                }
                else
                {
                    model->undo();
                }

                return;
            case 'Y':
                model->redo();
                return;
            default:
                break;
        }
    }

    switch (e.key)
    {
        case KeyEvent::Enter:
            accepted();
            return;
        case KeyEvent::Escape:
            canceled();
            return;
        case KeyEvent::Delete:
        case KeyEvent::Backspace:
            if (!cursor.hasSelection())
            {
                cursor.move(text(), e.key == KeyEvent::Delete, true);
            }

            replace("");
            return;
        case KeyEvent::Home:
            cursor.moveTo(text(), 0, e.shift);
            break;
        case KeyEvent::End:
            cursor.moveTo(text(), text().size(), e.shift);
            break;
        case KeyEvent::Left:
        case KeyEvent::Right:
            cursor.move(text(), e.key == KeyEvent::Right, e.shift);
            break;
        default:
            return;
    }

    update();
}

std::string LineEdit::displayText() const
{
    if (!password)
    {
        return text();
    }

    std::string result;
    for (auto ch : text())
    {
        if ((ch & 0xc0) != 0x80)
        {
            result += u8"\u2022";
        }
    }

    return result;
}

std::size_t LineEdit::positionAt(Point point) const
{
    const auto area = style().partRect(Control::LineEdit, StylePart::Contents, styleOption());

    const auto pos = TextLayout(displayText(), style().font)
                         .hitTest({static_cast<float>(point.x() - area.x() + scroll), 0});
    return password ? detail::byteOffset(text(), pos / 3) : pos;
}

void LineEdit::mousePressEvent(const WidgetMouseEvent& e)
{
    if (e.button == MouseButton::Left)
    {
        dragging = true;
        cursor.moveTo(text(), positionAt(e.position));
        update();
    }
}

void LineEdit::mouseMoveEvent(const WidgetMouseEvent& e)
{
    if (dragging)
    {
        cursor.moveTo(text(), positionAt(e.position), true);
        update();
    }
}

void LineEdit::paintEvent(Painter& p)
{
    auto       option = styleOption();
    const auto area   = style().partRect(Control::LineEdit, StylePart::Contents, option);

    const auto visible = displayText();
    option.placeholder = visible.empty() && !hint.empty();
    option.text        = option.placeholder ? &hint : &visible;
    const TextLayout layout(visible, style().font);
    auto             advance = [&](std::size_t pos) {
        if (password)
        {
            pos = 3 * detail::characters(text(), 0, pos);
        }

        return static_cast<int>(std::round(layout.caret(pos).x()));
    };

    option.cursor = advance(cursor.position());
    option.anchor = advance(cursor.anchor());

    if (!area.isEmpty())
    {
        scroll = (std::max)(option.cursor - area.width() + 1, (std::min)(scroll, option.cursor));
    }

    option.scroll = scroll;
    style().drawControl(p, Control::LineEdit, option);
}

bool LineEdit::copy() const
{
    if (password || !window() || !cursor.hasSelection())
    {
        return false;
    }

    auto value = selectedText();
    return value.find('\0') == std::string::npos && window()->setClipboardText(value);
}

bool LineEdit::cut()
{
    if (readOnly || !copy())
    {
        return false;
    }

    replace("");
    return true;
}

bool LineEdit::paste()
{
    std::string value;
    if (readOnly || !window() || !window()->clipboardText(value) || value.empty())
    {
        return false;
    }

    std::string normalized;
    normalized.reserve(value.size());
    for (std::size_t i = 0; i < value.size(); ++i)
    {
        char ch = value[i];
        if (ch == '\r' || ch == '\n')
        {
            if (ch == '\r' && i + 1 < value.size() && value[i + 1] == '\n')
            {
                ++i;
            }

            ch = source->isMultiline() ? '\n' : ' ';
        }

        normalized += ch;
    }

    textInputEvent(normalized);
    return true;
}
} // namespace qotik
