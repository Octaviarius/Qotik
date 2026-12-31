#include <limits>
#include <qotik/gui/Painter.h>
#include <qotik/widgets/TabBar.h>
namespace qotik
{
int TabBar::addTab(const std::string& text)
{
    if (m_labels.size() >= (std::numeric_limits<PartId>::max)())
    {
        return -1;
    }

    const int index = count();
    m_labels.push_back(text);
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
    update();
    currentChanged(index);
}

Rect TabBar::tabRect(int index) const
{
    if (index < 0 || index >= count())
    {
        return {};
    }

    const auto x = [&](int i) { return int(std::int64_t(i) * size().width() / count()); };
    return {x(index), 0, x(index + 1) - x(index), size().height()};
}

PartId TabBar::hitTest(Point point) const
{
    if (!count() || !rect().contains(point))
    {
        return None;
    }

    return PartId((std::int64_t(point.x() + 1) * count() - 1) / size().width() + 1);
}

Size TabBar::sizeHint() const
{
    int width = 0;
    for (const auto& label : m_labels)
    {
        width = (std::max)(width, style().textSize(label).width());
    }

    return {count() * (width + 4 * int(style().metric(Metric::Padding))), int(style().metric(Metric::MinimumHeight))};
}

void TabBar::paintEvent(Painter& painter)
{
    TextOption o;
    initStyleOption(o);
    for (int i = 0; i < count(); ++i)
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
} // namespace qotik
