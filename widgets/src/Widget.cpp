#include <algorithm>
#include <qotik/gui/Painter.h>
#include <qotik/widgets/Widget.h>
#include <qotik/widgets/WidgetWindow.h>
#include <stdexcept>

namespace qotik
{
Widget::Widget(Widget* parent)
{
    if (!widgetsAvailable())
    {
        throw std::logic_error("Widgets requires an application on this thread");
    }

    setParent(parent);
}

Widget::~Widget()
{
    detach();
    while (!m_children.empty())
    {
        auto* child = m_children.back();
        m_children.pop_back();
        child->m_parent = nullptr;
        delete child;
    }
}

void Widget::detach() noexcept
{
    if (m_parent)
    {
        auto& list = m_parent->m_children;
        list.erase(std::find(list.begin(), list.end(), this));
        m_parent = nullptr;
    }
}

void Widget::setParent(Widget* parent)
{
    if (m_parent == parent)
    {
        return;
    }

    if (m_host)
    {
        throw std::invalid_argument("Cannot reparent a window root");
    }

    for (auto* p = parent; p; p = p->m_parent)
    {
        if (p == this)
        {
            throw std::invalid_argument("Widget parent cycle");
        }
    }

    if (parent)
    {
        parent->m_children.push_back(this);
    }

    detach();
    m_parent = parent;
}

void Widget::setGeometry(Rect bounds)
{
    if (bounds.width() < 0 || bounds.height() < 0)
    {
        throw std::invalid_argument("Negative widget extent");
    }

    if (m_host && bounds != m_host->rect())
    {
        throw std::invalid_argument("Resize the hosting window instead");
    }

    if (m_bounds == bounds)
    {
        return;
    }

    const auto previous = size();
    m_bounds            = bounds;
    if (previous != size())
    {
        resizeEvent({size()});
    }
}

Point Widget::mapToWindow(Point point) const noexcept
{
    for (auto* p = this; p; p = p->m_parent)
    {
        point = point + p->m_bounds.topLeft();
    }

    return point;
}

States Widget::states() const noexcept
{
    auto       result    = m_states;
    const auto inherited = States(State::Enabled) | State::Visible;
    for (auto* p = m_parent; p; p = p->m_parent)
    {
        result = result & (p->m_states | ~inherited);
    }

    return result;
}

void Widget::setState(State flag, bool on)
{
    if (m_states.testFlag(flag) == on)
    {
        return;
    }

    m_states.setFlag(flag, on);
}

WidgetWindow* Widget::window() const noexcept
{
    auto* node = this;
    while (node->m_parent)
    {
        node = node->m_parent;
    }

    return node->m_host;
}

void Widget::render(Painter& painter)
{
    if (!m_states.testFlag(State::Visible) || painter.clipRect().intersected(RectF(m_bounds)).isEmpty())
    {
        return;
    }

    painter.save();
    painter.translate(m_bounds.x(), m_bounds.y());
    painter.intersectClipRect(rect());
    painter.save();
    paintEvent(painter);
    painter.restore();

    for (auto* child : m_children)
    {
        child->render(painter);
    }

    painter.restore();
}
} // namespace qotik
