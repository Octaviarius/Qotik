#include <qotik/widgets/Button.h>
#include <qotik/widgets/Menu.h>
#include <system_error>

namespace qotik
{
Menu::Menu(Widget* owner)
    : Popup(owner)
{
}

Menu::~Menu()
{
    if (m_button)
    {
        try
        {
            m_button->bindMenu(nullptr);
            if (isOpen() && window())
            {
                window()->update();
            }
        }
        catch (const std::system_error&)
        {
            // Keep the menu detached even if the native host cannot repaint.
        }
    }
}

void Menu::addAction(const std::shared_ptr<Action>& action)
{
    if (!action)
    {
        return;
    }

    auto* root = this;
    while (root->m_up)
    {
        root = root->m_up;
    }

    m_items.push_back({action, nullptr, action->changed.connect([root] {
                           if (root->isOpen())
                           {
                               root->window()->update();
                           }
                       })});
}

Menu& Menu::addMenu(const std::string& caption)
{
    addAction(caption);
    auto* child            = new Menu(this);
    child->m_up            = this;
    m_items.back().submenu = child;
    return *child;
}

int Menu::rows() const
{
    return int(m_level->m_items.size()) + (m_level != this);
}

bool Menu::showAt(Rect anchor)
{
    m_anchor = anchor;
    return enter(this);
}

bool Menu::enter(Menu* level)
{
    if (level->m_items.empty())
    {
        return false;
    }

    int width = style().textSize("Back").width();
    for (const auto& entry : level->m_items)
    {
        width = (std::max)(width, style().textSize(entry.action->text()).width());
    }

    const int height = (std::max)(int(style().metric(Metric::MinimumHeight)), style().textSize("M").height() + 8);
    if (!open(m_anchor, {width + height * 2, height * (int(level->m_items.size()) + (level != this))}))
    {
        return false;
    }

    m_height = height;
    m_level  = level;
    m_first  = 0;
    select(level != this ? 1 : 0);
    return true;
}

void Menu::select(int row)
{
    m_index        = (std::max)(0, (std::min)(row, rows() - 1));
    const int page = (std::max)(1, size().height() / m_height);
    m_first        = (std::max)(m_index - page + 1, (std::min)(m_first, m_index));
    window()->update();
}

void Menu::dismiss()
{
    if (m_button && parent() == m_button && m_button->isFocusable())
    {
        m_button->setFocus();
    }
    else
    {
        close();
    }
}

void Menu::activate()
{
    const int index = m_index - (m_level != this);
    if (index < 0)
    {
        enter(m_level->m_up);
        return;
    }

    auto& entry = m_level->m_items[index];
    if (!entry.action->isEnabled())
    {
        return;
    }

    if (entry.submenu)
    {
        enter(entry.submenu);
        return;
    }

    auto command = entry.action;
    dismiss();
    command->trigger();
}

void Menu::paintPopup(Painter& painter)
{
    Popup::paintPopup(painter);
    const auto        area = popupRect();
    const std::string back = "Back";
    for (int i = m_first; i < rows(); ++i)
    {
        const int y = area.y() + (i - m_first) * m_height;
        if (y >= area.bottom())
        {
            break;
        }

        const int   index = i - (m_level != this);
        const auto* entry = index < 0 ? nullptr : &m_level->m_items[index];
        TextOption  o;
        initStyleOption(o);
        o.states.setFlag(State::Focused, false);
        o.states.setFlag(State::Selected, i == m_index);
        o.states.setFlag(State::Enabled, !entry || entry->action->isEnabled());
        o.rect = {area.x(), y, area.width(), m_height};
        o.text = entry ? &entry->action->text() : &back;
        if (entry)
        {
            o.icon.source = entry->action->icon();
        }

        style().drawControl(painter, Control::MenuItem, o);
        MarkOption mark(o);
        mark.element = Primitive::MenuBar;
        mark.rect    = {area.right() - m_height, y, m_height, m_height};
        if (!entry || entry->submenu)
        {
            mark.direction = entry ? Direction::Right : Direction::Left;
            style().drawPrimitive(painter, Primitive::Arrow, mark);
        }
        else if (entry->action->isCheckable())
        {
            mark.states.setFlag(State::Checked, entry->action->isChecked());
            mark.rect = mark.rect.adjusted(5, 5, -5, -5);
            style().drawPrimitive(painter, Primitive::Indicator, mark);
        }
    }
}

void Menu::mouseMoveEvent(const WidgetMouseEvent& event)
{
    if (rect().contains(event.position))
    {
        select(m_first + event.position.y() / m_height);
    }
}

void Menu::mouseReleaseEvent(const WidgetMouseEvent& event)
{
    if (event.button == MouseButton::Left && rect().contains(event.position))
    {
        mouseMoveEvent(event);
        activate();
    }
}

void Menu::wheelEvent(const WidgetMouseEvent& event)
{
    select(m_index - event.wheelDelta / 120);
}

void Menu::keyPressEvent(const KeyEvent& event)
{
    switch (event.key)
    {
        case KeyEvent::Up:
            select((m_index + rows() - 1) % rows());
            break;
        case KeyEvent::Down:
            select((m_index + 1) % rows());
            break;
        case KeyEvent::Escape:
            dismiss();
            break;
        case KeyEvent::Left:
            if (m_level != this)
            {
                enter(m_level->m_up);
            }
            else
            {
                dismiss();
            }

            break;
        case KeyEvent::Right:
        {
            const int index = m_index - (m_level != this);
            if (index >= 0 && m_level->m_items[index].submenu)
            {
                activate();
            }

            break;
        }

        case KeyEvent::Space:
        case KeyEvent::Enter:
            activate();
            break;
        default:
            Popup::keyPressEvent(event);
            break;
    }
}
} // namespace qotik
