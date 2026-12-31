#include <qotik/gui/Painter.h>
#include <qotik/widgets/TabBar.h>
namespace qotik
{
int TabBar::addTab(const std::string& text)
{
    if (m_labels.size() >= Previous - 1)
    {
        return -1;
    }

    const int index = count();
    m_labels.push_back(text);
    if (index)
    {
        arrange();
    }

    updateGeometry();
    if (index == 0)
    {
        setCurrentIndex(0);
    }

    return index;
}

void TabBar::removeTab(int index)
{
    if (index < 0 || index >= count())
    {
        return;
    }

    m_labels.erase(m_labels.begin() + index);
    const int old = m_current;
    m_current     = old > index ? old - 1 : (std::min)(old, count() - 1);
    arrange();
    updateGeometry();
    if (old >= index)
    {
        currentChanged(m_current);
    }
}

void TabBar::setCurrentIndex(int index)
{
    if (index < 0 || index >= count() || index == m_current)
    {
        return;
    }

    m_current = index;
    arrange();
    update();
    currentChanged(index);
}

void TabBar::arrange()
{
    m_bounds.assign(m_labels.size(), Rect());
    m_button = 0;
    if (!count() || rect().isEmpty())
    {
        return;
    }

    std::vector<int> widths;
    int              total = 0;
    const int        pad   = int(style().metric(Metric::Padding));
    for (const auto& text : m_labels)
    {
        const int width = (std::max)(1, style().textSize(text).width() + 2 * pad);
        widths.push_back(width);
        total += width;
    }

    const int w   = size().width();
    int       end = count();
    if (total > w)
    {
        m_button            = (std::min)(size().height(), w / 4);
        const int available = w - 2 * m_button;
        m_first             = (std::min)(m_first, m_current);
        total               = widths[m_current];
        int start           = m_current;
        while (start > m_first && total + widths[start - 1] <= available)
        {
            total += widths[--start];
        }

        end = m_current + 1;
        while (end < count() && total + widths[end] <= available)
        {
            total += widths[end++];
        }

        while (start > 0 && total + widths[start - 1] <= available)
        {
            total += widths[--start];
        }

        m_first = start;
    }
    else
    {
        m_first = 0;
    }

    int x     = m_button;
    int extra = w - 2 * m_button - total;
    for (int i = m_first; i < end; ++i)
    {
        const int share  = extra / (end - i);
        const int width  = widths[i] + share;
        m_bounds[i]      = {x, 0, width, size().height()};
        x               += width;
        extra           -= share;
    }
}

Rect TabBar::tabRect(int index) const
{
    return index >= 0 && index < count() ? m_bounds[index] : Rect();
}

PartId TabBar::hitTest(Point point) const
{
    if (!count() || !rect().contains(point))
    {
        return None;
    }

    if (point.x() < m_button)
    {
        return Previous;
    }

    if (point.x() >= size().width() - m_button)
    {
        return Next;
    }

    for (int i = m_first; i < count() && !m_bounds[i].isEmpty(); ++i)
    {
        if (m_bounds[i].contains(point))
        {
            return PartId(i + 1);
        }
    }

    return None;
}

Size TabBar::sizeHint() const
{
    int width = 0;
    for (const auto& label : m_labels)
    {
        width += style().textSize(label).width() + 2 * int(style().metric(Metric::Padding));
    }

    return {width, int(style().metric(Metric::MinimumHeight))};
}

void TabBar::paintEvent(Painter& painter)
{
    TextOption o;
    initStyleOption(o);
    if (m_button)
    {
        for (bool next : {false, true})
        {
            MarkOption nav(o);
            nav.direction = next ? Direction::Right : Direction::Left;
            nav.rect      = {next ? size().width() - m_button : 0, 0, m_button, size().height()};
            nav.states.setFlag(State::Enabled, isEnabled() && (next ? m_current + 1 < count() : m_current > 0));
            style().drawPrimitive(painter, Primitive::Arrow, nav);
        }
    }

    for (int i = m_first; i < count() && !m_bounds[i].isEmpty(); ++i)
    {
        o.rect = tabRect(i);
        o.text = &m_labels[i];
        o.states.setFlag(State::Selected, i == m_current);
        o.states.setFlag(State::Hovered, hoveredPart() == i + 1);
        painter.save();
        painter.intersectClipRect(o.rect);
        style().drawControl(painter, Control::Tab, o);
        painter.restore();
    }
}

void TabBar::keyPressEvent(const KeyEvent& event)
{
    switch (event.key)
    {
        case KeyEvent::Left:
            setCurrentIndex(m_current - 1);
            break;
        case KeyEvent::Right:
            setCurrentIndex(m_current + 1);
            break;
        case KeyEvent::Home:
            setCurrentIndex(0);
            break;
        case KeyEvent::End:
            setCurrentIndex(count() - 1);
            break;
        default:
            break;
    }
}

TabBar::TabBar(Widget* parent)
    : Widget(parent)
{
    setFocusable(true);
}

TabBar::~TabBar() = default;
} // namespace qotik
