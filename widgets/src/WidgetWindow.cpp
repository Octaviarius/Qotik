#include "WidgetLoop.h"

#include <algorithm>
#include <qotik/core/Timer.h>
#include <qotik/gui/Painter.h>
#include <qotik/widgets/Popup.h>
#include <qotik/widgets/WidgetWindow.h>

namespace qotik
{
struct WidgetWindow::ToolTip
{
    Timer timer {detail::widgetLoop()};
};

void WidgetWindow::hideTip()
{
    if (m_tip)
    {
        m_tip->timer.stop();
    }

    if (m_tipVisible)
    {
        m_tipVisible = false;
        update();
    }
}

void WidgetWindow::paintTip(Painter& painter)
{
    if (!m_tipVisible || !m_hover || m_hover->toolTip().empty())
    {
        return;
    }

    auto&      style = m_hover->style();
    TextOption text;
    m_hover->initStyleOption(text);
    text.text          = &m_hover->toolTip();
    const int  padding = int(style.metric(Metric::Padding));
    const auto wanted  = style.labelSize(text) + Size(2 * padding, 2 * padding);
    const auto anchor  = Rect(m_hover->mapToWindow({}), m_hover->size());
    text.rect          = Popup::place(anchor, wanted, size());
    if (text.rect.isEmpty())
    {
        return;
    }

    painter.save();
    painter.intersectClipRect(text.rect);
    style.drawControl(painter, Control::ToolTip, text);

    painter.restore();
}

WidgetWindow::WidgetWindow()
{
    m_root.m_host = this;
    m_root.setGeometry(rect());
}

WidgetWindow::~WidgetWindow()
{
    m_root.m_host = nullptr;
}

void WidgetWindow::resizeEvent(const ResizeEvent&)
{
    m_root.setGeometry(rect());
    m_layoutPending = false;
    layoutWidgets();
    m_root.activateLayout();
}

void WidgetWindow::paintEvent(const PaintEvent&)
{
    Painter painter(*this);
    render(painter);
}

void WidgetWindow::render(Painter& painter)
{
    if (m_layoutPending)
    {
        m_layoutPending = false;
        layoutWidgets();
        m_root.activateLayout();
    }

    painter.save();
    painter.intersectClipRect(m_root.rect());
    painter.fillRect(m_root.rect(), m_root.palette().window);
    m_root.render(painter);
    paintTip(painter);
    if (m_focus)
    {
        const auto popup = m_focus->popupRect();
        if (!popup.isEmpty())
        {
            painter.intersectClipRect(popup);
            m_focus->paintPopup(painter);
        }
    }

    painter.restore();
}

HitResult WidgetWindow::widgetAt(Point point)
{
    if (m_focus && m_focus->popupRect().contains(point))
    {
        return {m_focus, Widget::Body};
    }

    if (!m_root.rect().contains(point))
    {
        return {nullptr, Widget::None};
    }

    return m_root.pick(point);
}

void WidgetWindow::forget(Widget& branch, bool notify)
{
    if (branch.includes(m_focus))
    {
        if (notify)
        {
            changeFocus(nullptr);
        }
        else
        {
            m_focus = nullptr;
        }
    }

    if (branch.includes(m_capture))
    {
        if (notify)
        {
            mouseCaptureLostEvent();
        }
        else
        {
            m_capture = nullptr;
        }
    }

    if (branch.includes(m_hover))
    {
        hideTip();
        if (notify)
        {
            hover({nullptr, Widget::None});
        }
        else
        {
            m_hover = nullptr;
        }
    }
}

void WidgetWindow::hover(HitResult hit)
{
    auto* old = m_hover;
    if (old && old != hit.widget)
    {
        hideTip();
        m_hover        = nullptr;
        old->m_hovered = Widget::None;
        old->setState(State::Hovered, false);
        old->leaveEvent();
    }

    m_hover = hit.widget;
    if (m_hover && m_hover->m_hovered != hit.part)
    {
        m_hover->m_hovered = hit.part;
        if (old == m_hover)
        {
            m_hover->update();
        }
        else
        {
            m_hover->setState(State::Hovered, true);
            m_hover->enterEvent();
            if (m_hover && !m_hover->toolTip().empty() && !m_capture)
            {
                if (!m_tip)
                {
                    m_tip.reset(new ToolTip);
                    m_tip->timer.timeout.connect([this] {
                        if (m_hover && !m_capture && !m_hover->toolTip().empty())
                        {
                            m_tipVisible = true;
                            update();
                        }
                    });
                }

                m_tip->timer.start(500, true);
            }
        }
    }
}

void WidgetWindow::route(const MouseEvent& event, MouseHandler handler)
{
    if (m_capture && handler != &Widget::wheelEvent)
    {
        auto*                 target  = m_capture;
        const bool            overlay = target->isOverlay();
        BasicPoint<long long> origin(target->geometry().topLeft());
        BasicRect<long long>  clip(target->rect());

        // Accumulate the target origin in each ancestor's coordinates.
        // Intersect in target space while walking upward. An overlay inherits
        // its owner's position but draws outside its owner's clip.
        for (auto* parent = target->parent(); parent; parent = parent->parent())
        {
            if (!overlay)
            {
                const auto size = parent->size();
                clip            = clip.intersected({-origin.x(), -origin.y(), size.width(), size.height()});
            }

            origin = origin + parent->geometry().topLeft();
        }

        const auto   mapped = event.position - origin;
        const Point  local(mapped);
        const PartId part = clip.contains(mapped) ? target->hitTest(local) : PartId(Widget::None);
        hover({part ? target : nullptr, part});
        if (m_capture != target)
        {
            return;
        }

        if (handler == &Widget::mouseReleaseEvent && event.button == m_button)
        {
            m_capture         = nullptr;
            target->m_pressed = Widget::None;
            target->update();
        }

        (target->*handler)({local, event.button, event.wheelDelta, part});
        return;
    }

    const auto hit = widgetAt(event.position);
    if (handler == &Widget::mousePressEvent && m_focus && hit.widget != m_focus && !m_focus->popupRect().isEmpty())
    {
        // Consume a second press on the opener so its release cannot reopen the menu.
        if (event.button == MouseButton::Left && hit.widget && hit.widget == m_focus->parent()
            && hit.widget->states().testFlag(State::HasMenu))
        {
            changeFocus(hit.widget);
            return;
        }

        changeFocus(nullptr);
    }

    hover(hit);
    auto* target = hit.widget;
    if (target && m_hover == target)
    {
        if (handler == &Widget::mousePressEvent)
        {
            if (target->isFocusable())
            {
                target->setFocus();
            }

            if (m_hover != target)
            {
                return;
            }

            m_capture         = target;
            target->m_pressed = hit.part;
            target->update();
            m_button = event.button;
        }

        (target->*handler)({target->mapFromWindow(event.position), event.button, event.wheelDelta, hit.part});
    }
}

void WidgetWindow::mouseLeaveEvent()
{
    hover({nullptr, Widget::None});
}

void WidgetWindow::mouseMoveEvent(const MouseEvent& event)
{
    route(event, &Widget::mouseMoveEvent);
}

void WidgetWindow::mousePressEvent(const MouseEvent& event)
{
    route(event, &Widget::mousePressEvent);
    hideTip();
}

void WidgetWindow::context(Widget* target, Point point)
{
    for (auto* item = target; item; item = item->parent())
    {
        if (item->contextMenuEvent(item->mapFromWindow(point)))
        {
            return;
        }
    }

    if (target)
    {
        contextMenuRequested(target, point);
    }
}

void WidgetWindow::mouseReleaseEvent(const MouseEvent& event)
{
    const bool right = event.button == MouseButton::Right && m_button == event.button && m_capture;
    route(event, &Widget::mouseReleaseEvent);
    if (right)
    {
        context(widgetAt(event.position).widget, event.position);
    }
}

void WidgetWindow::wheelEvent(const MouseEvent& event)
{
    route(event, &Widget::wheelEvent);
}

void WidgetWindow::mouseCaptureLostEvent()
{
    auto* target = m_capture;
    m_capture    = nullptr;
    if (target)
    {
        target->m_pressed = Widget::None;
        target->update();
        target->mouseCancelEvent();
    }
}

void WidgetWindow::changeFocus(Widget* target)
{
    if (target == m_focus)
    {
        return;
    }

    auto* previous = m_focus;
    m_focus        = nullptr;
    if (previous)
    {
        previous->setState(State::Focused, false);
        previous->focusOutEvent();
    }

    if (!m_focus && target && target->window() == this && target->isFocusable() && target->isEnabled()
        && target->isVisible())
    {
        m_focus = target;
        target->setState(State::Focused, true);
        target->focusInEvent();
    }
}

void WidgetWindow::focusEvent(const FocusEvent& event)
{
    if (!event.focused)
    {
        mouseCaptureLostEvent();
        changeFocus(nullptr);
        mouseLeaveEvent();
    }
}

struct WidgetWindow::Traversal
{
    Widget* first    = nullptr;
    Widget* last     = nullptr;
    Widget* previous = nullptr;
    Widget* next     = nullptr;
};

void WidgetWindow::visit(Widget& node, Traversal& order)
{
    if (!node.isEnabled() || !node.isVisible())
    {
        return;
    }

    if (node.isFocusable())
    {
        if (!order.first)
        {
            order.first = &node;
        }

        if (&node == m_focus)
        {
            order.previous = order.last;
        }

        if (m_focus && order.last == m_focus)
        {
            order.next = &node;
        }

        order.last = &node;
    }

    for (auto* child : node.children())
    {
        visit(*child, order);
    }
}

void WidgetWindow::removeShortcut(const std::shared_ptr<Shortcut>& shortcut)
{
    auto remove = [&](const std::weak_ptr<Shortcut>& entry) { return entry.expired() || entry.lock() == shortcut; };
    m_shortcuts.erase(std::remove_if(m_shortcuts.begin(), m_shortcuts.end(), remove), m_shortcuts.end());
}

void WidgetWindow::addShortcut(const std::shared_ptr<Shortcut>& shortcut)
{
    removeShortcut(shortcut);
    if (shortcut)
    {
        m_shortcuts.emplace_back(shortcut);
    }
}

Widget* WidgetWindow::mnemonicTarget(Widget& node, unsigned key)
{
    if (!node.isEnabled() || !node.isVisible())
    {
        return nullptr;
    }

    if (node.mnemonic() == key)
    {
        return &node;
    }

    for (auto* child : node.children())
    {
        if (auto* match = mnemonicTarget(*child, key))
        {
            return match;
        }
    }

    return nullptr;
}

void WidgetWindow::keyPressEvent(const KeyEvent& event)
{
    hideTip();
    if (!event.control && !event.alt && (event.key == KeyEvent::Menu || (event.shift && event.key == KeyEvent::F10)))
    {
        auto* target = m_focus ? m_focus : &m_root;
        if (!event.repeat)
        {
            context(target, target->mapToWindow(target->rect().center()));
        }

        return;
    }

    for (const auto& entry : m_shortcuts)
    {
        auto shortcut = entry.lock();
        if (shortcut && shortcut->matches(event))
        {
            if (!event.repeat || shortcut->autoRepeat)
            {
                shortcut->activated();
            }

            return;
        }
    }

    if (event.alt && !event.control && event.key)
    {
        if (auto* target = mnemonicTarget(m_root, event.key))
        {
            if (!event.repeat)
            {
                target->mnemonicEvent();
            }

            return;
        }
    }

    if (event.key == KeyEvent::Tab && !event.control && !event.alt)
    {
        Traversal order;
        visit(m_root, order);
        auto* next = event.shift ? order.previous : order.next;
        changeFocus(next ? next : (event.shift ? order.last : order.first));
    }
    else if (m_focus)
    {
        m_focus->keyPressEvent(event);
    }
}

void WidgetWindow::keyReleaseEvent(const KeyEvent& event)
{
    if (m_focus && (event.key != KeyEvent::Tab || event.control || event.alt))
    {
        m_focus->keyReleaseEvent(event);
    }
}

void WidgetWindow::requestLayout()
{
    m_layoutPending = true;
    update();
}

void WidgetWindow::textInputEvent(const std::string& text)
{
    if (m_focus)
    {
        m_focus->textInputEvent(text);
    }
}

Rect WidgetWindow::inputMethodRect() const
{
    if (!m_focus)
    {
        return {};
    }

    const auto area = m_focus->inputMethodRect();
    return area.isEmpty() ? Rect() : Rect(m_focus->mapToWindow(area.topLeft()), area.size());
}
} // namespace qotik
