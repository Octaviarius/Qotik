/**
 * \file
 * \brief Layout dividers.
 */
#pragma once

#include <qotik/widgets/Widget.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief A non-interactive rule with fixed thickness and flexible length. */
class Separator : public Widget
{
public:
    /** \brief Creates a styled rule. \param parent Owner. \param axis Line direction. */
    explicit Separator(Widget* parent = nullptr, Orientation axis = Orientation::Horizontal)
        : Widget(parent)
        , m_axis(axis)
    {
        SizePolicy policy;
        (axis == Orientation::Horizontal ? policy.vertical : policy.horizontal) = Policy::Fixed;
        setSizePolicy(policy);
    }

    /** \brief Returns the preferred space around the line. */
    Size sizeHint() const override
    {
        int side = (std::max)(1, int(style().metric(Metric::Spacing)));
        return m_axis == Orientation::Horizontal ? Size(1, side) : Size(side, 1);
    }

    /** \brief Passes input through. \param point Local point. */
    PartId hitTest(Point point) const override
    {
        (void)point;
        return None;
    }

protected:
    /** \brief Draws the divider. \param painter Local painter. */
    void paintEvent(Painter& painter) override
    {
        StyleOption o;
        initStyleOption(o);
        if (m_axis == Orientation::Horizontal)
        {
            o.rect = {0, rect().center().y(), size().width(), 1};
        }
        else
        {
            o.rect = {rect().center().x(), 0, 1, size().height()};
        }

        style().drawPrimitive(painter, Primitive::Separator, o);
    }

private:
    Orientation m_axis;
};

/** \} */
} // namespace qotik
