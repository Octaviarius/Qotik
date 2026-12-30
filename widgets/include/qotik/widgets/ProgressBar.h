/**
 * \file
 * \brief Progress indicators.
 */
#pragma once

#include <qotik/widgets/RangeWidget.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief Horizontal progress from the minimum on the left to the maximum on the right. */
class ProgressBar : public RangeWidget
{
public:
    using RangeWidget::RangeWidget;
    /** \brief Returns a preferred track size. */
    Size sizeHint() const override
    {
        return {120, style().metrics.indicatorSize};
    }

protected:
    /** \brief Draws the track and completed range. \param painter Local painter. */
    QOTIK_WIDGETS_EXPORT void paintEvent(Painter& painter) override;
};

/** \} */
} // namespace qotik
