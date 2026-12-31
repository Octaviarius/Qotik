/**
 * \file
 * \brief Single-line static text.
 */
#pragma once

#include <qotik/core/Property.h>
#include <qotik/widgets/Widget.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief A text display using the inherited font and palette. */
class Label : public Widget
{
public:
    /** \brief Creates an empty left-aligned label. \param parent Optional owner. */
    QOTIK_WIDGETS_EXPORT explicit Label(Widget* parent = nullptr);

    /** \brief Releases this control and its attached children. */
    QOTIK_WIDGETS_EXPORT ~Label() override;

    Property<std::string> text;                        /**< UTF-8 content. Changes request layout and painting. */
    Property<Alignment>   alignment {Alignment::Left}; /**< Horizontal text alignment. */

    /** \brief Updates the label. \param value UTF-8 content. */
    void setText(const std::string& value)
    {
        text = value;
    }

    /** \brief Sets horizontal alignment. \param value New alignment. */
    void setAlignment(Alignment value)
    {
        alignment = value;
    }

    /** \brief Returns the measured text extent. */
    QOTIK_WIDGETS_EXPORT Size sizeHint() const override;

    /** \brief Returns the paint extent reported by the effective style. */
    Rect visualBounds() const override
    {
        return style().visualBounds(Control::Label, styleOption());
    }

    /** \brief Installs borrowed artwork and requests layout. Reinstall after modifying variants.
     * \param icon Must outlive its use. Null removes the icon.
     * \param size Logical dimensions. \param position Placement relative to text.
     */
    void setIcon(const Icon* icon, Size size = {16, 16}, IconPosition position = IconPosition::Left)
    {
        m_icon.source   = icon;
        m_icon.size     = size;
        m_icon.position = position;
        updateGeometry();
    }

    /** \brief Returns the current artwork and placement. */
    const IconPlacement& icon() const noexcept
    {
        return m_icon;
    }

protected:
    /** \brief Returns borrowed content and the current appearance. */
    TextOption styleOption() const
    {
        TextOption option;
        initStyleOption(option);
        option.icon      = m_icon;
        option.text      = &text.value();
        option.alignment = alignment.value();
        return option;
    }

    /** \brief Draws the text primitive. \param painter Local painter. */
    QOTIK_WIDGETS_EXPORT void paintEvent(Painter& painter) override;

private:
    IconPlacement m_icon;
};

/** \} */
} // namespace qotik
