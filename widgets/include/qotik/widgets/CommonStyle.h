/**
 * \file
 * \brief Default composition of controls from primitives.
 */
#pragma once

#include <qotik/widgets/Style.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief Overridable standard appearance. Delegate unknown IDs to this implementation. */
class CommonStyle : public Style
{
public:
    /** \brief Constructs the default appearance. */
    QOTIK_WIDGETS_EXPORT CommonStyle();
    /** \brief Copies the style settings. \param other Source style. */
    QOTIK_WIDGETS_EXPORT CommonStyle(const CommonStyle& other);

    /** \brief Copies visual settings. \param other Source style. \return This style. */
    QOTIK_WIDGETS_EXPORT CommonStyle& operator=(const CommonStyle& other);

    /** \brief Releases resources after detaching the style. */
    QOTIK_WIDGETS_EXPORT ~CommonStyle() override;
    /** \brief Paints a primitive.
     * \param painter Local painter. \param element Primitive ID. \param option Local parameters.
     */
    QOTIK_WIDGETS_EXPORT void drawPrimitive(Painter&           painter,
                                            Primitive          element,
                                            const StyleOption& option) const override;
    /** \brief Composes a control. Mismatched parameters and unknown IDs are ignored.
     * \param painter Local painter. \param control Control ID. \param option Local parameters.
     */
    QOTIK_WIDGETS_EXPORT void drawControl(Painter& painter, Control control, const StyleOption& option) const override;

protected:
    /** \brief Returns the foreground used for button captions and scroll arrows.
     * \param palette Resolved palette. \param states Effective button state.
     */
    virtual Color buttonInk(const Palette& palette, States states) const
    {
        (void)states;
        return palette.onAccent;
    }
};

/** \} */
} // namespace qotik
