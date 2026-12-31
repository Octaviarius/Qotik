#pragma once
#include "Surface.h"

#include <qotik/gui/Box.h>

namespace qotik
{
namespace detail
{
    using Mask = std::vector<unsigned char>;
    Mask rasterMask(ID2D1Geometry* geometry, RectF area, float scale, Size size);
    void drawShadow(Surface& surface, const PainterPath& path, const Shadow& shadow);
} // namespace detail
} // namespace qotik
