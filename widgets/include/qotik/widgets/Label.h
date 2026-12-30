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
class QOTIK_WIDGETS_EXPORT Label : public Widget
{
public:
    /** \brief Creates an empty left-aligned label. \param parent Optional owner. */
    explicit Label(Widget* parent = nullptr);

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
    Size sizeHint() const override;

protected:
    /** \brief Draws the text primitive. \param painter Local painter. */
    void paintEvent(Painter& painter) override;
};

/** \} */
} // namespace qotik
