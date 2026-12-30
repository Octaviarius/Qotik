#include "../src/windows/InnerStroke.h"

#include <cmath>

using namespace qotik::detail;

namespace
{
// Probe actual vector geometry before a window or a clip can hide an overrun.
bool covers(ID2D1Geometry* band, float x, float y)
{
    BOOL inside = FALSE;
    checkResult(band->FillContainsPoint(D2D1::Point2F(x, y), nullptr, 0.01f, &inside), "FillContainsPoint");
    return inside != FALSE;
}

bool checkWidth(ID2D1Geometry* shape, D2D1_POINT_2F edge, D2D1_POINT_2F normal, float width)
{
    const auto band = innerStroke(shape, width);
    const auto at   = [&](float distance) {
        return covers(band.Get(), edge.x + distance * normal.x, edge.y + distance * normal.y);
    };

    return !at(-0.2f) && at(0.2f) && at(width - 0.2f) && !at(width + 0.2f);
}
} // namespace

int main()
{
    ComPtr<ID2D1Factory> factory;
    checkResult(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, factory.GetAddressOf()), "D2D1CreateFactory");

    ComPtr<ID2D1RoundedRectangleGeometry> pill;
    const auto                            rect = D2D1::RectF(0, 0, 320, 60);
    checkResult(factory->CreateRoundedRectangleGeometry(D2D1::RoundedRect(rect, 30, 30), pill.GetAddressOf()),
                "CreateRoundedRectangleGeometry");
    const auto slanted = buildGeometry(factory.Get(), [](ID2D1GeometrySink* sink) {
        sink->BeginFigure({24, 0}, D2D1_FIGURE_BEGIN_FILLED);
        sink->AddLine({320, 0});
        sink->AddLine({296, 60});
        sink->AddLine({0, 60});
        sink->EndFigure(D2D1_FIGURE_END_CLOSED);
    });

    const float unit         = std::sqrt(0.5f);
    const float normalLength = std::sqrt(60.f * 60 + 24.f * 24);
    for (const float width : {0.5f, 1.f, 1.5f, 2.f, 4.f})
    {
        if (!checkWidth(pill.Get(), {160, 0}, {0, 1}, width))
        {
            return 1;
        }

        if (!checkWidth(pill.Get(), {30 - 30 * unit, 30 - 30 * unit}, {unit, unit}, width))
        {
            return 2;
        }

        if (!checkWidth(slanted.Get(), {12, 30}, {60 / normalLength, 24 / normalLength}, width))
        {
            return 3;
        }
    }

    ComPtr<ID2D1RectangleGeometry> box;
    checkResult(factory->CreateRectangleGeometry(D2D1::RectF(0, 0, 20, 20), box.GetAddressOf()),
                "CreateRectangleGeometry");
    const auto full = innerStroke(box.Get(), 12);
    return covers(full.Get(), 10, 10) && !covers(full.Get(), 20.25f, 10) ? 0 : 4;
}
