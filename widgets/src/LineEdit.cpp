#include <qotik/gui/Painter.h>
#include <qotik/widgets/LineEdit.h>
#include <stdexcept>
namespace qotik
{
namespace
{
    void validate(const Style& style, const std::string& value)
    {
        if (value.find_first_of("\r\n") != std::string::npos)
        {
            throw std::invalid_argument("Multiline input");
        }

        style.textSize(value);
    }
} // namespace
LineEdit::LineEdit(Widget* parent)
    : Widget(parent)
{
    setFocusable(true);
}

void LineEdit::setText(const std::string& value)
{
    validate(style(), value);
    const bool changed = value != m_text;
    m_text             = value;
    cursor = anchor = m_text.size();
    update();
    if (changed)
    {
        textChanged(m_text);
    }
}

void LineEdit::replace(const std::string& text)
{
    const auto start   = (std::min)(cursor, anchor);
    const auto end     = (std::max)(cursor, anchor);
    const bool changed = m_text.compare(start, end - start, text) != 0;
    m_text.replace(start, end - start, text);
    cursor = anchor = start + text.size();
    update();
    if (changed)
    {
        textChanged(m_text);
    }
}

void LineEdit::textInputEvent(const std::string& text)
{
    if (text.empty())
    {
        return;
    }

    validate(style(), text);
    replace(text);
}

std::size_t LineEdit::step(std::size_t from, bool forward) const
{
    do
    {
        if (forward)
        {
            if (from == m_text.size())
            {
                return from;
            }
            ++from;
        }
        else
        {
            if (!from)
            {
                return 0;
            }
            --from;
        }
    } while (from < m_text.size() && (m_text[from] & 0xc0) == 0x80);
    return from;
}

void LineEdit::keyPressEvent(const KeyEvent& e)
{
    if (e.control && e.key == 'A')
    {
        selectAll();
        return;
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
            if (anchor == cursor)
            {
                anchor = step(cursor, e.key == KeyEvent::Delete);
            }

            replace("");
            return;
        case KeyEvent::Home:
            cursor = 0;
            break;
        case KeyEvent::End:
            cursor = m_text.size();
            break;
        case KeyEvent::Left:
        case KeyEvent::Right:
            if (!e.shift && anchor != cursor)
            {
                cursor = e.key == KeyEvent::Left ? (std::min)(cursor, anchor) : (std::max)(cursor, anchor);
            }
            else
            {
                cursor = step(cursor, e.key == KeyEvent::Right);
            }

            break;
        default:
            return;
    }

    if (!e.shift)
    {
        anchor = cursor;
    }

    update();
}

int LineEdit::advance(std::size_t offset) const
{
    return offset ? style().textSize(m_text.substr(0, offset)).width() : 0;
}

void LineEdit::mousePressEvent(const WidgetMouseEvent& e)
{
    if (e.button != MouseButton::Left)
    {
        return;
    }

    const int x = e.position.x() + scroll - style().partRect(Control::LineEdit, StylePart::Contents, styleOption()).x();
    std::size_t low = 0, high = m_text.size();
    while (low < high)
    {
        auto mid = low + (high - low) / 2;
        while (mid > low && (m_text[mid] & 0xc0) == 0x80)
        {
            --mid;
        }

        const auto next = step(mid, true);
        if (x < (advance(mid) + advance(next)) / 2)
        {
            high = mid;
        }
        else
        {
            low = next;
        }
    }

    cursor = anchor = low;
    update();
}

void LineEdit::paintEvent(Painter& p)
{

    auto       option = styleOption();
    const auto area   = style().partRect(Control::LineEdit, StylePart::Contents, option);
    option.cursor     = advance(cursor);
    option.anchor     = cursor == anchor ? option.cursor : advance(anchor);
    if (!area.isEmpty())
    {
        scroll = (std::max)(option.cursor - area.width() + 1, (std::min)(scroll, option.cursor));
    }

    option.scroll = scroll;
    style().drawControl(p, Control::LineEdit, option);
}

LineEdit::~LineEdit() = default;
} // namespace qotik
