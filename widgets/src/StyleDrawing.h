#pragma once

#include <qotik/widgets/Style.h>

namespace qotik
{
namespace detail
{
    void drawCheck(Painter& painter, Rect bounds, Color ink);
    void drawDropDown(const Style& style, Painter& painter, const FieldOption& field, TextRole role = TextRole::Normal);
} // namespace detail
} // namespace qotik
