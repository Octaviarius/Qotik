#pragma once
#include "BackdropRegions.h"
#include "Surface.h"

#include <qotik/gui/Window.h>

namespace qotik
{
struct Window::Private final : detail::Surface
{
    explicit Private(Window& window)
        : owner(window)
    {
    }

    static LRESULT CALLBACK procedure(HWND handle, UINT message, WPARAM key, LPARAM data) noexcept;
    LRESULT                 dispatch(UINT message, WPARAM key, LPARAM data);

    Size               size() const override;
    ID2D1RenderTarget* prepare() override;
    void               recordBackdrop(Rect sample) override;
    void               checkFrame();
    void               releaseTarget() noexcept;

    detail::BackdropRegions               backdrops;
    detail::ComPtr<ID2D1HwndRenderTarget> windowTarget;
    Window&                               owner;
    bool                                  painting  = false;
    bool                                  capturing = false;

    wchar_t highSurrogate = 0;

    UINT dpi = 96;

    Cursor  shape   = Cursor::Arrow;
    HCURSOR pointer = nullptr;

    Private* modalOwner = nullptr;
    Private* modalChild = nullptr;
    void     detachModal() noexcept;

    HWND handle = nullptr;
};
} // namespace qotik
