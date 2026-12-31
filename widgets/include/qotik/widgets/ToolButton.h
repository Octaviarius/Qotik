/**
 * \file
 * \brief Compact action presentation.
 */
#pragma once

#include <qotik/widgets/Action.h>
#include <qotik/widgets/Button.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief A button synchronized with a shared command. Shows the caption when no icon is available. */
class ToolButton : public Button
{
public:
    /** \brief Creates a tool button. \param parent Owner. */
    explicit ToolButton(Widget* parent = nullptr)
        : Button(parent)
    {
    }

    /** \brief Attaches a command, disconnecting the previous one.
     * \param action Command or null to clear.
     */
    void setAction(const std::shared_ptr<Action>& action)
    {
        m_change.disconnect();
        m_action = action;
        if (action)
        {
            m_change = action->changed.connect([this] { sync(); });
        }

        sync();
    }

    /** \brief Returns the associated command, if any. */
    std::shared_ptr<Action> action() const
    {
        return m_action;
    }

    /** \brief Returns compact dimensions for an icon-only action. */
    Size sizeHint() const override
    {
        if (!icon().isVisible())
        {
            return Button::sizeHint();
        }

        int side = (std::max)(int(style().metric(Metric::MinimumHeight)),
                              16 + 2 * int(style().metric(Metric::Padding)));
        return {side, side};
    }

protected:
    /** \brief Executes the current action. */
    void activate() override
    {
        auto action = m_action;
        if (action)
        {
            action->trigger();
        }
        else
        {
            Button::activate();
        }
    }

    /** \brief Draws latched actions with a pressed surface. \param painter Local painter. */
    void paintEvent(Painter& painter) override
    {
        auto o = styleOption();
        if (m_action && m_action->isChecked())
        {
            o.states.setFlag(State::Pressed, true);
        }

        style().drawControl(painter, Control::ToolButton, o);
    }

private:
    void sync()
    {
        setEnabled(m_action && m_action->isEnabled());
        setText(m_action ? m_action->text() : std::string());
        setToolTip(text.value());
        setIcon(m_action ? m_action->icon() : nullptr, {16, 16}, IconPosition::Only);
        setCheckable(m_action && m_action->isCheckable());
        setChecked(m_action && m_action->isChecked());
        update();
    }

    std::shared_ptr<Action> m_action;
    ScopedConnection        m_change;
};

/** \} */
} // namespace qotik
