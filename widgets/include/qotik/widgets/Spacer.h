/**
 * \file
 * \brief Fixed and stretchable gaps.
 */
#pragma once

#include <qotik/widgets/Widget.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief Invisible, input-transparent layout item. */
class Spacer : public Widget
{
public:
    /** \brief Reserves a fixed gap. \param extent Fixed size. \param parent Container. */
    explicit Spacer(Size extent, Widget* parent = nullptr)
        : Widget(parent)
    {
        SizePolicy policy;
        policy.minimum = policy.maximum = extent;
        setSizePolicy(policy);
    }

    /** \brief Takes a share of surplus space. \param direction Expansion axis.
     * \param weight Positive relative weight. \param parent Container. */
    explicit Spacer(Orientation direction, int weight = 1, Widget* parent = nullptr)
        : Widget(parent)
    {
        SizePolicy policy;
        policy.horizontal = direction == Orientation::Horizontal ? Policy::Expanding : Policy::Fixed;
        policy.vertical   = direction == Orientation::Vertical ? Policy::Expanding : Policy::Fixed;
        policy.stretch    = weight;
        setSizePolicy(policy);
    }

    /** \brief Always ignores input. \param point Local position. */
    PartId hitTest(Point point) const override
    {
        (void)point;
        return None;
    }
};

/** \} */
} // namespace qotik
