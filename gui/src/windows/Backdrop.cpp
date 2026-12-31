#include "Surface.h"

#include <algorithm>
#include <cmath>

namespace qotik
{
namespace detail
{
    struct BlurBuffers
    {
        struct Level
        {
            D2D1_SIZE_U                     size;
            ComPtr<ID2D1BitmapRenderTarget> canvas;
        };

        std::vector<Level> levels;
        std::size_t        next = 0;

        ComPtr<ID2D1BitmapRenderTarget> acquire(ID2D1RenderTarget* target, D2D1_SIZE_U size)
        {
            // Keep at most 2 MiB of BGRA pixels per surface. Larger levels are transient.
            constexpr std::size_t capacity  = 16;
            constexpr UINT        maxPixels = 2 * 1024 * 1024 / (4 * capacity);
            const bool            retain    = size.width <= maxPixels / size.height;
            if (retain)
            {
                for (const auto& level : levels)
                {
                    if (level.size.width == size.width && level.size.height == size.height)
                    {
                        return level.canvas;
                    }
                }
            }

            ComPtr<ID2D1BitmapRenderTarget> canvas;
            const auto                      logical = D2D1::SizeF(float(size.width), float(size.height));
            checkResult(target->CreateCompatibleRenderTarget(&logical,
                                                             &size,
                                                             nullptr,
                                                             D2D1_COMPATIBLE_RENDER_TARGET_OPTIONS_NONE,
                                                             canvas.GetAddressOf()),
                        "Blur level");
            if (retain)
            {
                if (levels.size() < capacity)
                {
                    levels.push_back({size, canvas});
                }
                else
                {
                    levels[next] = {size, canvas};
                    next         = (next + 1) % capacity;
                }
            }

            return canvas;
        }
    };

    ComPtr<ID2D1BitmapBrush> Surface::background(RectF area, float blur)
    {
        if (state.masks || area.isEmpty() || !std::isfinite(blur))
        {
            return {};
        }

        const auto& t      = state.transform;
        const auto  mapped = t.mapRect(area);

        const float spread = blur * (std::max)(std::hypot(t.a, t.b), std::hypot(t.c, t.d));
        const Rect  client({}, size());
        const auto  region = mapped.adjusted(-spread, -spread, spread, spread).intersected(RectF(client));
        if (region.isEmpty())
        {
            return {};
        }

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

        // Include every physical pixel actually sampled, even at fractional DPI.
        const int  x          = static_cast<int>(std::floor(src.left / dx));
        const int  y          = static_cast<int>(std::floor(src.top / dy));
        const auto sampleArea = client.intersected(
            {x, y, int(std::ceil(src.right / dx)) - x, int(std::ceil(src.bottom / dy)) - y});
        if (sampleArea.intersected(damage).isEmpty())
        {
            return {};
        }

        recordBackdrop(sampleArea);

        const UINT          w = src.right - src.left, h = src.bottom - src.top;
        ComPtr<ID2D1Bitmap> sample;
        const auto          props = D2D1::BitmapProperties(target->GetPixelFormat(), 96, 96);
        checkResult(target->CreateBitmap(D2D1::SizeU(w, h), nullptr, 0, props, sample.GetAddressOf()),
                    "Backdrop buffer");
        // CopyFromRenderTarget requires a bare target. With no masks, the
        // native stack holds the root clip and each scope that narrowed it.
        for (const auto& saved : stack)
        {
            if (saved.extraClip)
            {
                target->PopAxisAlignedClip();
            }
        }

        if (state.extraClip)
        {
            target->PopAxisAlignedClip();
        }

        target->PopAxisAlignedClip();
        const auto at     = D2D1::Point2U();
        const auto status = sample->CopyFromRenderTarget(&at, target, &src);

        target->SetTransform(D2D1::Matrix3x2F::Identity());
        for (std::size_t i = 0; i < stack.size(); ++i)
        {
            if (!i || stack[i].extraClip)
            {
                target->PushAxisAlignedClip(bounds(stack[i].clip), D2D1_ANTIALIAS_MODE_ALIASED);
            }
        }

        if (stack.empty() || state.extraClip)
        {
            target->PushAxisAlignedClip(bounds(state.clip), D2D1_ANTIALIAS_MODE_ALIASED);
        }

        applyTransform();

        checkResult(status, "Read backdrop");

        // A pyramid of bilinear half-size reductions integrates neighboring pixels
        // without reading back to the CPU. Interpolate the final level on the contour.

        UINT       u = w, v = h;
        const auto resample = [&](D2D1_SIZE_U next) {
            u = next.width;
            v = next.height;
            if (!blurBuffers)
            {
                blurBuffers = std::make_shared<BlurBuffers>();
            }

            // Adjacent levels always have distinct dimensions. Repaint the full
            // destination on every pass, including the return up the pyramid.
            const auto level = blurBuffers->acquire(target, next);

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
