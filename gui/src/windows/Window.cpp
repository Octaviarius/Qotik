#include "WindowState.h"

#include <exception>
#include <qotik/core/Application.h>

namespace qotik
{
namespace
{
    const wchar_t         className[] = L"Qotik.Window";
    thread_local unsigned visible     = 0;

    void registerClass(WNDPROC procedure)
    {
        WNDCLASSW wc     = {};
        wc.hInstance     = GetModuleHandleW(nullptr);
        wc.lpfnWndProc   = procedure;
        wc.hCursor       = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
        wc.lpszClassName = className;
        detail::checkWin32(RegisterClassW(&wc), "RegisterClassW");
    }
} // namespace

Window::Window()
    : d(new Private(*this))
{
    detail::application();
    static const bool registered = (registerClass(&Private::procedure), true);
    (void)registered;
    d->handle = CreateWindowExW(0,
                                className,
                                L"",
                                WS_OVERLAPPEDWINDOW,
                                CW_USEDEFAULT,
                                CW_USEDEFAULT,
                                640,
                                480,
                                nullptr,
                                nullptr,
                                GetModuleHandleW(nullptr),
                                nullptr);
    detail::checkWin32(d->handle != nullptr, "CreateWindowExW");
    SetWindowLongPtrW(d->handle, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(d.get()));
}

Window::~Window()
{
    if (isVisible())
    {
        --visible;
    }

    SetWindowLongPtrW(d->handle, GWLP_USERDATA, 0);
    DestroyWindow(d->handle);
}

LRESULT CALLBACK Window::Private::procedure(HWND handle, UINT message, WPARAM key, LPARAM data) noexcept
{
    auto* self = reinterpret_cast<Private*>(GetWindowLongPtrW(handle, GWLP_USERDATA));
    if (!self)
    {
        return DefWindowProcW(handle, message, key, data);
    }

    try
    {
        return self->dispatch(message, key, data);
    }
    catch (...)
    {
        // Never unwind through the native callback boundary.
        auto error = std::current_exception();
        try
        {
            detail::application().eventLoop().post([error] { std::rethrow_exception(error); });
        }
        catch (...)
        {
            detail::application().quit(1);
        }

        return 0;
    }
}

LRESULT Window::Private::dispatch(UINT message, WPARAM key, LPARAM data)
{
    if (message == WM_CLOSE)
    {
        owner.close();
        return 0;
    }

    return DefWindowProcW(handle, message, key, data);
}

void Window::setTitle(const std::string& text)
{
    detail::checkWin32(SetWindowTextW(d->handle, detail::wide(text).c_str()), "SetWindowTextW");
}

Size Window::size() const
{
    RECT r;
    detail::checkWin32(GetClientRect(d->handle, &r), "GetClientRect");
    return {static_cast<int>(r.right), static_cast<int>(r.bottom)};
}

Point Window::position() const
{
    RECT r;
    detail::checkWin32(GetWindowRect(d->handle, &r), "GetWindowRect");
    return {static_cast<int>(r.left), static_cast<int>(r.top)};
}

void Window::move(int x, int y)
{
    detail::checkWin32(SetWindowPos(d->handle, nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE),
                       "SetWindowPos");
}

void Window::resize(int width, int height)
{
    if (width <= 0 || height <= 0)
    {
        throw std::invalid_argument("Window dimensions must be positive");
    }

    RECT r = {0, 0, width, height};
    detail::checkWin32(AdjustWindowRectEx(&r, WS_OVERLAPPEDWINDOW, FALSE, 0), "AdjustWindowRectEx");
    detail::checkWin32(SetWindowPos(d->handle,
                                    nullptr,
                                    0,
                                    0,
                                    r.right - r.left,
                                    r.bottom - r.top,
                                    SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE),
                       "SetWindowPos");
}

void Window::show()
{
    if (!isVisible())
    {
        ++visible;
        ShowWindow(d->handle, SW_SHOWNOACTIVATE);
    }
}

void Window::hide()
{
    if (isVisible())
    {
        --visible;
        ShowWindow(d->handle, SW_HIDE);
    }
}

bool Window::isVisible() const
{
    return IsWindowVisible(d->handle) != FALSE;
}

void Window::close()
{
    if (isVisible())
    {
        hide();
        if (!visible)
        {
            detail::application().quit();
        }
    }
}
} // namespace qotik
