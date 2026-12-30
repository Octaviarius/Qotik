#include "Allocation.h"

#include <iostream>
#include <qotik/core/Signal.h>
#include <stdexcept>
#include <vector>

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
