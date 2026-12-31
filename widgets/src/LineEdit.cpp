#include "TextOffsets.h"

#include <cmath>
#include <qotik/gui/Painter.h>
#include <qotik/gui/TextLayout.h>
#include <qotik/widgets/LineEdit.h>
#include <qotik/widgets/WidgetWindow.h>

namespace qotik
{
LineEdit::LineEdit(Widget* parent)
    : LineEdit(parent, false)
{
}

LineEdit::LineEdit(Widget* parent, bool multiline)
    : Widget(parent)
    , multiline(multiline)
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
        model = std::make_shared<TextModel>(multiline);
    }

    if (model->isMultiline() != multiline)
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

        cursor.select(text(), map(cursor.anchor()), map(cursor.position()));
        update();
        textChangeEvent();
        textChanged(text());
    });

    update();
    if (changed)
    {
        textChangeEvent();
        textChanged(text());
    }
    else
    {
        cursorChangeEvent();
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

namespace
{
    bool slotAccepts(char slot, char ch)
    {
        const bool digit  = ch >= '0' && ch <= '9';
        const bool letter = (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z');
        return slot == '0' ? digit : slot == 'A' ? letter : letter || digit;
    }
} // namespace

void LineEdit::setInputMask(const std::string& pattern)
{

    if (multiline && !pattern.empty())
    {
        throw std::invalid_argument("Input masks require a single line");
    }

    std::vector<std::size_t> positions;
    for (std::size_t i = 0; i < pattern.size(); ++i)
    {
        char ch = pattern[i];
        if (ch == '0' || ch == 'A' || ch == 'X')
        {
            positions.push_back(i);
        }
        else if (ch < 32 || ch > 126 || slotAccepts('X', ch))
        {
            throw std::invalid_argument("Invalid mask literal");
        }
    }

    if (!pattern.empty() && positions.empty())
    {
        throw std::invalid_argument("Mask requires an input slot");
    }

    mask   = pattern;
    slots  = std::move(positions);
    scroll = 0;
    update();
}

bool LineEdit::fits(const std::string& value) const
{
    if (value.size() > slots.size())
    {
        return false;
    }

    for (std::size_t i = 0; i < value.size(); ++i)
    {
        if (!slotAccepts(mask[slots[i]], value[i]))
        {
            return false;
        }
    }

    return true;
}

void LineEdit::textInputEvent(const std::string& value)
{
    if (!readOnly && !value.empty())
    {

        if (mask.empty())
        {
            replace(value);
            return;
        }

        std::string raw;
        auto        slot = cursor.start();
        if (slot >= slots.size())
        {
            return;
        }

        std::size_t offset = slot ? slots[slot - 1] + 1 : 0;
        for (char ch : value)
        {
            if (offset < mask.size() && (slot == slots.size() || offset < slots[slot]) && ch == mask[offset])
            {
                ++offset;
                continue;
            }

            if (slot >= slots.size() || !slotAccepts(mask[slots[slot]], ch))
            {
                return;
            }

            raw    += ch;
            offset  = slots[slot++] + 1;
        }

        if (!raw.empty() && fits(text().substr(0, cursor.start()) + raw + text().substr(cursor.end())))
        {
            replace(raw);
        }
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
            submit();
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

    cursorChangeEvent();
    update();
}

std::string LineEdit::displayText() const
{
    if (!password)
    {

        if (mask.empty() || text().empty() || !fits(text()))
        {
            return text();
        }

        std::string formatted = mask.substr(0,
                                            text().size() == slots.size() ? mask.size() : slots[text().size() - 1] + 1);
        for (std::size_t i = 0; i < text().size(); ++i)
        {
            formatted[slots[i]] = text()[i];
        }

        return formatted;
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

    if (!password && !mask.empty() && fits(text()))
    {
        return (std::min)(text().size(),
                          static_cast<std::size_t>(std::lower_bound(slots.begin(), slots.end(), pos) - slots.begin()));
    }

    return password ? detail::byteOffset(text(), pos / 3) : pos;
}

void LineEdit::mousePressEvent(const WidgetMouseEvent& e)
{
    if (e.button == MouseButton::Left)
    {
        dragging = true;
        cursor.moveTo(text(), positionAt(e.position));
        cursorChangeEvent();
        update();
    }
}

void LineEdit::mouseMoveEvent(const WidgetMouseEvent& e)
{
    if (dragging)
    {
        cursor.moveTo(text(), positionAt(e.position), true);
        cursorChangeEvent();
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

    auto advance = [&](std::size_t pos) { return static_cast<int>(std::round(layout.caret(displayOffset(pos)).x())); };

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

std::size_t LineEdit::displayOffset(std::size_t pos) const
{
    if (password)
    {
        return 3 * detail::characters(text(), 0, pos);
    }

    if (!mask.empty() && pos && fits(text()))
    {
        return pos == slots.size() ? mask.size() : slots[pos - 1] + 1;
    }

    return pos;
}

Rect LineEdit::inputMethodRect() const
{
    if (readOnly)
    {
        return {};
    }

    const auto area = style().partRect(Control::LineEdit, StylePart::Contents, styleOption());
    if (area.isEmpty())
    {
        return {};
    }

    const TextLayout layout(displayText(), style().font);
    const auto       caret  = layout.caret(displayOffset(cursor.position()));
    const int        height = (std::min)(area.height(), static_cast<int>(std::ceil(caret.height())));
    const int        x      = static_cast<int>(std::round(caret.x())) - scroll;
    return {area.x() + (std::max)(0, (std::min)(x, area.width() - 1)),
            area.y() + (area.height() - height) / 2,
            1,
            height};
}
} // namespace qotik
