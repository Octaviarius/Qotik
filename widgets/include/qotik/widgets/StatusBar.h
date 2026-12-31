/**
 * \file
 * \brief Status messages and indicators.
 */
#pragma once

#include <qotik/core/Timer.h>
#include <qotik/widgets/BoxLayout.h>
#include <qotik/widgets/Label.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief A line of status text with optional temporary messages.
 * Attach permanent indicators as direct children after construction.
 */
class StatusBar : public Widget
{
public:
    /** \brief Starts with no message. \param parent Owner. */
    QOTIK_WIDGETS_EXPORT explicit StatusBar(Widget* parent = nullptr);

    /** \brief Changes the message restored when temporary text expires.
     * \param text UTF-8 message.
     */
    void setText(const std::string& text)
    {
        m_text = text;
        if (!m_timer.isActive())
        {
            m_label.setText(text);
        }
    }

    /** \brief Returns the displayed status text. */
    const std::string& text() const noexcept
    {
        return m_label.text.value();
    }

    /** \brief Shows temporary feedback. \param text UTF-8 feedback.
     * \param milliseconds Positive duration. Zero or negative clears the override.
     */
    void showMessage(const std::string& text, int milliseconds = 2500)
    {
        m_timer.stop();
        m_label.setText(milliseconds > 0 && m_timer.start(milliseconds, true) ? text : m_text);
    }

private:
    Label       m_label {this};
    std::string m_text;
    Timer       m_timer;
};

/** \} */
} // namespace qotik
