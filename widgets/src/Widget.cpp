#include "FlatStyle.h"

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

    thread_local const Style*         applicationStyle   = nullptr;
    thread_local const Palette*       applicationPalette = nullptr;
    thread_local std::vector<Widget*> roots;

    void unregisterRoot(Widget* root)
    {
        const auto it = std::find(roots.begin(), roots.end(), root);
        if (it != roots.end())
        {
            *it = roots.back();
            roots.pop_back();
        }
    }

} // namespace

Widget::Widget(Widget* parent)
{
    if (!widgetsAvailable())
    {
        throw std::logic_error("Widgets requires an application on this thread");
    }

    if (parent)
    {
        parent->m_children.push_back(this);
        m_parent = parent;
        if (parent->m_layout)
        {
            parent->updateGeometry();
        }
    }
    else
    {
        roots.push_back(this);
    }
}

Widget::~Widget()
{
    if (!m_parent)
    {
        unregisterRoot(this);
    }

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

    const auto* oldStyle   = &style();
    const auto* oldPalette = paletteOverride();
    update();
    if (!parent)
    {
        roots.push_back(this);
    }

    if (parent)
    {
        parent->m_children.push_back(this);
    }

    if (m_parent && m_parent->m_layout)
    {
        m_parent->updateGeometry();
    }

    if (!m_parent)
    {
        unregisterRoot(this);
    }

    detach();
    m_parent         = parent;
    m_preferredValid = false;
    if (parent && parent->m_layout)
    {
        parent->updateGeometry();
    }

    const bool  changed = oldStyle != &style();
    const auto* current = paletteOverride();
    appearanceChanged(changed, oldPalette != current);
    if (changed)
    {
        updateGeometry();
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
    if (m_overlay || !m_states.testFlag(State::Visible) || m_bounds.isEmpty())
    {
        return;
    }

    const auto local = rect().united(visualBounds());
    auto       ink   = local;
    ink.translate(m_bounds.x(), m_bounds.y());
    if (painter.clipRect().intersected(RectF(ink)).isEmpty())
    {
        return;
    }

    m_lastPainted = local;
    painter.save();
    const PointF offset(m_bounds.topLeft());
    painter.translate(offset.x(), offset.y());
    painter.save();
    painter.intersectClipRect(local);
    paintEvent(painter);
    painter.restore();

    // A parent's own decoration never enlarges the viewport of its children.
    if (!m_children.empty())
    {
        painter.intersectClipRect(rect());
        for (auto* child : m_children)
        {
            child->render(painter);
        }
    }

    painter.restore();
}

void Widget::update() const
{
    if (!isVisible() || !window())
    {
        return;
    }

    invalidate(rect().united(visualBounds()).united(m_lastPainted));
}

void Widget::update(Rect area) const
{
    if (!isVisible() || !window())
    {
        return;
    }

    invalidate(area.intersected(rect().united(visualBounds()).united(m_lastPainted)));
}

void Widget::invalidate(Rect area) const
{
    for (auto* node = this; node; node = node->m_parent)
    {
        if (node != this)
        {
            area = area.intersected(node->rect());
        }

        if (area.isEmpty())
        {
            return;
        }

        area.translate(node->m_bounds.x(), node->m_bounds.y());
        if (node->m_host)
        {
            node->m_host->update(area);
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
    // The caller has already checked the point against this widget's bounds.
    if (m_overlay || !m_states.testFlag(State::Visible) || !m_states.testFlag(State::Enabled))
    {
        return {nullptr, None};
    }

    for (auto it = m_children.rbegin(); it != m_children.rend(); ++it)
    {
        auto* child = *it;
        if (!child->m_bounds.contains(local))
        {
            continue;
        }

        const auto hit = child->pick(local - child->m_bounds.topLeft());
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

    static thread_local const detail::FlatStyle fallback;
    return fallback;
}

const Palette* Widget::paletteOverride() const noexcept
{
    for (auto* p = this; p; p = p->m_parent)
    {
        if (p->m_palette)
        {
            return p->m_palette;
        }
    }

    return applicationPalette;
}

const Palette& Widget::palette() const
{
    const auto* colors = paletteOverride();
    return colors ? *colors : style().defaultPalette();
}

void Widget::appearanceChanged(bool styleChanged, bool paletteChanged)
{
    if (!styleChanged && !paletteChanged)
    {
        return;
    }

    m_preferredValid = false;
    if (styleChanged)
    {
        styleChangeEvent();
    }

    if (paletteChanged || (styleChanged && !paletteOverride()))
    {
        paletteChangeEvent();
    }

    for (auto* child : m_children)
    {
        const bool inheritedStyle  = styleChanged && !child->m_style;
        const bool inheritedColors = paletteChanged && !child->m_palette;
        child->appearanceChanged(inheritedStyle, inheritedColors);
    }
}

void Widget::setStyle(const Style* style)
{
    m_style = style;
    appearanceChanged(true, false);
    updateGeometry();
}

void Widget::setPalette(const Palette* palette)
{
    m_palette = palette;
    appearanceChanged(false, true);
    update();
}

void Widget::setDefaultStyle(const Style* style)
{
    applicationStyle = style;
    for (auto* root : roots)
    {
        if (!root->m_style)
        {
            root->appearanceChanged(true, false);
            root->updateGeometry();
        }
    }
}

void Widget::setDefaultPalette(const Palette* palette)
{
    applicationPalette = palette;
    for (auto* root : roots)
    {
        if (!root->m_palette)
        {
            root->appearanceChanged(false, true);
            root->update();
        }
    }
}

void Widget::updateGeometry() const
{
    for (auto* node = this; node; node = node->m_parent)
    {
        node->m_preferredValid = false;
        if (node->m_host)
        {
            node->m_host->requestLayout();
        }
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
    layoutEvent();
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

void Widget::initStyleOption(StyleContext& option) const
{
    option.rect        = rect();
    option.states      = states();
    option.palette     = &palette();
    option.hoveredPart = m_hovered;
    option.pressedPart = m_pressed != None                      ? m_pressed :
                         option.states.testFlag(State::Pressed) ? PartId(Body) :
                                                                  PartId(None);
}
} // namespace qotik
