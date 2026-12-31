/**
 * \file
 * \brief Shared user commands.
 */
#pragma once

#include <memory>
#include <qotik/core/ScopedConnection.h>
#include <qotik/gui/Icon.h>
#include <qotik/widgets/Shortcut.h>
#include <qotik/widgets/Widgets.h>
#include <string>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief A GUI-thread command shared by presentations. Keep it alive during notifications. */
class Action
{
public:
    /** \brief Creates an enabled command. \param caption Initial UTF-8 label. */
    explicit Action(const std::string& caption = {})
        : m_text(caption)
    {
    }

    /** \brief Returns the UTF-8 caption. */
    const std::string& text() const noexcept
    {
        return m_text;
    }

    /** \brief Changes the UTF-8 caption. \param value New UTF-8 caption. */
    void setText(const std::string& value)
    {
        if (m_text != value)
        {
            m_text = value;
            changed();
        }
    }

    /** \brief Returns the borrowed icon or null. */
    const Icon* icon() const noexcept
    {
        return m_icon;
    }

    /** \brief Changes the borrowed icon or null. \param value New borrowed icon or null. */
    void setIcon(const Icon* value)
    {
        if (m_icon != value)
        {
            m_icon = value;
            changed();
        }
    }

    /** \brief Returns the enabled state. */
    bool isEnabled() const noexcept
    {
        return m_enabled;
    }

    /** \brief Changes the enabled state. \param value New enabled state. */
    void setEnabled(bool value)
    {
        if (m_enabled != value)
        {
            m_enabled = value;
            if (m_shortcut)
            {
                m_shortcut->enabled = value;
            }

            changed();
        }
    }

    /** \brief Returns the toggle mode. */
    bool isCheckable() const noexcept
    {
        return m_checkable;
    }

    /** \brief Changes the toggle mode. \param value New toggle mode. */
    void setCheckable(bool value)
    {
        if (m_checkable != value)
        {
            m_checkable = value;
            if (!value)
            {
                m_checked = false;
            }

            changed();
        }
    }

    /** \brief Returns the checked state. */
    bool isChecked() const noexcept
    {
        return m_checked;
    }

    /** \brief Changes the checked state. \param value New checked state. */
    void setChecked(bool value)
    {
        if (m_checked != value && m_checkable)
        {
            m_checked = value;
            changed();
        }
    }

    /** \brief Installs a dedicated shortcut. Register it with WidgetWindow::addShortcut().
     * \param binding Shared key binding or null to detach. */
    void setShortcut(const std::shared_ptr<Shortcut>& binding)
    {
        m_connection = ScopedConnection();
        m_shortcut   = binding;
        if (binding)
        {
            binding->enabled = m_enabled;
            m_connection     = binding->activated.connect([this] { trigger(); });
        }

        changed();
    }

    /** \brief Returns the current binding or null. */
    std::shared_ptr<Shortcut> shortcut() const
    {
        return m_shortcut;
    }

    /** \brief Runs the enabled command, updating toggle state before notification. */
    void trigger()
    {
        if (m_enabled)
        {
            if (m_checkable && !(m_grouped && m_checked))
            {
                setChecked(!m_checked);
            }

            triggered();
        }
    }

    Signal<> triggered; /**< Notifies command handlers. */
    Signal<> changed;   /**< Notifies attached presentations. */

private:
    friend class ActionGroup;
    bool m_grouped = false;

    QOTIK_DISABLE_COPY_MOVE(Action)
    std::string               m_text;
    const Icon*               m_icon    = nullptr;
    bool                      m_enabled = true, m_checkable = false, m_checked = false;
    std::shared_ptr<Shortcut> m_shortcut;
    ScopedConnection          m_connection;
};

/** \} */
} // namespace qotik
