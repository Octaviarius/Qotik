#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <new>
#include <qotik/core/Signal.h>
#include <stdexcept>
#include <vector>

namespace
{
struct alignas(std::max_align_t) Header
{
    std::size_t size;
};

std::size_t live = 0;
std::size_t peak = 0;
} // namespace

// This static benchmark only dispatches on the submitting thread. Exclude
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

    auto header  = new (memory) Header {size};
    live        += size;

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
        auto header  = static_cast<Header*>(data) - 1;
        live        -= header->size;
        std::free(header);
    }
}

#if defined(__cpp_sized_deallocation)
void operator delete(void* data, std::size_t) noexcept
{
    ::operator delete(data);
}
#endif

namespace
{
using namespace qotik;

void measure(int count, int depth)
{
    EventLoop                                 loop;
    std::vector<std::shared_ptr<Object>>      receivers;
    std::vector<std::unique_ptr<Signal<int>>> signals;
    int                                       calls = 0;

    for (int i = 0; i < count; ++i)
    {
        receivers.push_back(std::make_shared<Object>(loop));
        signals.emplace_back(new Signal<int>);
        signals.back()->connect(receivers.back(), [&](int value) { calls += value; }, ConnectionType::Queued);
    }

    const auto start = live;
    peak             = start;

    for (int i = 0; i < depth; ++i)
    {
        for (auto& signal : signals)
        {
            (*signal)(1);
        }
    }

    const auto queued = peak - start;

    if (!loop.processEvents() || calls != count * depth || loop.hasPendingEvents())
    {
        throw std::runtime_error("Memory benchmark delivery count mismatch");
    }

    const auto retained = live - start;
    std::cout << count << ',' << depth << ',' << queued << ',' << retained << '\n';
}
} // namespace

int main()
{
    std::cout << "receivers,depth,peak_bytes,retained_bytes\n";

    for (int depth : {1, 2, 4, 8, 16})
    {
        measure(10000, depth);
    }

    measure(1, 100000);

    return 0;
}
