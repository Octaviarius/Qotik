#include "WindowState.h"

namespace qotik
{
namespace detail
{
    namespace
    {
        thread_local ComPtr<ID2D1Factory> drawingFactory;

        D2D1_COLOR_F nativeColor(Color c)
        {
            return D2D1::ColorF(c.rgb(), c.alpha() / 255.0f);
        }
    } // namespace

    ID2D1Factory* factory()
    {
        application();
        if (!drawingFactory)
        {
            checkResult(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, drawingFactory.GetAddressOf()),
                        "D2D1CreateFactory");
        }

        return drawingFactory.Get();
    }

    void releaseFactory() noexcept
    {
        drawingFactory.Reset();
    }

    void Surface::prepare(HWND window, Size size)
    {
        const auto pixels = D2D1::SizeU(size.width(), size.height());
        if (target)
        {
            const auto old = target->GetPixelSize();
            if (old.width != pixels.width || old.height != pixels.height)
            {
                const HRESULT resized = target->Resize(pixels);
                if (resized == D2DERR_RECREATE_TARGET)
                {
                    solid.Reset();
                    target.Reset();
                }
                else
                {
                    checkResult(resized, "Resize");
                }
            }
        }

        if (!target)
        {
            auto props = D2D1::RenderTargetProperties();
            props.dpiX = props.dpiY = 96;
            const auto flags        = D2D1_PRESENT_OPTIONS_RETAIN_CONTENTS | D2D1_PRESENT_OPTIONS_IMMEDIATELY;
            const auto windowProps  = D2D1::HwndRenderTargetProperties(window, pixels, flags);
            checkResult(factory()->CreateHwndRenderTarget(props, windowProps, target.GetAddressOf()),
                        "CreateHwndRenderTarget");
            if (damage != Rect(Point(), size))
            {
                InvalidateRect(window, nullptr, FALSE);
            }
        }

        if (!solid)
        {
            checkResult(target->CreateSolidColorBrush(nativeColor(Color::Black), solid.GetAddressOf()),
                        "CreateSolidColorBrush");
        }
    }

    void Surface::apply()
    {
        target->SetTransform(D2D1::Matrix3x2F::Identity());
        target->PushAxisAlignedClip(bounds(state.clip), D2D1_ANTIALIAS_MODE_ALIASED);
        target->SetTransform(D2D1::Matrix3x2F::Translation(state.origin.x(), state.origin.y()));
    }

    ID2D1Brush* Surface::ink(Color color)
    {
        solid->SetColor(nativeColor(color));
        return solid.Get();
    }

    void Surface::checkFrame(HWND window)
    {
        const HRESULT status = result;
        result               = S_OK;
        if (status == D2DERR_RECREATE_TARGET)
        {
            solid.Reset();
            target.Reset();
            InvalidateRect(window, nullptr, FALSE);
            return;
        }

        checkResult(status, "EndDraw");
    }
} // namespace detail

Painter::Painter(Window& window)
    : d(&window.d->surface)
{
    if (!isGuiThread() || !window.d->painting || d->active)
    {
        throw std::logic_error("Painter requires an exclusive window paint callback");
    }

    d->prepare(window.d->handle, window.size());
    d->state      = detail::DrawingState();
    d->state.clip = RectF(d->damage);
    d->target->BeginDraw();
    d->apply();
    d->active = true;
}

Painter::~Painter() noexcept
{
    d->target->PopAxisAlignedClip();
    d->result = d->target->EndDraw();
    d->stack.clear();
    d->active = false;
}

void Painter::clear(Color color)
{
    d->target->Clear(detail::nativeColor(color));
}

void Painter::save()
{
    d->stack.push_back(d->state);
}

void Painter::restore()
{
    if (d->stack.empty())
    {
        throw std::logic_error("No saved painter state");
    }

    d->target->PopAxisAlignedClip();
    d->state = d->stack.back();
    d->stack.pop_back();
    d->apply();
}

void Painter::setPen(Pen pen)
{
    d->state.pen = pen;
}

Pen Painter::pen() const
{
    return d->state.pen;
}

void Painter::setBrush(Brush brush)
{
    d->state.brush = brush;
}

Brush Painter::brush() const
{
    return d->state.brush;
}

void Painter::translate(float x, float y)
{
    d->state.origin = origin() + PointF(x, y);
    d->target->SetTransform(D2D1::Matrix3x2F::Translation(origin().x(), origin().y()));
}

PointF Painter::origin() const
{
    return d->state.origin;
}

void Painter::intersectClipRect(RectF area)
{
    area.translate(origin().x(), origin().y());
    d->state.clip = d->state.clip.intersected(area);
    d->target->PopAxisAlignedClip();
    d->apply();
}

RectF Painter::clipRect() const
{
    auto rect = d->state.clip;
    rect.translate(-origin().x(), -origin().y());
    return rect;
}

void Painter::fillRect(RectF rect, Color color)
{
    if (!rect.isEmpty())
    {
        d->target->FillRectangle(detail::bounds(rect), d->ink(color));
    }
}
} // namespace qotik
