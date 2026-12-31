/**
 * \file
 * \brief Integer range controls.
 */
#pragma once

#include <qotik/core/Signal.h>
#include <qotik/widgets/Widget.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief Bounded integer control, initially at zero in [0,100]. */
class RangeWidget : public Widget
{
public:
    /** \brief Creates a range control. \param parent Optional owner. */
    QOTIK_WIDGETS_EXPORT explicit RangeWidget(Widget* parent = nullptr);
    /** \brief Returns the inclusive lower limit. */
    int minimum() const noexcept
    {
        return m_min;
    }

    /** \brief Returns the inclusive upper limit. */
    int maximum() const noexcept
    {
        return m_max;
    }

    /** \brief Returns the current clamped value. */
    int value() const noexcept
    {
        return m_value;
    }

    /** \brief Updates the limits and clamps the current value. \param low Minimum. \param high Maximum.
     * \throws std::invalid_argument If the limits are reversed. */
    QOTIK_WIDGETS_EXPORT void setRange(int low, int high);
    /** \brief Sets a clamped value. \param next Requested position. */
    QOTIK_WIDGETS_EXPORT void setValue(int next);
    Signal<int>               valueChanged; /**< Emitted once for each change of the bounded value. */
protected:
    /** \brief Returns the current bounds, range and value. */
    SliderOption rangeOption() const
    {
        SliderOption option;
        initStyleOption(option);
        option.minimum = minimum();
        option.maximum = maximum();
        option.value   = value();
        return option;
    }

    /** \brief Maps the value to [0,1], returning zero for a collapsed range. */
    double fraction() const noexcept
    {
        return m_min == m_max ? 0.0 : (double(m_value) - m_min) / (double(m_max) - m_min);
    }

private:
    int m_min = 0, m_max = 100, m_value = 0;
};

/** \} */
} // namespace qotik
