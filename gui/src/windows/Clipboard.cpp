#include "WindowState.h"

#include <algorithm>
#include <cstring>

namespace qotik
{
namespace
{
    struct Session
    {
        ~Session()
        {
            CloseClipboard();
        }
    };

    struct View
    {
        HGLOBAL data;
        ~View()
        {
            GlobalUnlock(data);
        }
    };
} // namespace

bool Window::setClipboardText(const std::string& text)
{
    if (text.find('\0') != std::string::npos)
    {
        throw std::invalid_argument("Embedded null in clipboard text");
    }

    const auto value  = detail::wide(text);
    const auto bytes  = (value.size() + 1) * sizeof(wchar_t);
    auto       memory = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (!memory)
    {
        return false;
    }

    auto* buffer = GlobalLock(memory);
    if (buffer)
    {
        std::memcpy(buffer, value.c_str(), bytes);
        GlobalUnlock(memory);
        if (OpenClipboard(d->handle))
        {
            Session session;
            if (EmptyClipboard() && SetClipboardData(CF_UNICODETEXT, memory))
            {
                return true;
            }
        }
    }

    GlobalFree(memory);
    return false;
}

bool Window::clipboardText(std::string& text) const
{
    if (!OpenClipboard(d->handle))
    {
        return false;
    }

    Session session;
    auto    memory = GetClipboardData(CF_UNICODETEXT);
    if (!memory)
    {
        return false;
    }

    const auto count = GlobalSize(memory) / sizeof(wchar_t);
    if (!count || count > static_cast<size_t>(INT_MAX))
    {
        return false;
    }

    const auto* begin = static_cast<const wchar_t*>(GlobalLock(memory));
    if (!begin)
    {
        return false;
    }

    View        view {memory};
    const auto* end = std::find(begin, begin + count, L'\0');
    if (end == begin + count)
    {
        return false;
    }

    const int length = int(end - begin);
    const int bytes  = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, begin, length, nullptr, 0, nullptr, nullptr);
    if (!bytes && length)
    {
        return false;
    }

    std::string result(bytes, '\0');
    if (bytes
        && !WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, begin, length, &result[0], bytes, nullptr, nullptr))
    {
        return false;
    }

    text.swap(result);
    return true;
}
} // namespace qotik
