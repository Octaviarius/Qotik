#pragma once
#include <string>
namespace qotik
{
namespace detail
{
    inline std::size_t characters(const std::string& value, std::size_t start, std::size_t end)
    {
        std::size_t count = 0;
        for (auto i = start; i < end; ++i)
        {
            if ((value[i] & 0xc0) != 0x80)
            {
                ++count;
            }
        }

        return count;
    }

    inline std::size_t byteOffset(const std::string& value, std::size_t count)
    {
        for (std::size_t i = 0; i < value.size(); ++i)
        {
            if ((value[i] & 0xc0) != 0x80)
            {
                if (!count)
                {
                    return i;
                }
                --count;
            }
        }

        return value.size();
    }
} // namespace detail
} // namespace qotik
