#include "Surface.h"

#include <algorithm>
#include <cmath>

namespace qotik
{
namespace detail
{
    ComPtr<ID2D1BitmapBrush> Surface::background(RectF area, float blur)
    {
        if (state.masks || area.isEmpty() || !std::isfinite(blur))
        {
            return {};
        }

        const auto& t      = state.transform;
        const float spread = blur * (std::max)(std::hypot(t.a, t.b), std::hypot(t.c, t.d));
        const auto
            region = t.mapRect(area).adjusted(-spread, -spread, spread, spread).intersected(RectF(Rect({}, size())));
        if (region.isEmpty())
        {
            return {};
        }

        const int x = static_cast<int>(std::floor(region.x())), y = static_cast<int>(std::floor(region.y()));
        backdrop = backdrop.united({x, y, int(std::ceil(region.right())) - x, int(std::ceil(region.bottom())) - y});
        float dx, dy;
        target->GetDpi(&dx, &dy);
        dx                /= 96;
        dy                /= 96;
        const auto pixels  = target->GetPixelSize();
        const auto src     = D2D1::RectU(UINT(region.left() * dx),
                                         UINT(region.top() * dy),
                                         (std::min)(pixels.width, UINT(std::ceil(region.right() * dx))),
                                         (std::min)(pixels.height, UINT(std::ceil(region.bottom() * dy))));
        if (src.right <= src.left || src.bottom <= src.top)
        {
            return {};
        }

        const UINT          w = src.right - src.left, h = src.bottom - src.top;
        ComPtr<ID2D1Bitmap> sample;
        const auto          props = D2D1::BitmapProperties(target->GetPixelFormat(), 96, 96);
        checkResult(target->CreateBitmap(D2D1::SizeU(w, h), nullptr, 0, props, sample.GetAddressOf()),
                    "Backdrop buffer");
        target->PopAxisAlignedClip();
        const auto at     = D2D1::Point2U();
        const auto status = sample->CopyFromRenderTarget(&at, target, &src);
        apply();
        checkResult(status, "Read backdrop");

        // A pyramid of bilinear half-size reductions integrates neighboring pixels
        // without reading back to the CPU. Interpolate the final level on the contour.

        UINT       u = w, v = h;
        const auto resample = [&](D2D1_SIZE_U next) {
            u = next.width;
            v = next.height;
            ComPtr<ID2D1BitmapRenderTarget> level;
            const auto                      logical = D2D1::SizeF(float(u), float(v));
            checkResult(target->CreateCompatibleRenderTarget(&logical,
                                                             &next,
                                                             nullptr,
                                                             D2D1_COMPATIBLE_RENDER_TARGET_OPTIONS_NONE,
                                                             level.GetAddressOf()),
                        "Blur level");
            level->BeginDraw();
            level->Clear(D2D1::ColorF(0u, 0.f));
            level->DrawBitmap(sample.Get(), D2D1::RectF(0, 0, float(u), float(v)));
            checkResult(level->EndDraw(), "Reduce backdrop");
            sample.Reset();
            checkResult(level->GetBitmap(sample.GetAddressOf()), "Read blur level");
        };

        std::vector<D2D1_SIZE_U> levels;
        for (float step = spread * dx; step > 1 && (u > 1 || v > 1); step *= 0.5f)
        {
            const float factor = (std::min)(2.f, step);
            const auto  next   = D2D1::SizeU((std::max)(1u, UINT(std::round(u / factor))),
                                             (std::max)(1u, UINT(std::round(v / factor))));
            if (next.width == u && next.height == v)
            {
                break;
            }

            levels.push_back(D2D1::SizeU(u, v));
            resample(next);
        }

        // Reconstruct progressively to avoid visible blocks around high-contrast edges.
        while (levels.size() > 1)
        {
            resample(levels.back());
            levels.pop_back();
        }

        ComPtr<ID2D1BitmapBrush> brush;
        checkResult(target->CreateBitmapBrush(sample.Get(), brush.GetAddressOf()), "Backdrop brush");
        const auto inverse = t.inverted();
        const auto map     = D2D1::Matrix3x2F::Scale(w / (u * dx), h / (v * dy))
                           * D2D1::Matrix3x2F::Translation(src.left / dx, src.top / dy)
                           * D2D1::Matrix3x2F(inverse.a, inverse.b, inverse.c, inverse.d, inverse.x, inverse.y);
        brush->SetTransform(map);
        return brush;
    }
} // namespace detail
} // namespace qotik
