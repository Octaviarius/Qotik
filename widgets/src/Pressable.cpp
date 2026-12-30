#include <qotik/widgets/Pressable.h>

namespace qotik
{
Pressable::Pressable(Widget* parent)
    : Widget(parent)
{
    setFocusable(true);
}

void Pressable::click()
{
    if (!isEnabled() || !canActivate())
    {
        return;
    }

    activate();
    clicked();
}

void Pressable::beginPress(Source source)
{
    if (m_source != Source::Idle || !isEnabled() || !canActivate())
    {
        return;
    }

    m_source = source;
    setState(State::Pressed, true);
    pressed();
}

void Pressable::endPress(bool accepted)
{
    if (m_source == Source::Idle)
    {
        return;
    }

    m_source = Source::Idle;
    setState(State::Pressed, false);
    released();
    if (accepted && isVisible())
    {
        click();
    }
}

void Pressable::cancelPress()
{
    endPress(false);
}

void Pressable::mousePressEvent(const WidgetMouseEvent& event)
{
    if (event.button == MouseButton::Left && event.part != None)
    {
        beginPress(Source::Mouse);
    }
}

void Pressable::mouseMoveEvent(const WidgetMouseEvent& event)
{
    if (m_source == Source::Mouse)
    {
        setState(State::Pressed, event.part != None);
    }
}

void Pressable::mouseReleaseEvent(const WidgetMouseEvent& event)
{
    if (m_source == Source::Mouse && event.button == MouseButton::Left)
    {
        endPress(event.part != None);
    }
}

void Pressable::leaveEvent()
{
    if (m_source == Source::Mouse)
    {
        setState(State::Pressed, false);
    }
}

void Pressable::mouseCancelEvent()
{
    if (m_source == Source::Mouse)
    {
        cancelPress();
    }
}

void Pressable::keyPressEvent(const KeyEvent& event)
{
    if (m_source == Source::Idle && !event.repeat && isActivationKey(event))
    {
        m_key = event.key;
        beginPress(Source::Keyboard);
    }
}

void Pressable::keyReleaseEvent(const KeyEvent& event)
{
    if (m_source == Source::Keyboard && event.key == m_key)
    {
        endPress(true);
    }
}

void Pressable::focusOutEvent()
{
    cancelPress();
}

Pressable::~Pressable() = default;
} // namespace qotik
