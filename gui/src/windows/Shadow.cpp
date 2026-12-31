#include "Shadow.h"

#include "Contours.h"

#include <algorithm>
#include <cmath>

namespace qotik
{
namespace detail
{
    struct ShadowCache
    {
        struct Entry
        {
            PainterPath         path;
            Shadow              shadow;
            float               scale;
            RectF               area;
            ComPtr<ID2D1Bitmap> bitmap;
        };

        std::vector<Entry> entries;
        std::size_t        pixels = 0;
    };

    namespace
    {
        // A sliding sum over rows with transposed output makes the second pass vertical.
        void smooth(const Mask& input, Mask& output, int width, int height, int radius)
        {
            const int diameter = 2 * radius + 1;
            for (int y = 0; y < height; ++y)
            {
                const auto* row = input.data() + y * width;
                int         sum = 0;
                for (int i = 0; i < radius && i < width; ++i)
                {
                    sum += row[i];
                }

                for (int x = 0; x < width; ++x)
                {
                    if (x + radius < width)
                    {
                        sum += row[x + radius];
                    }

                    if (x > radius)
                    {
                        sum -= row[x - radius - 1];
                    }

                    output[x * height + y] = static_cast<unsigned char>((sum + radius) / diameter);
                }
            }
        }

        ComPtr<ID2D1Geometry> silhouette(ID2D1Geometry* base, const Shadow& shadow)
        {
            const auto shape = offset(base, shadow.inset ? -shadow.spread : shadow.spread);
            if (shadow.offset == PointF())
            {
                return shape;
            }

            ComPtr<ID2D1TransformedGeometry> copy;
            const auto                       map = D2D1::Matrix3x2F::Translation(shadow.offset.x(), shadow.offset.y());
            checkResult(factory()->CreateTransformedGeometry(shape.Get(), map, copy.GetAddressOf()), "Shadow offset");
            return copy;
        }
    } // namespace

    void drawShadow(Surface& surface, const PainterPath& path, const Shadow& shadow)
    {
        if (!shadow.color.alpha())
        {
            return;
        }

        auto* base   = PathGeometry::get(path);
        auto* target = surface.target;
        if (!(shadow.blur > 0))
        {
            const auto shifted = silhouette(base, shadow);
            const auto shape   = combine(shadow.inset ? base : shifted.Get(),
                                         shadow.inset ? shifted.Get() : base,
                                         D2D1_COMBINE_MODE_EXCLUDE);
            target->FillGeometry(shape.Get(), surface.ink(shadow.color));
            return;
        }

        float dpiX, dpiY;
        target->GetDpi(&dpiX, &dpiY);
        const auto& t     = surface.state.transform;
        const float scale = (std::max)({1.f, std::hypot(t.a, t.b) * dpiX / 96, std::hypot(t.c, t.d) * dpiY / 96});
        if (!surface.shadows)
        {
            surface.shadows = std::make_shared<ShadowCache>();
        }

        auto& cache = *surface.shadows;
        for (const auto& entry : cache.entries)
        {
            const auto& key = entry.shadow;
            if (entry.scale == scale && key.offset == shadow.offset && key.color == shadow.color
                && key.inset == shadow.inset && key.blur == shadow.blur && key.spread == shadow.spread
                && PathGeometry::equal(entry.path, path))
            {
                target->DrawBitmap(entry.bitmap.Get(), bounds(entry.area));
                return;
            }
        }

        const auto original = path.bounds();
        if (original.isEmpty())
        {
            return;
        }

        const float pad  = shadow.blur + (std::max)(0.f, shadow.inset ? -shadow.spread : shadow.spread);
        auto        area = original.adjusted(-pad, -pad, pad, pad);
        area.translate(shadow.offset.x(), shadow.offset.y());
        if (shadow.inset)
        {
            area = area.united(original);
        }

        const float w = std::ceil(area.width() * scale), h = std::ceil(area.height() * scale);
        if (!(w >= 1 && h >= 1 && w * h <= 16777216 && w <= target->GetMaximumBitmapSize()
              && h <= target->GetMaximumBitmapSize()))
        {
            throw std::length_error("Shadow mask exceeds target limits");
        }

        const Size size(static_cast<int>(w), static_cast<int>(h));
        area               = RectF(area.topLeft(), {w / scale, h / scale});
        const auto shifted = silhouette(base, shadow);
        auto       mask    = rasterMask(shifted.Get(), area, scale, size);
        Mask       tmp(mask.size());
        const int  extent = static_cast<int>(std::floor(shadow.blur * scale));
        for (int pass = 0; pass < 3; ++pass)
        {
            const int radius = (extent + pass) / 3;
            if (radius)
            {
                smooth(mask, tmp, size.width(), size.height(), radius);
                smooth(tmp, mask, size.height(), size.width(), radius);
            }
        }

        const auto        clip  = rasterMask(base, area, scale, size);
        const auto        color = shadow.color;
        std::vector<BYTE> pixels(4 * mask.size());
        for (std::size_t i = 0; i < mask.size(); ++i)
        {
            const unsigned coverage = shadow.inset ? (255 - mask[i]) * clip[i] : mask[i] * (255 - clip[i]);
            const auto     alpha    = (coverage * color.alpha() + 32512) / 65025;
            pixels[4 * i]           = static_cast<BYTE>((color.blue() * alpha + 127) / 255);
            pixels[4 * i + 1]       = static_cast<BYTE>((color.green() * alpha + 127) / 255);
            pixels[4 * i + 2]       = static_cast<BYTE>((color.red() * alpha + 127) / 255);
            pixels[4 * i + 3]       = static_cast<BYTE>(alpha);
        }

        ComPtr<ID2D1Bitmap> bitmap;
        const auto          props = D2D1::BitmapProperties(
            D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));
        checkResult(target->CreateBitmap(D2D1::SizeU(size.width(), size.height()),
                                         pixels.data(),
                                         4 * size.width(),
                                         props,
                                         bitmap.GetAddressOf()),
                    "Shadow bitmap");
        target->DrawBitmap(bitmap.Get(), bounds(area));

        constexpr std::size_t limit = 2 * 1024 * 1024;
        if (mask.size() <= limit)
        {
            while (cache.entries.size() >= 32 || cache.pixels + mask.size() > limit)
            {
                const auto old  = cache.entries.front().bitmap->GetPixelSize();
                cache.pixels   -= old.width * old.height;
                cache.entries.erase(cache.entries.begin());
            }

            cache.entries.push_back({path, shadow, scale, area, bitmap});
            cache.pixels += mask.size();
        }
    }
} // namespace detail
} // namespace qotik
