/**
 * \file
 * \brief Styled push buttons.
 */
#pragma once

#include <qotik/core/Property.h>
#include <qotik/widgets/Pressable.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief A text action using the same button contour for painting and pointer input. */
class QOTIK_WIDGETS_EXPORT Button : public Pressable
{
public:
    /** \brief Creates an empty button. \param parent Optional owner. */
    explicit Button(Widget* parent = nullptr);

    Property<std::string> text; /**< UTF-8 caption. Updates request layout. */

    /** \brief Changes the caption. \param value UTF-8 text. */
    void setText(const std::string& value)
    {
        text = value;
    }

    /** \brief Returns text size plus padding and minimum height. */
    Size sizeHint() const override;

    /** \brief Returns Body inside the styled outline. \param point Local pixel. */
    PartId hitTest(Point point) const override;

protected:
    /** \brief Draws the surface, caption and focus ring. \param painter Local painter. */
    void paintEvent(Painter& painter) override;
};

/** \} */
} // namespace qotik
