#pragma once

#include "Surface.h"

namespace qotik
{
namespace detail
{
    template <typename Write>
    ComPtr<ID2D1PathGeometry> buildGeometry(ID2D1Factory* factory, Write write)
    {
        ComPtr<ID2D1PathGeometry> path;
        ComPtr<ID2D1GeometrySink> sink;
        checkResult(factory->CreatePathGeometry(path.GetAddressOf()), "CreatePathGeometry");
        checkResult(path->Open(sink.GetAddressOf()), "Open");
        write(sink.Get());
        checkResult(sink->Close(), "Close");
        return path;
    }

    inline ComPtr<ID2D1PathGeometry> innerStroke(ID2D1Geometry* shape, float width)
    {
        ComPtr<ID2D1Factory> factory;
        shape->GetFactory(factory.GetAddressOf());

        // The centered band extends by width on each side of the contour.
        // Intersect in vector space before rasterizing, independently of the widget clip.
        constexpr float tolerance = 1.f / 16; // Maximum curve flattening error in client pixels.
        const auto      band      = buildGeometry(factory.Get(), [&](ID2D1GeometrySink* sink) {
            checkResult(shape->Widen(2 * width, nullptr, nullptr, tolerance, sink), "Widen");
        });

        return buildGeometry(factory.Get(), [&](ID2D1GeometrySink* sink) {
            checkResult(shape->CombineWithGeometry(band.Get(), D2D1_COMBINE_MODE_INTERSECT, nullptr, tolerance, sink),
                        "CombineWithGeometry");
        });
    }
} // namespace detail
} // namespace qotik
