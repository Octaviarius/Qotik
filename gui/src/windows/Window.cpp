#include "WindowState.h"

#include <cmath>
#include <exception>
#include <imm.h>
#include <qotik/core/Application.h>
#include <windows.h>
#include <windowsx.h>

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
    d->dpi = GetDpiForWindow(d->handle);
    SetWindowLongPtrW(d->handle, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(d.get()));
}

void Window::Private::detachModal() noexcept
{
    if (modalOwner)
    {
        auto* parent       = modalOwner;
        modalOwner         = nullptr;
        parent->modalChild = nullptr;
        SetWindowLongPtrW(handle, GWLP_HWNDPARENT, 0);
        EnableWindow(parent->handle, TRUE);
        if (GetActiveWindow() == handle)
        {
            SetActiveWindow(parent->handle);
        }
    }
}

bool Window::isBlocked() const noexcept
{
    return d->modalChild != nullptr;
}

bool Window::showModal(Window& parent)
{
    if (&parent == this || isVisible() || !parent.isVisible() || parent.isBlocked() || d->modalOwner)
    {
        return false;
    }

    d->modalOwner        = parent.d.get();
    parent.d->modalChild = d.get();
    SetWindowLongPtrW(d->handle, GWLP_HWNDPARENT, reinterpret_cast<LONG_PTR>(parent.d->handle));
    EnableWindow(parent.d->handle, FALSE);
    ++visible;
    ShowWindow(d->handle, SW_SHOW);
    return true;
}

Window::~Window()
{
    if (d->modalChild)
    {
        d->modalChild->owner.hide();
    }

    d->detachModal();
    if (isVisible())
    {
        --visible;
    }

    d->releaseTarget();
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

void Window::Private::recordBackdrop(Rect sample)
{
    backdrops.add(sample);
    if (sample.intersected(damage) != sample)
    {
        // A new or moved effect can extend beyond all previous samples.
        // Redraw the missing source pixels in normal paint order next time.
        owner.update(sample);
    }
}

LRESULT Window::Private::dispatch(UINT message, WPARAM key, LPARAM data)
{
    switch (message)
    {
        case WM_SETCURSOR:
            if (LOWORD(data) == HTCLIENT && pointer)
            {
                SetCursor(pointer);
                return TRUE;
            }

            break;

        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT:
        {
            PAINTSTRUCT paint = {};
            if (!BeginPaint(handle, &paint))
            {
                return 0;
            }

            const auto& r      = paint.rcPaint;
            const auto  ratio  = owner.devicePixelRatio();
            const int   x      = static_cast<int>(std::floor(r.left / ratio));
            const int   y      = static_cast<int>(std::floor(r.top / ratio));
            const Rect  client = owner.rect();
            const Rect  region = client.intersected({x,
                                                     y,
                                                     static_cast<int>(std::ceil(r.right / ratio)) - x,
                                                     static_cast<int>(std::ceil(r.bottom / ratio)) - y});
            painting           = true;
            try
            {
                if (!region.isEmpty())
                {
                    damage = backdrops.repaint(region, client);
                    owner.paintEvent({damage});
                    checkFrame();
                }
            }
            catch (...)
            {
                painting = false;
                EndPaint(handle, &paint);
                throw;
            }

            painting = false;
            EndPaint(handle, &paint);
            return 0;
        }

        case WM_CAPTURECHANGED:
            if (capturing)
            {
                capturing = false;
                owner.mouseCaptureLostEvent();
            }

            return 0;

        case WM_MOUSELEAVE:
            owner.mouseLeaveEvent();
            return 0;

        case WM_MOUSEMOVE:
        case WM_MOUSEWHEEL:
        case WM_LBUTTONDOWN:
        case WM_LBUTTONUP:
        case WM_MBUTTONDOWN:
        case WM_MBUTTONUP:
        case WM_RBUTTONDOWN:
        case WM_RBUTTONUP:
        {
            POINT pt = {GET_X_LPARAM(data), GET_Y_LPARAM(data)};
            if (message == WM_MOUSEWHEEL)
            {
                ScreenToClient(handle, &pt);
            }

            MouseEvent event = {
                {static_cast<int>(std::floor(pt.x / owner.devicePixelRatio())),
                 static_cast<int>(std::floor(pt.y / owner.devicePixelRatio()))},
                MouseButton::None,
                0
            };

            if (message == WM_MOUSEWHEEL)
            {
                event.wheelDelta = GET_WHEEL_DELTA_WPARAM(key);
                owner.wheelEvent(event);
            }
            else if (message == WM_MOUSEMOVE)
            {
                TRACKMOUSEEVENT tracking = {sizeof(TRACKMOUSEEVENT), TME_LEAVE, handle, 0};
                TrackMouseEvent(&tracking);
                owner.mouseMoveEvent(event);
            }
            else
            {
                if (message == WM_LBUTTONDOWN || message == WM_LBUTTONUP)
                {
                    event.button = MouseButton::Left;
                }
                else if (message == WM_RBUTTONDOWN || message == WM_RBUTTONUP)
                {
                    event.button = MouseButton::Right;
                }
                else
                {
                    event.button = MouseButton::Middle;
                }

                if (message == WM_LBUTTONDOWN || message == WM_RBUTTONDOWN || message == WM_MBUTTONDOWN)
                {
                    SetCapture(handle);
                    capturing = true;
                    owner.mousePressEvent(event);
                }
                else
                {
                    if (!(key & (MK_LBUTTON | MK_RBUTTON | MK_MBUTTON)) && GetCapture() == handle)
                    {
                        capturing = false;
                        ReleaseCapture();
                    }

                    owner.mouseReleaseEvent(event);
                }
            }

            return 0;
        }

        case WM_IME_STARTCOMPOSITION:
        {
            const auto caret = owner.inputMethodRect();
            if (caret.isEmpty())
            {
                break;
            }

            const auto ratio = owner.devicePixelRatio();
            const auto x = std::lround(caret.x() * ratio), y = std::lround(caret.y() * ratio);
            const auto bottom = std::lround(caret.bottom() * ratio);
            if (auto context = ImmGetContext(handle))
            {
                COMPOSITIONFORM form = {};
                form.dwStyle         = CFS_POINT;
                form.ptCurrentPos    = {x, y};
                ImmSetCompositionWindow(context, &form);
                CANDIDATEFORM choices = {};
                choices.dwStyle       = CFS_EXCLUDE;
                choices.ptCurrentPos  = {x, bottom};
                choices.rcArea        = {x, y, std::lround(caret.right() * ratio), bottom};
                ImmSetCandidateWindow(context, &choices);
                ImmReleaseContext(handle, context);
            }

            // Let the default IME own preedit and candidate UI.
            break;
        }

        case WM_IME_CHAR:

        case WM_CHAR:
        {
            wchar_t unit = static_cast<wchar_t>(key);
            if (IS_HIGH_SURROGATE(unit))
            {
                highSurrogate = unit;
                return 0;
            }

            wchar_t units[2] = {highSurrogate, unit};
            highSurrogate    = 0;
            if (unit < 32 || unit == 127)
            {
                return 0;
            }

            bool pair = units[0] && IS_LOW_SURROGATE(unit);
            char bytes[4];
            int  length = WideCharToMultiByte(CP_UTF8,
                                              WC_ERR_INVALID_CHARS,
                                              pair ? units : &unit,
                                              pair ? 2 : 1,
                                              bytes,
                                              4,
                                              nullptr,
                                              nullptr);
            if (length > 0)
            {
                owner.textInputEvent(std::string(bytes, length));
            }

            return 0;
        }

        case WM_KEYDOWN:
        case WM_KEYUP:
        case WM_SYSKEYDOWN:
        case WM_SYSKEYUP:
        {
            const bool     down  = message == WM_KEYDOWN || message == WM_SYSKEYDOWN;
            const KeyEvent event = {static_cast<unsigned>(key),
                                    down && (data & (1L << 30)),
                                    GetKeyState(VK_SHIFT) < 0,
                                    GetKeyState(VK_CONTROL) < 0,
                                    GetKeyState(VK_MENU) < 0};
            if (down)
            {
                owner.keyPressEvent(event);
            }
            else
            {
                owner.keyReleaseEvent(event);
            }

            break;
        }

        case WM_SETFOCUS:
        case WM_KILLFOCUS:
            highSurrogate = 0;
            owner.focusEvent({message == WM_SETFOCUS});
            break;
        case WM_DPICHANGED:
        {
            const auto& r = *reinterpret_cast<const RECT*>(data);
            dpi           = LOWORD(key);
            if (windowTarget)
            {
                windowTarget->SetDpi(static_cast<float>(dpi), static_cast<float>(dpi));
            }

            detail::checkWin32(SetWindowPos(handle,
                                            nullptr,
                                            r.left,
                                            r.top,
                                            r.right - r.left,
                                            r.bottom - r.top,
                                            SWP_NOACTIVATE | SWP_NOZORDER),
                               "Apply DPI");
            owner.update();
            return 0;
        }

        case WM_SIZE:
            owner.update();
            owner.resizeEvent({owner.size()});
            return 0;
        default:
            break;
    }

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

float Window::devicePixelRatio() const noexcept
{
    return d->dpi / 96.f;
}

Size Window::size() const
{
    RECT r;
    detail::checkWin32(GetClientRect(d->handle, &r), "GetClientRect");
    return {MulDiv(r.right, 96, d->dpi), MulDiv(r.bottom, 96, d->dpi)};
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

    RECT r = {0, 0, MulDiv(width, d->dpi, 96), MulDiv(height, d->dpi, 96)};
    detail::checkWin32(AdjustWindowRectExForDpi(&r, WS_OVERLAPPEDWINDOW, FALSE, 0, d->dpi), "AdjustWindowRectExForDpi");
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
    if (d->modalChild)
    {
        d->modalChild->owner.hide();
    }

    d->detachModal();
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

void Window::update()
{
    detail::checkWin32(InvalidateRect(d->handle, nullptr, FALSE), "InvalidateRect");
}

void Window::update(Rect area)
{
    const auto region = rect().intersected(area);
    if (!region.isEmpty())
    {
        const auto ratio  = devicePixelRatio();
        RECT       native = {static_cast<LONG>(std::floor(region.left() * ratio)),
                             static_cast<LONG>(std::floor(region.top() * ratio)),
                             static_cast<LONG>(std::ceil(region.right() * ratio)),
                             static_cast<LONG>(std::ceil(region.bottom() * ratio))};
        detail::checkWin32(InvalidateRect(d->handle, &native, FALSE), "InvalidateRect");
    }
}

void Window::close()
{
    if (!isBlocked() && isVisible())
    {
        CloseEvent event;
        closeEvent(event);

        if (!event.isAccepted())
        {
            return;
        }

        hide();
        if (!visible)
        {
            detail::application().quit();
        }
    }
}

Cursor Window::cursor() const noexcept
{
    return d->shape;
}

void Window::setCursor(Cursor shape)
{
    // Shared Win32 system resource identifiers, independent of UNICODE.
    static const WORD ids[] = {32512, 32649, 32513, 32515, 32514, 32646, 32644, 32645};
    const unsigned    index = static_cast<unsigned>(shape);
    if (index >= sizeof(ids) / sizeof(*ids))
    {
        throw std::invalid_argument("Unknown cursor");
    }

    auto pointer = LoadCursorW(nullptr, MAKEINTRESOURCEW(ids[index]));
    detail::checkWin32(pointer != nullptr, "LoadCursorW");
    d->pointer = pointer;
    d->shape   = shape;
    POINT point;
    if (GetCursorPos(&point) && WindowFromPoint(point) == d->handle && ScreenToClient(d->handle, &point))
    {
        RECT area;
        if (GetClientRect(d->handle, &area) && PtInRect(&area, point))
        {
            SetCursor(pointer);
        }
    }
}
} // namespace qotik
