#pragma once
#include "InnerStroke.h"

#include <cmath>
#include <qotik/gui/PainterPath.h>
namespace qotik
{
namespace detail
{
    struct PathGeometry
    {
        static ID2D1Geometry* get(const PainterPath& path);
        static bool           equal(const PainterPath& a, const PainterPath& b);
    };

    inline ComPtr<ID2D1PathGeometry> combine(ID2D1Geometry* a, ID2D1Geometry* b, D2D1_COMBINE_MODE mode)
    {
        return buildGeometry(factory(), [&](ID2D1GeometrySink* sink) {
            checkResult(a->CombineWithGeometry(b, mode, nullptr, 1.f / 16, sink), "Combine contours");
        });
    }

    // Round dilation keeps protrusions within the reported paint bounds, even at acute corners.
    inline ComPtr<ID2D1Geometry> offset(ID2D1Geometry* path, float distance)
    {
        if (distance == 0)
        {
            return ComPtr<ID2D1Geometry>(path);
        }

        auto props     = D2D1::StrokeStyleProperties();
        props.lineJoin = D2D1_LINE_JOIN_ROUND;
        ComPtr<ID2D1StrokeStyle> style;
        checkResult(factory()->CreateStrokeStyle(props, nullptr, 0, style.GetAddressOf()), "Contour joins");
        auto band = buildGeometry(factory(), [&](ID2D1GeometrySink* sink) {
            checkResult(path->Widen(2 * std::abs(distance), style.Get(), nullptr, 1.f / 16, sink), "Offset contour");
        });

        return combine(path, band.Get(), distance > 0 ? D2D1_COMBINE_MODE_UNION : D2D1_COMBINE_MODE_EXCLUDE);
    }
} // namespace detail
} // namespace qotik
