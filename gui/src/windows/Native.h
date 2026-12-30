#pragma once
#include <limits>
#include <stdexcept>
#include <string>
#include <system_error>
#include <windows.h>

namespace qotik
{
class Application;
namespace detail
{
    Application& application();

    inline void checkWin32(BOOL success, const char* operation)
    {
        if (!success)
        {
            throw std::system_error(GetLastError(), std::system_category(), operation);
        }
    }

    inline std::wstring wide(const std::string& text)
    {
        if (text.empty())
        {
            return {};
        }

        if (text.size() > static_cast<std::size_t>((std::numeric_limits<int>::max)()))
        {
            throw std::length_error("Text too long");
        }

        const int size  = static_cast<int>(text.size());
        const int count = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(), size, nullptr, 0);
        if (!count)
        {
            throw std::invalid_argument("Invalid UTF-8");
        }

        std::wstring result(count, L'\0');
        checkWin32(MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(), size, &result[0], count),
                   "MultiByteToWideChar");
        return result;
    }
} // namespace detail
} // namespace qotik
