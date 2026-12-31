/**
 * \file
 * \brief Framed containers.
 */
#pragma once

#include <qotik/core/Property.h>
#include <qotik/widgets/Widget.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief Container using the inherited panel surface and an optional inward border.
 * Supply layout margins to keep children clear of the border. */
class Frame : public Widget
{
public:
    /** \brief Creates a bordered panel. \param parent Optional owner. */
    QOTIK_WIDGETS_EXPORT explicit Frame(Widget* parent = nullptr);

    /** \brief Releases this object's resources. */
    QOTIK_WIDGETS_EXPORT ~Frame() override;

    Property<bool> bordered {true}; /**< Whether to draw the outline. */

    /** \brief Returns the paint extent reported by the effective style. */
    Rect visualBounds() const override
    {
        StyleOption option;
        initStyleOption(option);
        option.states.setFlag(State::Bordered, bordered.value());
        return style().visualBounds(Control::Frame, option);
    }

protected:
    /** \brief Paints the panel and border. \param painter Local painter. */
    QOTIK_WIDGETS_EXPORT void paintEvent(Painter& painter) override;
};

/** \} */
} // namespace qotik
