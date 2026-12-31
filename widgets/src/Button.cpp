#include <qotik/widgets/Button.h>
#include <stdexcept>

namespace qotik
{
Button::Button(Widget* parent)
    : Pressable(parent)
{
    text.changed.connect([this](const std::string&) { updateGeometry(); });
}

void Button::bindMenu(Menu* menu)
{
    if (m_menu)
    {
        m_menu->m_button = nullptr;
    }

    m_menu = menu;
    if (m_menu)
    {
        m_menu->m_button = this;
    }

    setState(State::HasMenu, m_menu != nullptr);
    updateGeometry();
}

void Button::setMenu(Menu* menu)
{
    if (menu && menu->parent() != this)
    {
        throw std::invalid_argument("Button menu must be a child of its button");
    }

    if (menu == m_menu)
    {
        return;
    }

    if (menu && menu->m_button)
    {
        menu->m_button->bindMenu(nullptr);
    }

    auto* previous = this->menu();
    bindMenu(menu);
    if (previous)
    {
        previous->close();
    }
}

bool Button::showMenu()
{
    auto* popup = menu();
    return popup && isEnabled() && isVisible() && (popup->isOpen() || popup->showAt({mapToWindow({}), size()}));
}

void Button::keyPressEvent(const KeyEvent& event)
{
    if (event.key == KeyEvent::Down && !event.control && !event.shift && !event.repeat && menu())
    {
        showMenu();
        return;
    }

    Pressable::keyPressEvent(event);
}

Size Button::sizeHint() const
{
    const auto option = styleOption();
    return style().sizeFromContents(Control::Button, style().labelSize(option), option);
}

PartId Button::hitTest(Point point) const
{
    return style().hitTest(Control::Button, point, styleOption());
}

void Button::paintEvent(Painter& painter)
{
    style().drawControl(painter, Control::Button, styleOption());
}

Button::~Button()
{
    if (m_menu)
    {
        m_menu->m_button = nullptr;
    }
}
} // namespace qotik
