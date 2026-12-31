#include "Shadow.h"
#include "Surface.h"

#include <climits>
#include <qotik/gui/Image.h>
#include <wincodec.h>

namespace qotik
{
namespace
{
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

struct Image::Private final : detail::Surface
{
    Apartment                          apartment;
    detail::ComPtr<IWICImagingFactory> factory;
    detail::ComPtr<IWICBitmap>         bitmap;
    Size                               extent;
    detail::ComPtr<ID2D1RenderTarget>  canvas;
    Size                               size() const override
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

    ID2D1RenderTarget* prepare() override
    {
        check();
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
    detail::ComPtr<ID2D1Bitmap> bitmap;
    detail::checkResult(d->target->CreateBitmapFromWicBitmap(image.d->bitmap.Get(), nullptr, bitmap.GetAddressOf()),
                        "Upload image");
    d->target->DrawBitmap(bitmap.Get(), detail::bounds(dest));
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
} // namespace qotik
