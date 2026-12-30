/**
 * \file
 * \brief Layout constraints for widgets.
 */
#pragma once

#include <algorithm>
#include <climits>
#include <qotik/gui/Size.h>
#include <qotik/widgets/Widgets.h>

namespace qotik
{
/** \addtogroup widgets */
/** \{ */

/** \brief Shared direction for linear arrangements and controls. */
enum class Orientation
{
    Horizontal, /**< Left to right. */
    Vertical    /**< Top to bottom. */
};

/** \brief Sizing along one axis. */
enum class Policy
{
    Fixed,     /**< Keep the preferred extent. */
    Preferred, /**< Allow shrinking or growing. */
    Expanding  /**< Take surplus space before preferred siblings. */
};

/** \brief Constraints used by layouts. Manual geometry remains explicit. */
struct SizePolicy
{
    Size   minimum;                         /**< Inclusive nonnegative lower bounds. */
    Size   maximum    = {INT_MAX, INT_MAX}; /**< Inclusive upper bounds. */
    Policy horizontal = Policy::Preferred;  /**< Horizontal sizing. */
    Policy vertical   = Policy::Preferred;  /**< Vertical sizing. */
    int    stretch    = 1;                  /**< Positive surplus weight on expanding axes. */

    /** \brief Clamps a preference. \param hint Requested extent. \return Constrained extent. */
    Size bounded(Size hint) const noexcept
    {
        return {(std::max)(minimum.width(), (std::min)(maximum.width(), hint.width())),
                (std::max)(minimum.height(), (std::min)(maximum.height(), hint.height()))};
    }
};

/** \} */
} // namespace qotik
