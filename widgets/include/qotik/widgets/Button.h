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
class Button : public Pressable
{
public:
    /** \brief Creates an empty button. \param parent Optional owner. */
    QOTIK_WIDGETS_EXPORT explicit Button(Widget* parent = nullptr);

    /** \brief Releases this control and its attached children. */
    QOTIK_WIDGETS_EXPORT ~Button() override;

    Property<std::string> text; /**< UTF-8 caption. Updates request layout. */

    /** \brief Changes the caption. \param value UTF-8 text. */
    void setText(const std::string& value)
    {
        text = value;
    }

    /** \brief Returns text size plus padding and minimum height. */
    QOTIK_WIDGETS_EXPORT Size sizeHint() const override;

    /** \brief Returns Body inside the styled outline. \param point Local pixel. */
    QOTIK_WIDGETS_EXPORT PartId hitTest(Point point) const override;

    /** \brief Returns the paint extent reported by the effective style. */
    Rect visualBounds() const override
    {
        return style().visualBounds(Control::Button, styleOption());
    }

protected:
    /** \brief Returns borrowed content and the current appearance. */
    TextOption styleOption() const
    {
        TextOption option;
        initStyleOption(option);
        option.text = &text.value();

        return option;
    }

    /** \brief Draws the surface, caption and focus ring. \param painter Local painter. */
    QOTIK_WIDGETS_EXPORT void paintEvent(Painter& painter) override;
};

/** \} */
} // namespace qotik
