#pragma once

#include <algorithm>
#include <qotik/widgets/Style.h>

namespace qotik
{
namespace detail
{
    inline double rangeFraction(const SliderOption& range)
    {
        const double span = double(range.maximum) - range.minimum;
        return span <= 0 ? 0 : (std::max)(0., (std::min)(1., (range.value - double(range.minimum)) / span));
    }

    void drawCheck(Painter& painter, Rect bounds, Color ink, States states);
    void drawDropDown(const Style& style, Painter& painter, const FieldOption& field, TextRole role = TextRole::Normal);
} // namespace detail
} // namespace qotik
