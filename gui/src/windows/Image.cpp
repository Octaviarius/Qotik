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

struct Image::Private
{
    Apartment                          apartment;
    detail::ComPtr<IWICImagingFactory> factory;
    detail::ComPtr<IWICBitmap>         bitmap;
    Size                               extent;
    Private()
    {
        detail::checkResult(CoCreateInstance(CLSID_WICImagingFactory,
                                             nullptr,
                                             CLSCTX_INPROC_SERVER,
                                             IID_PPV_ARGS(factory.GetAddressOf())),
                            "WIC factory");
    }
};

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

    detail::ComPtr<ID2D1Bitmap> bitmap;
    detail::checkResult(d->target->CreateBitmapFromWicBitmap(image.d->bitmap.Get(), nullptr, bitmap.GetAddressOf()),
                        "Upload image");
    d->target->DrawBitmap(bitmap.Get(), detail::bounds(dest));
}
} // namespace qotik
