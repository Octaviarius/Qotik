#pragma once
#include "Surface.h"

#include <qotik/gui/Window.h>

namespace qotik
{
struct Window::Private
{
    explicit Private(Window& window)
        : owner(window)
    {
    }

    static LRESULT CALLBACK procedure(HWND handle, UINT message, WPARAM key, LPARAM data) noexcept;
    LRESULT                 dispatch(UINT message, WPARAM key, LPARAM data);
    detail::Surface         surface;
    Window&                 owner;
    bool                    painting = false;
    HWND                    handle   = nullptr;
};
} // namespace qotik
