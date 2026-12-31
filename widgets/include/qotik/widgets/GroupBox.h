/**
 * \file
 * \brief Captioned frames.
 */
#pragma once

#include <qotik/widgets/BoxLayout.h>
#include <qotik/widgets/Frame.h>
#include <qotik/widgets/Label.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief A styled frame with a fixed caption above a flexible content widget.
 * Attach child widgets and the group layout to content().
 */
class GroupBox : public Frame
{
public:
    /** \brief Creates an untitled group. \param parent Optional owner. */
    explicit GroupBox(Widget* parent = nullptr)
        : Frame(parent)
    {
        SizePolicy fixed;
        fixed.vertical = Policy::Fixed;
        m_title.setSizePolicy(fixed);
        m_title.setVisible(false);
        setLayout<BoxLayout>(Orientation::Vertical, 8, Margins(12, 10, 12, 12));
    }

    /** \brief Changes the caption. \param text UTF-8 title or empty to hide. */
    void setTitle(const std::string& text)
    {
        m_title.setText(text);
        m_title.setVisible(!text.empty());
    }

    /** \brief Returns the current caption. */
    const std::string& title() const noexcept
    {
        return m_title.text.value();
    }

    /** \brief Returns the owned child container. */
    Widget& content() noexcept
    {
        return m_content;
    }

private:
    Label  m_title {this};
    Widget m_content {this};
};

/** \} */
} // namespace qotik
