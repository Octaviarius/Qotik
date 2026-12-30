#pragma once

#include <cstddef>
#include <cstdlib>
#include <limits>
#include <new>

namespace
{
struct alignas(std::max_align_t) Header
{
    std::size_t size;
};

bool        counting     = true;
std::size_t requests     = 0;
std::size_t firstRequest = 0;
std::size_t live         = 0;
std::size_t peak         = 0;
} // namespace

// Count only during single-threaded measurements in a static build. Exclude
// the measurement header and the allocator's own bookkeeping from the totals.
void* operator new(std::size_t size)
{
    if (size > std::numeric_limits<std::size_t>::max() - sizeof(Header) - 1)
    {
        throw std::bad_alloc();
    }

    auto memory = std::malloc(sizeof(Header) + (size ? size : 1));

    if (!memory)
    {
        throw std::bad_alloc();
    }

    auto header = new (memory) Header {size};

    if (!counting)
    {
        return header + 1;
    }

    if (!requests++)
    {
        firstRequest = size;
    }

    live += size;

    if (live > peak)
    {
        peak = live;
    }

    return header + 1;
}

void operator delete(void* data) noexcept
{
    if (data)
    {
        auto header = static_cast<Header*>(data) - 1;

        if (counting)
        {
            live -= header->size;
        }

        std::free(header);
    }
}

#if defined(__cpp_sized_deallocation)
void operator delete(void* data, std::size_t) noexcept
{
    ::operator delete(data);
}
#endif
