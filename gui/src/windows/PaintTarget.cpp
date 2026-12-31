#include "WindowState.h"

#include <qotik/gui/PaintTarget.h>

namespace qotik
{
PaintTarget::PaintTarget(Window& window) noexcept
    : d(window.d.get())
{
}

Size PaintTarget::size() const
{
    return d->size();
}

Size Window::Private::size() const
{
    return owner.size();
}

ID2D1RenderTarget* Window::Private::prepare()
{
    if (!painting)
    {
        throw std::logic_error("Window painting requires a paint event");
    }

    const auto extent   = size();
    RECT       physical = {};
    detail::checkWin32(GetClientRect(handle, &physical), "GetClientRect");
    const auto pixels = D2D1::SizeU(physical.right, physical.bottom);
    if (windowTarget)
    {
        const auto old = windowTarget->GetPixelSize();
        if (old.width != pixels.width || old.height != pixels.height)
        {
            const HRESULT resized = windowTarget->Resize(pixels);
            if (resized == D2DERR_RECREATE_TARGET)
            {
                releaseTarget();
            }
            else
            {
                detail::checkResult(resized, "Resize");
            }
        }
    }

    if (!windowTarget)
    {
        auto props = D2D1::RenderTargetProperties();
        props.dpiX = props.dpiY = static_cast<float>(dpi);
        const auto flags        = D2D1_PRESENT_OPTIONS_RETAIN_CONTENTS | D2D1_PRESENT_OPTIONS_IMMEDIATELY;
        const auto windowProps  = D2D1::HwndRenderTargetProperties(handle, pixels, flags);
        detail::checkResult(detail::factory()->CreateHwndRenderTarget(props, windowProps, windowTarget.GetAddressOf()),
                            "CreateHwndRenderTarget");
        if (damage != Rect(Point(), extent))
        {
            InvalidateRect(handle, nullptr, FALSE);
        }
    }

    return windowTarget.Get();
}

void Window::Private::releaseTarget() noexcept
{
    blurBuffers.reset();
    gradients.reset();
    uploads.reset();
    shadows.reset();
    solid.Reset();
    windowTarget.Reset();
}

void Window::Private::checkFrame()
{
    const HRESULT status = result;
    result               = S_OK;
    if (status == D2DERR_RECREATE_TARGET)
    {
        releaseTarget();
        InvalidateRect(handle, nullptr, FALSE);
        return;
    }

    detail::checkResult(status, "EndDraw");
}
} // namespace qotik
