#pragma once

#include <qotik/widgets/Style.h>

namespace qotik
{
namespace detail
{
    PainterPath roundedOutline(Rect bounds, float radius);
    void        drawCheck(Painter& painter, Rect bounds, Color ink);
} // namespace detail
} // namespace qotik
