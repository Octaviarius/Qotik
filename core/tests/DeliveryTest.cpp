#include <qotik/core/Application.h>
#include <qotik/core/Property.h>
#include <qotik/core/Thread.h>
#include <stdexcept>
#include <string>
#include <vector>

using namespace qotik;

namespace
{
struct Receiver : Object
{
    explicit Receiver(EventLoop& loop)
        : Object(loop)
    {
    }

    void record(int value)
    {
        if (!eventLoop().isCurrentThread())
        {
            throw std::logic_error("Wrong receiver thread");
        }

        values.push_back(value);
    }

    void event(const Event& event) override
    {
        record(event.type());
    }

    std::vector<int> values;
};

bool checkLocalDelivery()
{
    Application app;
    auto&       loop     = app.eventLoop();
    auto        receiver = std::make_shared<Receiver>(loop);

    Signal<int> automatic;
    automatic.connect(receiver, &Receiver::record);
    automatic(1);
    receiver->postEvent(std::make_shared<Event>(2));

    Signal<int> queued;
    queued.connect(receiver, &Receiver::record, ConnectionType::Queued);

    Signal<const std::string&> text;
    std::string                observed;
    text.connect(loop, [&](const std::string& value) { observed = value; });

    {
        std::string value = "saved";
        text(value);
        value.clear();
    }

    if (!observed.empty() || !receiver->values.empty())
    {
        return false;
    }

    loop.post([&] {
        queued(5);
        automatic(3);
        receiver->record(4);

        loop.post([&] { app.quit(7); });
    });

    const int code = app.exec();

    return observed == "saved" && code == 7 && receiver->values == std::vector<int>({1, 2, 3, 4, 5})
        && !loop.post([] { });
}

bool checkCancellation()
{
    EventLoop loop;
    Signal<>  active;
    int       count      = 0;
    auto      connection = active.connect(loop, [&] { ++count; });

    active();
    connection.disconnect();

    {
        Signal<> temporary;
        temporary.connect(loop, [&] { ++count; });
        temporary();
    }

    Signal<int> signal;
    auto        receiver = std::make_shared<Receiver>(loop);
    auto        tracked  = signal.connect(receiver, &Receiver::record);

    signal(9);
    receiver.reset();

    loop.post([&] { loop.stop(); });
    loop.post([&] { ++count; });

    loop.run();

    return !tracked.isConnected() && count == 0;
}

bool checkThreads()
{
    Thread worker;
    auto&  loop   = worker.eventLoop();
    auto   handle = loop.handle();

    if (handle.invokeBlocking([] { }))
    {
        return false;
    }

    worker.start();

    auto        receiver = std::make_shared<Receiver>(loop);
    Signal<int> signal;
    signal.connect(receiver, &Receiver::record);

    std::thread::id direct;
    signal.connect(loop, [&](int) { direct = std::this_thread::get_id(); }, ConnectionType::Direct);
    signal.connect(receiver, &Receiver::record, ConnectionType::BlockingQueued);

    signal(6);

    if (direct != std::this_thread::get_id() || receiver->values != std::vector<int>({6, 6}))
    {
        return false;
    }

    bool rejected = false;

    try
    {
        handle.invokeBlocking([&] { handle.invokeBlocking([] { }); });
    }
    catch (const std::logic_error&)
    {
        rejected = true;
    }

    if (!rejected)
    {
        return false;
    }

    Thread second;
    second.start();

    try
    {
        handle.invokeBlocking(
            [&] { second.eventLoop().handle().invokeBlocking([&] { handle.invokeBlocking([] { }); }); });

        return false;
    }
    catch (const std::logic_error&)
    {
    }

    second.stop();
    second.join();

    int      calls = 0;
    Signal<> concurrent;
    concurrent.connect(loop, [&] { ++calls; });

    std::vector<std::thread> senders;

    for (int i = 0; i < 4; ++i)
    {
        senders.emplace_back([&] {
            for (int j = 0; j < 100; ++j)
            {
                concurrent();
            }
        });
    }

    for (auto& sender : senders)
    {
        sender.join();
    }

    handle.invokeBlocking([&] { worker.stop(); });
    worker.join();

    return calls == 400 && !worker.isRunning() && !handle.invokeBlocking([] { });
}

bool checkBlockedShutdown()
{
    Thread             worker;
    auto&              loop   = worker.eventLoop();
    auto               handle = loop.handle();
    std::promise<void> entered;
    std::promise<void> release;
    auto               ready = entered.get_future();
    auto               gate  = release.get_future();

    loop.post([&] {
        entered.set_value();
        gate.wait();
    });

    worker.start();
    ready.wait();

    auto pending = std::async(std::launch::async, [handle] { return handle.invokeBlocking([] { }); });

    while (!loop.hasPendingEvents())
    {
        std::this_thread::yield();
    }

    worker.stop();
    const bool cancelled = !pending.get();

    release.set_value();
    worker.join();

    return cancelled;
}

bool checkProperty()
{
    Property<int>    property(0);
    std::vector<int> values;

    property.changed.connect([&](int value) {
        values.push_back(value);

        if (value == 1)
        {
            property = 2;
        }
    });

    if (property.setValue(0))
    {
        return false;
    }

    property = 1;
    property = 2;

    return values == std::vector<int>({1, 2}) && property.value() == 2;
}
} // namespace

int main()
{
    if (!checkLocalDelivery())
    {
        return 1;
    }

    if (!checkCancellation())
    {
        return 2;
    }

    if (!checkThreads())
    {
        return 3;
    }

    if (!checkBlockedShutdown())
    {
        return 5;
    }

    if (!checkProperty())
    {
        return 4;
    }

    return 0;
}
