#include "Contours.h"
#include "Shadow.h"
#include "Surface.h"

#include <algorithm>
#include <climits>
#include <cmath>
#include <dwrite.h>
#include <qotik/gui/Image.h>
#include <qotik/gui/ImageBrush.h>
#include <wincodec.h>

namespace qotik
{
namespace
{
    // Keep the native mapping alive only while the backing pixels are in use.
    // WIC may expose padded rows even when the requested region is narrow.
    struct BitmapPixels
    {
        detail::ComPtr<IWICBitmapLock> mapping;
        BYTE*                          data   = nullptr;
        UINT                           stride = 0;

        bool map(IWICBitmap* bitmap, Rect area, DWORD access) noexcept
        {
            const WICRect r {area.x(), area.y(), area.width(), area.height()};
            UINT          bytes = 0;
            return !area.isEmpty() && SUCCEEDED(bitmap->Lock(&r, access, mapping.GetAddressOf()))
                && SUCCEEDED(mapping->GetStride(&stride)) && SUCCEEDED(mapping->GetDataPointer(&bytes, &data))
                && !(stride % 4) && !(reinterpret_cast<std::uintptr_t>(data) % alignof(std::uint32_t))
                && std::uint64_t(stride) * (r.Height - 1) + std::uint64_t(r.Width) * 4 <= bytes;
        }

        std::uint32_t* row(int y) const noexcept
        {
            return reinterpret_cast<std::uint32_t*>(data + y * stride);
        }

        void fill(Size size, Color color) const noexcept
        {
            const auto word = (std::uint32_t(color.alpha()) << 24) | color.rgb();
            for (int y = 0; y < size.height(); ++y)
            {
                std::fill_n(row(y), size.width(), word);
            }
        }
    };

    struct Apartment
    {
        Apartment()
        {
            detail::application();
            result = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
            if (result != RPC_E_CHANGED_MODE)
            {
                detail::checkResult(result, "CoInitializeEx");
            }
        }

        ~Apartment()
        {
            if (SUCCEEDED(result))
            {
                CoUninitialize();
            }
        }

        HRESULT result;
    };
} // namespace

namespace detail
{
    // A token identifies one revision without retaining the source image.
    // Every target owns its bitmaps and may be discarded independently.
    struct ImageRevision
    {
    };

    // Reuse the exact native pixels, including alpha and glyph antialiasing.
    struct Patch
    {
        Rect                       region;
        Color                      background = Color::Transparent;
        bool                       ready      = false;
        bool                       rejected   = false;
        std::vector<std::uint32_t> pixels;
    };

    struct UploadCache
    {
        struct Entry
        {
            std::shared_ptr<ImageRevision> revision;
            ComPtr<ID2D1Bitmap>            bitmap;
            int                            pixels;
        };

        // Store native results only for repeated, fully visible software
        // blits. Direct2D still defines filtering and alpha rounding.
        struct Scale : Patch
        {
            std::weak_ptr<ImageRevision> source;
            bool                         hasBackground = false;
        };

        std::vector<Entry> entries;
        int                pixels = 0;
        std::vector<Scale> scales;
        int                scaledPixels = 0;

        // Repeated sizes may borrow unused upload space. Native uploads
        // keep priority, with at most 5 MiB of combined pixel data.
        void trim(int extra = 0)
        {
            constexpr int budget = 5 * 1024 * 1024 / 4;
            while (!scales.empty() && (pixels + scaledPixels + extra > budget || scales.size() > 32))
            {
                scaledPixels -= int(scales.front().pixels.size());
                scales.erase(scales.begin());
            }
        }
    };
} // namespace detail

struct Image::Private final : detail::Surface
{
    std::shared_ptr<detail::ImageRevision> revision;
    Apartment                              apartment;
    detail::ComPtr<IWICImagingFactory>     factory;
    detail::ComPtr<IWICBitmap>             bitmap;
    Size                                   extent;
    detail::ComPtr<ID2D1RenderTarget>      canvas;
    Size                                   size() const override
    {
        return extent;
    }

    void check() const
    {
        if (target)
        {
            throw std::logic_error("Cannot read an active paint target");
        }

        detail::checkResult(result, "Image EndDraw");
    }

    detail::ComPtr<ID2D1Bitmap> uploaded(detail::Surface& destination, bool fresh = false)
    {
        // Bound native uploads to 4 MiB per render target.
        constexpr std::size_t capacity  = 8;
        constexpr int         maxPixels = 4 * 1024 * 1024 / 4;
        const bool            cacheable = extent.height() > 0 && extent.width() <= maxPixels / extent.height();
        if (cacheable && destination.uploads)
        {
            detail::UploadCache::Entry* spare = nullptr;
            for (auto& entry : destination.uploads->entries)
            {
                if (entry.revision == revision)
                {
                    return entry.bitmap;
                }

                if (fresh && entry.revision.use_count() == 1)
                {
                    const auto size = entry.bitmap->GetPixelSize();
                    if (size.width == UINT(extent.width()) && size.height == UINT(extent.height()))
                    {
                        spare = &entry;
                    }
                }
            }

            // A new software paint session has no queued reads of an
            // expired upload. Keep the native allocation and refresh all rows.
            if (spare)
            {
                BitmapPixels pixels;
                if (pixels.map(bitmap.Get(), Rect({}, extent), WICBitmapLockRead)
                    && SUCCEEDED(spare->bitmap->CopyFromMemory(nullptr, pixels.data, pixels.stride)))
                {
                    if (!revision)
                    {
                        revision = std::make_shared<detail::ImageRevision>();
                    }

                    spare->revision = revision;
                    return spare->bitmap;
                }
            }
        }

        detail::ComPtr<ID2D1Bitmap> result;
        detail::checkResult(destination.target->CreateBitmapFromWicBitmap(bitmap.Get(), nullptr, result.GetAddressOf()),
                            "Upload image");
        if (!cacheable)
        {
            return result;
        }

        if (!revision)
        {
            revision = std::make_shared<detail::ImageRevision>();
        }

        if (!destination.uploads)
        {
            destination.uploads = std::make_shared<detail::UploadCache>();
        }

        auto&     cache  = *destination.uploads;
        const int pixels = extent.width() * extent.height();
        // Expired source revisions cannot be used by any subsequent draw.
        for (auto it = cache.entries.begin(); it != cache.entries.end();)
        {
            if (it->revision.use_count() == 1)
            {
                cache.pixels -= it->pixels;
                it            = cache.entries.erase(it);
            }
            else
            {
                ++it;
            }
        }

        while (cache.entries.size() >= capacity || cache.pixels > maxPixels - pixels)
        {
            cache.pixels -= cache.entries.front().pixels;
            cache.entries.erase(cache.entries.begin());
        }

        cache.entries.push_back({revision, result, pixels});
        cache.pixels += pixels;
        cache.trim();
        return result;
    }

    using Scale = detail::UploadCache::Scale;

    struct Caption : detail::Patch
    {
        detail::ComPtr<IDWriteTextLayout> layout;
        PointF                            origin;
        PointF                            translation;
        Color                             ink;
    };

    std::unique_ptr<Caption> caption;
    bool                     captureCaption = false;
    Color                    patchColor     = Color::Transparent;

    bool opaque() const
    {
        BitmapPixels pixels;
        if (!pixels.map(bitmap.Get(), Rect({}, extent), WICBitmapLockRead))
        {
            return false;
        }

        for (int y = 0; y < extent.height(); ++y)
        {
            const auto* row = pixels.row(y);
            for (int x = 0; x < extent.width(); ++x)
            {
                if ((row[x] >> 24) != 255)
                {
                    return false;
                }
            }
        }

        return true;
    }

    void captureImage() noexcept override
    {
        // A native command after the selected draw cancels capture.
        // Trimming uploads may move the last scale before EndDraw.
        detail::Patch& patch = captureCaption ? static_cast<detail::Patch&>(*caption) :
                                                static_cast<detail::Patch&>(uploads->scales.back());
        const auto&    r     = patch.region;
        const WICRect  area {r.x(), r.y(), r.width(), r.height()};
        patch.ready    = SUCCEEDED(bitmap->CopyPixels(&area,
                                                      UINT(r.width() * 4),
                                                      UINT(patch.pixels.size() * 4),
                                                      reinterpret_cast<BYTE*>(patch.pixels.data())));
        patch.rejected = !patch.ready;
    }

    bool reuse(const Private& source, RectF dest, bool& remember)
    {
        const auto& t = state.transform;
        if (drawing || state.clip != RectF(damage) || !uploads || !source.revision || t.a != 1 || t.d != 1 || t.b != 0
            || t.c != 0 || t.x != 0 || t.y != 0 || dest.intersected(RectF(damage)) != dest
            || dest.size() == SizeF(source.extent) || dest.width() * dest.height() > 262144
            || std::floor(dest.x()) != dest.x() || std::floor(dest.y()) != dest.y()
            || std::floor(dest.width()) != dest.width() || std::floor(dest.height()) != dest.height())
        {
            return false;
        }

        const Rect area(int(dest.x()), int(dest.y()), int(dest.width()), int(dest.height()));
        auto&      sizes = uploads->scales;
        const auto match = std::find_if(sizes.begin(), sizes.end(), [&](const Scale& item) {
            return item.region == area && item.hasBackground == pending
                && (!pending || item.background == backgroundColor) && item.source.lock() == source.revision;
        });

        if (match == sizes.end())
        {
            Scale item;
            item.source        = source.revision;
            item.region        = area;
            item.hasBackground = pending;
            item.background    = backgroundColor;
            sizes.push_back(std::move(item));
            uploads->trim();
            return false;
        }

        auto& s = *match;
        if (s.rejected)
        {
            return false;
        }

        if (s.ready)
        {
            if (writePixels(pending ? &backgroundColor : nullptr, &s))
            {
                pending = false;
                base    = Color::Transparent;
                return true;
            }

            return false;
        }

        // A mixed-alpha image can be replayed only over its original uniform
        // background. Prior destination pixels are otherwise unconstrained.
        if (s.pixels.empty() && !pending && !source.opaque())
        {
            s.rejected = true;
            return false;
        }

        // Only the last draw can be captured at EndDraw. A later native
        // command cancels capture, including any replacement upload.
        if (match != sizes.end() - 1)
        {
            std::swap(*match, sizes.back());
        }

        if (sizes.back().pixels.empty())
        {
            const int count = area.width() * area.height();
            uploads->trim(count);
            sizes.back().pixels.resize(count);
            uploads->scaledPixels += count;
        }

        captureCaption = false;
        remember       = true;
        return false;
    }

    bool writeBackground(Color color) noexcept override
    {
        return writePixels(&color, nullptr);
    }

    bool writeRectangle(RectF rect, Color color) noexcept override
    {
        // A NaN would select the damage edge during intersection and
        // turn an invalid rectangle into a valid, potentially full row.
        if (!std::isfinite(rect.left()) || !std::isfinite(rect.top()) || !std::isfinite(rect.right())
            || !std::isfinite(rect.bottom()))
        {
            return false;
        }

        const auto& t = state.transform;
        if (t.x != 0 || t.y != 0)
        {
            if (!std::isfinite(t.x) || !std::isfinite(t.y) || std::floor(t.x) != t.x || std::floor(t.y) != t.y)
            {
                return false;
            }

            rect.translate(t.x, t.y);
        }

        const auto r = rect.intersected(state.clip);
        if (r.isEmpty() || r.left() != std::floor(r.left()) || r.top() != std::floor(r.top())
            || r.right() != std::floor(r.right()) || r.bottom() != std::floor(r.bottom()))
        {
            return false;
        }

        if (pending && !writeBackground(backgroundColor))
        {
            return false;
        }

        const Rect   patch(int(r.x()), int(r.y()), int(r.width()), int(r.height()));
        BitmapPixels pixels;
        if (!pixels.map(bitmap.Get(), patch, WICBitmapLockWrite))
        {
            return false;
        }

        pixels.fill(patch.size(), color);
        patchColor = r == state.clip && r != RectF(damage) ? color : Color::Transparent;
        return true;
    }

    bool reuseText(PointF origin, IDWriteTextLayout* layout, Color foreground, bool& remember) override
    {
        const auto& clip = state.clip;
        const auto& t    = state.transform;
        if (!patchColor.alpha() || pending || t.a != 1 || t.d != 1 || t.b != 0 || t.c != 0 || !std::isfinite(t.x)
            || !std::isfinite(t.y) || std::floor(t.x) != t.x || std::floor(t.y) != t.y
            || clip.width() * clip.height() > 16384)
        {
            return false;
        }

        // Cache only one repeated short run over a uniform opaque clip.
        // The immutable layout captures text, dimensions, font and alignment.
        if (!caption)
        {
            caption.reset(new Caption);
        }

        const Rect region(int(clip.x()), int(clip.y()), int(clip.width()), int(clip.height()));
        auto&      item = *caption;
        if (item.layout.Get() != layout || item.origin != origin || item.region != region
            || item.translation != PointF(t.x, t.y) || item.background != patchColor || item.ink != foreground)
        {
            item.layout      = layout;
            item.origin      = origin;
            item.translation = {t.x, t.y};
            item.region      = region;
            item.background  = patchColor;
            item.ink         = foreground;
            item.ready = item.rejected = false;
            return false;
        }

        if (item.ready)
        {
            patchColor = Color::Transparent;
            return writePixels(nullptr, &item);
        }

        if (item.rejected)
        {
            return false;
        }

        item.pixels.resize(std::size_t(region.width()) * region.height());
        captureCaption = true;
        remember       = true;
        return false;
    }

    bool writePixels(const Color* color, const detail::Patch* image) noexcept
    {
        // This surface owns a 32-bit premultiplied BGRA bitmap. Only opaque
        // colors and transparent black can be stored without conversion.
        BitmapPixels pixels;
        const auto   region = image ? image->region : Rect();
        const auto   area   = color ? damage : region;
        if (!pixels.map(bitmap.Get(), area, WICBitmapLockWrite))
        {
            return false;
        }

        if (color && region != damage)
        {
            pixels.fill(extent, *color);
        }

        if (image)
        {
            auto* src = image->pixels.data();
            for (int y = region.top(); y < region.bottom(); ++y)
            {
                auto* row = pixels.row(y - area.top());
                std::copy_n(src, region.width(), row + (region.left() - area.left()));
                src += region.width();
            }
        }

        return true;
    }

    ID2D1RenderTarget* prepare() override
    {
        check();
        patchColor = Color::Transparent;
        revision.reset();
        if (!canvas)
        {
            auto props = D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_SOFTWARE,
                                                      D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,
                                                                        D2D1_ALPHA_MODE_PREMULTIPLIED),
                                                      96,
                                                      96);
            detail::checkResult(detail::factory()->CreateWicBitmapRenderTarget(bitmap.Get(),
                                                                               props,
                                                                               canvas.GetAddressOf()),
                                "Image target");
        }

        damage = Rect({}, extent);
        return canvas.Get();
    }

    Private()
    {
        softwareImage = true;
        detail::checkResult(CoCreateInstance(CLSID_WICImagingFactory,
                                             nullptr,
                                             CLSCTX_INPROC_SERVER,
                                             IID_PPV_ARGS(factory.GetAddressOf())),
                            "WIC factory");
    }
};

PaintTarget::PaintTarget(Image& image) noexcept
    : d(image.d.get())
{
}

Image::Image(Size extent)
    : d(new Private)
{
    if (extent.isEmpty())
    {
        throw std::invalid_argument("Empty image");
    }

    d->extent = extent;
    detail::checkResult(d->factory->CreateBitmap(extent.width(),
                                                 extent.height(),
                                                 GUID_WICPixelFormat32bppPBGRA,
                                                 WICBitmapCacheOnLoad,
                                                 d->bitmap.GetAddressOf()),
                        "Create bitmap");
    {
        Painter painter(*this);
        painter.clear(Color::Transparent);
    }

    d->check();
}

Image::Image(const std::string& path)
    : d(new Private)
{
    detail::ComPtr<IWICBitmapDecoder>     decoder;
    detail::ComPtr<IWICBitmapFrameDecode> frame;
    detail::ComPtr<IWICFormatConverter>   convert;
    detail::checkResult(d->factory->CreateDecoderFromFilename(detail::wide(path).c_str(),
                                                              nullptr,
                                                              GENERIC_READ,
                                                              WICDecodeMetadataCacheOnLoad,
                                                              decoder.GetAddressOf()),
                        "Decode image");
    detail::checkResult(decoder->GetFrame(0, frame.GetAddressOf()), "GetFrame");
    UINT w = 0, h = 0;
    detail::checkResult(frame->GetSize(&w, &h), "GetSize");
    if (w > INT_MAX || h > INT_MAX)
    {
        throw std::length_error("Image too large");
    }

    d->extent = {static_cast<int>(w), static_cast<int>(h)};
    detail::checkResult(d->factory->CreateFormatConverter(convert.GetAddressOf()), "CreateFormatConverter");
    detail::checkResult(convert->Initialize(frame.Get(),
                                            GUID_WICPixelFormat32bppPBGRA,
                                            WICBitmapDitherTypeNone,
                                            nullptr,
                                            0,
                                            WICBitmapPaletteTypeCustom),
                        "Convert pixels");
    detail::checkResult(d->factory->CreateBitmapFromSource(convert.Get(),
                                                           WICBitmapCacheOnLoad,
                                                           d->bitmap.GetAddressOf()),
                        "Copy image");
}

Image::~Image() = default;
Size Image::size() const noexcept
{
    return d->extent;
}

Color Image::pixel(Point point) const
{
    d->check();
    if (!Rect({}, size()).contains(point))
    {
        throw std::out_of_range("Image pixel");
    }

    WICRect r       = {point.x(), point.y(), 1, 1};
    BYTE    data[4] = {};
    detail::checkResult(d->bitmap->CopyPixels(&r, 4, 4, data), "CopyPixels");
    const unsigned alpha = data[3];
    if (!alpha)
    {
        return Color::Transparent;
    }

    const auto straight = [alpha](unsigned v) { return static_cast<BYTE>((v * 255 + alpha / 2) / alpha); };
    return {straight(data[2]), straight(data[1]), straight(data[0]), data[3]};
}

void Painter::drawImage(RectF dest, const Image& image)
{
    if (dest.isEmpty())
    {
        return;
    }

    image.d->check();
    bool remember = false;
    if (d->softwareImage && static_cast<Image::Private*>(d)->reuse(*image.d, dest, remember))
    {
        return;
    }

    const bool fresh = d->softwareImage && !d->drawing;
    d->recordWrite();
    const auto bitmap = image.d->uploaded(*d, fresh);
    d->target->DrawBitmap(bitmap.Get(), detail::bounds(dest));
    d->capture = remember;
}

detail::Mask detail::rasterMask(ID2D1Geometry* geometry, RectF area, float scale, Size size)
{
    Apartment                  apartment;
    ComPtr<IWICImagingFactory> wic;
    checkResult(CoCreateInstance(CLSID_WICImagingFactory,
                                 nullptr,
                                 CLSCTX_INPROC_SERVER,
                                 IID_PPV_ARGS(wic.GetAddressOf())),
                "Mask factory");
    ComPtr<IWICBitmap> bitmap;
    checkResult(wic->CreateBitmap(size.width(),
                                  size.height(),
                                  GUID_WICPixelFormat32bppPBGRA,
                                  WICBitmapCacheOnLoad,
                                  bitmap.GetAddressOf()),
                "Mask bitmap");
    ComPtr<ID2D1RenderTarget> canvas;
    const auto                props = D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_SOFTWARE,
                                                                   D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,
                                                                                     D2D1_ALPHA_MODE_PREMULTIPLIED),
                                                                   96,
                                                                   96);
    checkResult(factory()->CreateWicBitmapRenderTarget(bitmap.Get(), props, canvas.GetAddressOf()), "Mask target");
    ComPtr<ID2D1SolidColorBrush> brush;
    checkResult(canvas->CreateSolidColorBrush(D2D1::ColorF(D2D1::ColorF::White), brush.GetAddressOf()), "Mask brush");
    canvas->BeginDraw();
    canvas->Clear(D2D1::ColorF(0u, 0.f));
    canvas->SetTransform(D2D1::Matrix3x2F(scale, 0, 0, scale, -area.x() * scale, -area.y() * scale));
    canvas->FillGeometry(geometry, brush.Get());
    checkResult(canvas->EndDraw(), "Mask rasterization");

    Mask              mask(size.width() * size.height());
    std::vector<BYTE> data(4 * mask.size());
    checkResult(bitmap->CopyPixels(nullptr, 4 * size.width(), static_cast<UINT>(data.size()), data.data()),
                "Mask pixels");
    for (std::size_t i = 0; i < mask.size(); ++i)
    {
        mask[i] = data[i * 4 + 3];
    }

    return mask;
}

void Painter::fillPath(const PainterPath& path, const ImageBrush& brush)
{
    const auto r = path.bounds();
    if (r.isEmpty())
    {
        return;
    }

    const auto& image = brush.image;
    image.d->check();
    const auto  size = image.size();
    const float w = float(size.width()), h = float(size.height());
    const auto  s = brush.slices;
    if (brush.fit == ImageFit::NineSlice
        && (s.left() < 0 || s.right() < 0 || s.top() < 0 || s.bottom() < 0 || s.left() >= size.width() - s.right()
            || s.top() >= size.height() - s.bottom()))
    {
        throw std::invalid_argument("Invalid image slices");
    }

    d->recordWrite();
    const auto bitmap   = image.d->uploaded(*d);
    auto*      geometry = detail::PathGeometry::get(path);
    if (brush.fit == ImageFit::Tile)
    {
        detail::ComPtr<ID2D1BitmapBrush> pattern;
        const auto props = D2D1::BitmapBrushProperties(D2D1_EXTEND_MODE_WRAP, D2D1_EXTEND_MODE_WRAP);
        detail::checkResult(d->target->CreateBitmapBrush(bitmap.Get(), props, pattern.GetAddressOf()), "Tile brush");
        pattern->SetTransform(D2D1::Matrix3x2F::Translation(r.x(), r.y()));
        d->target->FillGeometry(geometry, pattern.Get());
        return;
    }

    detail::ComPtr<ID2D1Layer> layer;
    detail::checkResult(d->target->CreateLayer(nullptr, layer.GetAddressOf()), "Image mask");
    d->target->PushLayer(D2D1::LayerParameters(detail::bounds(r), geometry), layer.Get());
    if (brush.fit == ImageFit::NineSlice)
    {
        // Reduce opposite margins proportionally if the destination cannot hold both corners.
        const float x   = (std::min)(1.f, r.width() / (std::max)(1, s.left() + s.right()));
        const float y   = (std::min)(1.f, r.height() / (std::max)(1, s.top() + s.bottom()));
        const float u[] = {0, float(s.left()), w - s.right(), w}, v[] = {0, float(s.top()), h - s.bottom(), h};
        const float dx[] = {r.left(), r.left() + x * s.left(), r.right() - x * s.right(), r.right()};
        const float dy[] = {r.top(), r.top() + y * s.top(), r.bottom() - y * s.bottom(), r.bottom()};
        for (int j = 0; j < 3; ++j)
        {
            for (int i = 0; i < 3; ++i)
            {
                if (dx[i] >= dx[i + 1] || dy[j] >= dy[j + 1])
                {
                    continue;
                }

                const auto source = D2D1::RectF(u[i], v[j], u[i + 1], v[j + 1]);
                const auto dest   = D2D1::RectF(dx[i], dy[j], dx[i + 1], dy[j + 1]);
                d->target->DrawBitmap(bitmap.Get(), dest, 1, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR, source);
            }
        }
    }
    else
    {
        const float x = r.width() / w, y = r.height() / h;
        const float scale = brush.fit == ImageFit::Contain ? (std::min)(x, y) :
                            brush.fit == ImageFit::Cover   ? (std::max)(x, y) :
                                                             1.f;
        const auto  clamp = [](float f) { return (std::min)(1.f, (std::max)(0.f, f)); };
        const RectF dest  = brush.fit == ImageFit::Stretch ?
                                r :
                                RectF(r.x() + (r.width() - w * scale) * clamp(brush.anchor.x()),
                                      r.y() + (r.height() - h * scale) * clamp(brush.anchor.y()),
                                      w * scale,
                                      h * scale);
        d->target->DrawBitmap(bitmap.Get(), detail::bounds(dest));
    }

    d->target->PopLayer();
}

void Painter::drawIcon(RectF rect, const Icon& icon, IconMode mode)
{
    float x, y;
    d->target->GetDpi(&x, &y);
    const auto  t     = transform();
    const float scale = (std::max)(std::hypot(t.a * x, t.b * y), std::hypot(t.c * x, t.d * y)) / 96;
    const auto* image = icon.image(rect.size(), scale, mode);
    if (!image)
    {
        return;
    }

    const auto  size  = image->size();
    const auto  ratio = (std::min)(rect.width() / size.width(), rect.height() / size.height());
    const float w = size.width() * ratio, h = size.height() * ratio;
    drawImage({rect.x() + (rect.width() - w) / 2, rect.y() + (rect.height() - h) / 2, w, h}, *image);
}
} // namespace qotik
