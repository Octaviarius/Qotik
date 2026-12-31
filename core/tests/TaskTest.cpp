#include <atomic>
#include <chrono>
#include <future>
#include <memory>
#include <qotik/core/Task.h>
#include <qotik/core/Thread.h>
#include <qotik/core/ThreadPool.h>
#include <stdexcept>
#include <vector>

namespace
{
using namespace qotik;
using namespace std::chrono_literals;
using Handle = EventLoop::Handle;

void check(bool valid)
{
    if (!valid)
    {
        throw std::runtime_error("Coroutine invariant failed");
    }
}

template <typename T>
void checkError(Task<T>& task, std::future_errc reason)
{
    try
    {
        task.result();
    }
    catch (const std::future_error& error)
    {
        check(error.code() == std::make_error_code(reason));
        return;
    }

    check(false);
}

Task<int> immediate()
{
    co_return 7;
}

Task<std::unique_ptr<int>> readValue(Handle worker, int value)
{
    co_await worker;
    check(worker.isCurrentThread());
    co_return std::make_unique<int>(value);
}

Task<> fail(Handle worker)
{
    co_await worker;
    throw std::invalid_argument("worker exception");
}

Task<int> combine(EventLoop& loop, Handle worker)
{
    co_await loop;
    auto first  = readValue(worker, 20);
    auto second = readValue(worker, 15);
    auto value  = co_await first;
    check(loop.isCurrentThread());
    checkError(first, std::future_errc::no_state);
    auto other = co_await second;

    try
    {
        co_await fail(worker);
        check(false);
    }
    catch (const std::invalid_argument&)
    {
        check(loop.isCurrentThread());
    }

    int extra = co_await immediate();
    co_return *value + *other + extra;
}

Task<> yield(EventLoop& loop, std::vector<int>& order)
{
    order.push_back(1);
    co_await loop;
    order.push_back(2);
    co_await loop.handle();
    order.push_back(4);
    co_await 0ms;
    order.push_back(5);
}

void checkDispatch()
{
    EventLoop        loop;
    std::vector<int> order;
    Task             work = yield(loop, order);
    check(!work.isFinished() && order == std::vector<int>({1}));
    check(loop.post([&] { order.push_back(3); }));

    check(loop.processEvents() && order == std::vector<int>({1, 2, 3}));
    check(loop.processEvents() && order.back() == 4 && !work.isFinished());
    check(loop.processEvents() && order.back() == 5 && work.isFinished());
    work.result();
    checkError(work, std::future_errc::no_state);

    auto original = immediate();
    auto moved    = std::move(original);
    checkError(original, std::future_errc::no_state);
    check(moved.isFinished() && moved.result() == 7);
}

Task<> delayed(Handle loop)
{
    try
    {
        co_await 1ms;
        check(false);
    }
    catch (const std::logic_error&)
    {
    }

    co_await loop;

    for (auto delay : {-1ms, std::chrono::milliseconds::max()})
    {
        try
        {
            co_await delay;
            check(false);
        }
        catch (const std::out_of_range&)
        {
        }
    }

    auto start = std::chrono::steady_clock::now();
    co_await 5ms;
    check(std::chrono::steady_clock::now() - start >= 5ms && loop.isCurrentThread());
}

Task<> pending(Handle loop, std::shared_ptr<int> token)
{
    co_await loop;
    co_await 1h;
    ++*token;
}

Task<> observe(Handle parent, Handle worker, std::shared_ptr<int> token)
{
    co_await parent;
    co_await pending(worker, std::move(token));
}

void checkCancellation()
{
    EventLoop          parent;
    EventLoop          worker;
    auto               token = std::make_shared<int>(0);
    std::weak_ptr<int> weak  = token;
    auto               work  = observe(parent.handle(), worker.handle(), std::move(token));
    check(parent.processEvents() && worker.processEvents() && !weak.expired());
    worker.stop();
    check(weak.expired() && !work.isFinished());
    check(parent.processEvents() && work.isFinished());
    checkError(work, std::future_errc::broken_promise);

    auto handle = [] {
        EventLoop loop;
        return loop.handle();
    }();

    auto rejected = readValue(handle, 42);
    check(rejected.isFinished());
    checkError(rejected, std::future_errc::broken_promise);

    EventLoop target;
    auto      cancelled = combine(parent, target.handle());
    check(parent.processEvents());
    parent.stop();
    check(target.processEvents() && cancelled.isFinished());
    checkError(cancelled, std::future_errc::broken_promise);
}

Task<int> forwardValue(Handle target)
{
    auto value = co_await readValue(target, 42);
    co_return *value;
}

void checkReturn()
{
    EventLoop parent;
    EventLoop worker;
    auto      work = combine(parent, worker.handle());

    check(parent.processEvents());
    check(worker.processEvents());
    check(!work.isFinished() && parent.hasPendingEvents());
    check(parent.processEvents() && worker.processEvents());
    check(parent.processEvents() && work.result() == 42);

    auto forwarded = forwardValue(worker.handle());
    check(!forwarded.isFinished());
    check(worker.processEvents() && forwarded.result() == 42);

    auto failed = fail(worker.handle());
    check(worker.processEvents());

    try
    {
        failed.result();
        check(false);
    }
    catch (const std::invalid_argument&)
    {
    }
}

Task<> countCalls(Handle target, std::atomic<int>& count)
{
    co_await target;
    ++count;
}

void checkExplicitCancel()
{
    EventLoop          parent;
    EventLoop          worker;
    auto               token = std::make_shared<int>(0);
    std::weak_ptr<int> weak  = token;
    auto               task  = observe(parent.handle(), worker.handle(), std::move(token));
    auto               stop  = task.stopToken();
    check(parent.processEvents() && worker.processEvents());
    check(!stop.stop_requested() && !task.isCancelled());
    check(task.cancel() && !task.cancel() && task.isCancelled());
    check(stop.stop_requested() && weak.expired() && task.isFinished());
    checkError(task, std::future_errc::broken_promise);

    auto complete = immediate();
    check(!complete.cancel() && !complete.isCancelled());
    std::atomic<int> calls {0};
    auto             queued = countCalls(parent.handle(), calls);
    check(queued.cancel() && queued.isFinished());
    parent.processEvents();
    check(calls == 0);
}

Task<int> nextValue(Signal<int>& signal)
{
    co_return co_await signal;
}

Task<> awaitSignals(Handle target, Signal<>& ready, Signal<int, const std::string&>& data)
{
    co_await target;
    co_await ready;
    auto [id, text] = co_await data;
    check(target.isCurrentThread() && id == 7 && text == "saved");
}

void checkSignals()
{
    EventLoop                       loop;
    Signal<>                        ready;
    Signal<int, const std::string&> data;
    auto                            work = awaitSignals(loop.handle(), ready, data);
    check(loop.processEvents() && ready.connectionCount() == 1);
    ready();
    check(!ready.hasConnections() && loop.processEvents());
    std::thread sender([&] { data(7, "saved"); });
    sender.join();
    check(!work.isFinished() && loop.processEvents());
    work.result();

    Signal<int> signal;
    auto        cancelled = nextValue(signal);
    check(cancelled.cancel() && !signal.hasConnections() && cancelled.isFinished());
    checkError(cancelled, std::future_errc::broken_promise);

    auto transient = std::make_unique<Signal<int>>();
    auto expired   = nextValue(*transient);
    transient.reset();
    checkError(expired, std::future_errc::broken_promise);

    for (int i = 0; i < 50; ++i)
    {
        auto        result = nextValue(signal);
        std::thread other([&] { signal(1); });
        signal(2);
        other.join();
        auto value = result.result();
        check((value == 1 || value == 2) && !signal.hasConnections());
    }
}

Task<> timed(Handle target, Signal<int>& signal, bool expire)
{
    co_await target;

    try
    {
        auto result = co_await timeout(nextValue(signal), expire ? 0ms : 1h);
        check(!expire && result == 42);
    }
    catch (const std::system_error& error)
    {
        check(expire && error.code() == std::errc::timed_out);
    }

    check(target.isCurrentThread());
}

void checkComposition()
{
    EventLoop   loop;
    Signal<int> first;
    Signal<int> second;
    auto        all = whenAll(nextValue(first), immediate(), nextValue(second));
    second(2);
    check(!all.isFinished());
    first(1);
    check(all.result() == std::make_tuple(1, 7, 2));

    auto any = whenAny(nextValue(first), nextValue(second));
    second(5);
    auto value = any.result();
    check(value.index() == 1 && std::get<1>(value) == 5 && !first.hasConnections());

    auto cancelled = whenAll(nextValue(first), nextValue(second));
    check(cancelled.cancel() && !first.hasConnections() && !second.hasConnections());
    auto error = whenAny(fail(loop.handle()), nextValue(first));
    check(loop.processEvents());

    try
    {
        error.result();
        check(false);
    }
    catch (const std::invalid_argument&)
    {
        check(!first.hasConnections());
    }

    for (bool expire : {false, true})
    {
        auto work = timed(loop.handle(), first, expire);
        check(loop.processEvents());

        if (!expire)
        {
            first(42);
        }

        while (loop.processEvents())
        {
        }

        check(work.isFinished() && !first.hasConnections());
        work.result();
    }
}

Task<> calculate(EventLoop& loop, ThreadPool& pool)
{
    co_await loop;
    auto caller = std::this_thread::get_id();
    auto answer = co_await pool.run([caller] {
        check(std::this_thread::get_id() != caller);
        return std::make_unique<int>(42);
    });

    check(loop.isCurrentThread() && *answer == 42);
    co_await pool.run([] { });

    try
    {
        co_await pool.run([] { throw std::invalid_argument("worker"); });
        check(false);
    }
    catch (const std::invalid_argument&)
    {
        check(loop.isCurrentThread());
    }

    loop.stop();
}

void checkPool()
{
    ThreadPool pool(2);
    EventLoop  loop;
    auto       work = calculate(loop, pool);
    loop.run();
    work.result();
    pool.waitForDone();
    pool.stop();

    auto rejected = pool.run([] { return 7; });
    check(rejected.isCancelled());
    checkError(rejected, std::future_errc::broken_promise);
}

Task<int> transfer(Handle worker, std::shared_ptr<int> value)
{
    co_await worker;
    co_return *value;
}

void checkEarlyCompletion()
{
    std::promise<void> drained;
    Thread             worker;
    worker.start();
    auto target = worker.eventLoop().handle();

    // Race early completion with moving the observer, then drain the
    // worker so a lost completion fails before result() could block.
    auto                   value = std::make_shared<int>(42);
    std::vector<Task<int>> results;
    results.reserve(4096);

    for (int i = 0; i < 4096; ++i)
    {
        results.push_back(transfer(target, value));
    }

    auto replaced = transfer(target, value);
    auto failed   = fail(target);
    auto done     = drained.get_future();
    check(target.post([&drained] { drained.set_value(); }));
    check(done.wait_for(5s) == std::future_status::ready);
    worker.stop();
    worker.join();

    check(failed.isFinished());

    try
    {
        failed.result();
        check(false);
    }
    catch (const std::invalid_argument&)
    {
    }

    replaced = immediate();
    check(replaced.result() == 7);

    for (auto& result : results)
    {
        check(result.isFinished() && result.result() == 42);
    }

    check(value.use_count() == 1);

    EventLoop stopped;

    {
        auto        dropped   = transfer(stopped.handle(), value);
        auto        cancelled = transfer(stopped.handle(), value);
        std::thread other([&stopped] { stopped.stop(); });
        other.join();
        check(cancelled.isFinished() && cancelled.isCancelled());
        checkError(cancelled, std::future_errc::broken_promise);
    }

    check(value.use_count() == 1);
}

void checkWorkers()
{
    Thread first;
    Thread second;
    first.start();
    second.start();

    auto target = second.eventLoop().handle();
    delayed(target).result();
    std::atomic<int>       count {0};
    std::vector<Task<int>> tasks;

    for (int i = 0; i < 1000; ++i)
    {
        countCalls(target, count);
        tasks.push_back(combine(first.eventLoop(), target));
    }

    for (auto& task : tasks)
    {
        check(task.result() == 42);
    }

    first.stop();
    second.stop();
    first.join();
    second.join();
    check(count == 1000);
}
} // namespace

int main()
{
    checkDispatch();
    checkCancellation();
    checkReturn();
    checkExplicitCancel();
    checkSignals();
    checkComposition();
    checkPool();
    checkEarlyCompletion();
    checkWorkers();

    return 0;
}
