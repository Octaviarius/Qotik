#include <algorithm>
#include <qotik/gui/Painter.h>
#include <qotik/widgets/CommonStyle.h>
#include <qotik/widgets/Widget.h>
#include <qotik/widgets/WidgetWindow.h>
#include <stdexcept>
#include <system_error>

namespace qotik
{
namespace
{
    thread_local const Style* applicationStyle = nullptr;
} // namespace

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
    if (auto* host = window())
    {
        host->forget(*this, false);
    }

    try
    {
        update();
        if (m_parent && m_parent->m_layout)
        {
            m_parent->updateGeometry();
        }
    }
    catch (const std::system_error&)
    {
        // Destruction must still detach the node if the native host is unavailable.
    }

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

    if (auto* host = window())
    {
        host->forget(*this, true);
    }

    update();
    if (parent)
    {
        parent->m_children.push_back(this);
    }

    if (m_parent && m_parent->m_layout)
    {
        m_parent->updateGeometry();
    }

    detach();
    m_parent = parent;
    if (parent && parent->m_layout)
    {
        parent->updateGeometry();
    }

    update();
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

    if (auto* host = window())
    {
        if (includes(host->focusWidget()) && !host->focusWidget()->popupRect().isEmpty())
        {
            host->update();
        }
    }

    update();
    const auto previous = size();
    m_bounds            = bounds;
    update();
    if (previous != size())
    {
        resizeEvent({size()});
        if (m_layout)
        {
            updateGeometry();
        }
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

    if (flag == State::Visible && !on)
    {
        update();
    }

    m_states.setFlag(flag, on);
    if (flag == State::Visible && m_parent && m_parent->m_layout)
    {
        m_parent->updateGeometry();
    }

    if (!on && (flag == State::Visible || flag == State::Enabled))
    {
        if (auto* host = window())
        {
            host->forget(*this, true);
        }
    }

    update();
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
    const PointF offset(m_bounds.topLeft());
    painter.translate(offset.x(), offset.y());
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

void Widget::update(Rect area) const
{
    for (auto* p = this; p; p = p->m_parent)
    {
        if (!p->m_states.testFlag(State::Visible))
        {
            return;
        }

        area = area.intersected(p->rect());
        if (area.isEmpty())
        {
            return;
        }

        area.translate(p->m_bounds.x(), p->m_bounds.y());
        if (p->m_host)
        {
            p->m_host->update(area);
        }
    }
}

void Widget::raise()
{
    if (!m_parent || m_parent->m_children.back() == this)
    {
        return;
    }

    auto& list = m_parent->m_children;
    auto  it   = std::find(list.begin(), list.end(), this);
    std::rotate(it, it + 1, list.end());
    if (m_parent->m_layout)
    {
        m_parent->updateGeometry();
    }

    update();
}

void Widget::lower()
{
    if (!m_parent || m_parent->m_children.front() == this)
    {
        return;
    }

    auto& list = m_parent->m_children;
    auto  it   = std::find(list.begin(), list.end(), this);
    std::rotate(list.begin(), it, it + 1);
    if (m_parent->m_layout)
    {
        m_parent->updateGeometry();
    }

    update();
}

HitResult Widget::pick(Point local)
{
    if (!m_states.testFlag(State::Visible) || !m_states.testFlag(State::Enabled) || !rect().contains(local))
    {
        return {nullptr, None};
    }

    for (auto it = m_children.rbegin(); it != m_children.rend(); ++it)
    {
        auto*      child = *it;
        const auto hit   = child->pick(local - child->geometry().topLeft());
        if (hit.widget)
        {
            return hit;
        }
    }

    const PartId part = hitTest(local);
    return {part == None ? nullptr : this, part};
}

bool Widget::includes(const Widget* node) const noexcept
{
    for (; node; node = node->m_parent)
    {
        if (node == this)
        {
            return true;
        }
    }

    return false;
}

void Widget::setFocusable(bool enabled)
{
    m_focusable = enabled;
    if (!enabled)
    {
        clearFocus();
    }
}

void Widget::setFocus()
{
    if (isFocusable() && isVisible() && isEnabled())
    {
        if (auto* host = window())
        {
            host->changeFocus(this);
        }
    }
}

void Widget::clearFocus()
{
    if (hasFocus())
    {
        if (auto* host = window())
        {
            host->changeFocus(nullptr);
        }
    }
}

const Style& Widget::style() const
{
    for (auto* p = this; p; p = p->m_parent)
    {
        if (p->m_style)
        {
            return *p->m_style;
        }
    }

    if (applicationStyle)
    {
        return *applicationStyle;
    }

    static thread_local const CommonStyle fallback;
    return fallback;
}

void Widget::setStyle(const Style* style)
{
    m_style = style;
    updateGeometry();
}

void Widget::setDefaultStyle(const Style* style)
{
    applicationStyle = style;
    for (auto* host = WidgetWindow::firstWindow(); host; host = host->m_next)
    {
        host->requestLayout();
    }
}

void Widget::updateGeometry() const
{
    if (auto* host = window())
    {
        host->requestLayout();
    }
}

void Widget::setSizePolicy(const SizePolicy& value)
{
    if (value.stretch <= 0 || value.minimum.width() < 0 || value.minimum.height() < 0
        || value.maximum.width() < value.minimum.width() || value.maximum.height() < value.minimum.height())
    {
        throw std::invalid_argument("Invalid size limits");
    }

    m_policy = value;
    updateGeometry();
}

Size Widget::sizeHint() const
{
    return m_layout ? m_layout->sizeHint(*this) : Size();
}

void Widget::setLayout(std::unique_ptr<Layout> layout)
{
    m_layout = std::move(layout);
    updateGeometry();
}

void Widget::activateLayout()
{
    if (m_layout)
    {
        m_layout->apply(*this);
    }

    for (auto* child : m_children)
    {
        if (child->isVisible())
        {
            child->activateLayout();
        }
    }
}

void Widget::wheelEvent(const WidgetMouseEvent& event)
{
    if (m_parent)
    {
        const auto point = event.position + geometry().topLeft();
        m_parent->wheelEvent({point, event.button, event.wheelDelta, m_parent->hitTest(point)});
    }
}
} // namespace qotik
