#pragma once

#include <algorithm>
#include <cmath>

namespace qotik
{
namespace detail
{
    inline int sliderValue(double position, int travel, int minimum, int maximum)
    {
        const double pos = (std::max)(0., (std::min)(double(travel), position));
        return static_cast<int>(std::round(minimum + (double(maximum) - minimum) * (pos / travel)));
    }
} // namespace detail
} // namespace qotik
