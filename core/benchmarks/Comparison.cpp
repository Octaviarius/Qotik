#include <QCoreApplication>
#include <QObject>
#include <QThread>
#include <atomic>
#include <chrono>
#include <iostream>
#include <qotik/core/Signal.h>
#include <qotik/core/Thread.h>
#include <stdexcept>
#include <thread>
#include <vector>

class Source : public QObject
{
    Q_OBJECT

Q_SIGNALS:
    void sample(unsigned value);
};

namespace
{
using Clock                      = std::chrono::steady_clock;
thread_local unsigned localCount = 0;

void check(bool valid)
{
    if (!valid)
    {
        throw std::runtime_error("Benchmark delivery check failed");
    }
}

void report(const char* library, const char* mode, int producers, int slots, int count, Clock::time_point start)
{
    const auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - start).count();

    std::cout << library << ',' << mode << ',' << producers << ',' << slots << ',' << double(ns) / count << '\n';
}

template <typename Send, typename Drain>
void measure(const char* library, const char* mode, int producers, int slots, int count, Send send, Drain drain)
{
    std::atomic<int>         ready {0};
    std::atomic<bool>        go {false};
    std::vector<std::thread> senders;

    for (int i = 0; i < producers; ++i)
    {
        senders.emplace_back([&] {
            ++ready;

            while (!go.load())
            {
                std::this_thread::yield();
            }

            for (int j = 0; j < count / producers; ++j)
            {
                send();
            }

            if (slots > 0)
            {
                check(localCount == static_cast<unsigned>(slots * count / producers));
            }
        });
    }

    while (ready.load() != producers)
    {
        std::this_thread::yield();
    }

    const auto start = Clock::now();
    go               = true;

    for (auto& sender : senders)
    {
        sender.join();
    }

    drain();
    report(library, mode, producers, slots ? slots : 1, count, start);
}

void increment(unsigned value)
{
    localCount += value;
}

void direct(bool qt, int producers, int slots)
{
    const int count = 200000;

    if (qt)
    {
        Source source;

        for (int i = 0; i < slots; ++i)
        {
            QObject::connect(&source, &Source::sample, &source, increment, Qt::DirectConnection);
        }

        measure("Qt", "direct", producers, slots, count, [&] { source.sample(1); }, [] { });
    }
    else
    {
        qotik::Signal<unsigned> signal;

        for (int i = 0; i < slots; ++i)
        {
            signal.connect(increment);
        }

        measure("Qotik", "direct", producers, slots, count, [&] { signal(1); }, [] { });
    }
}

void crossThread(bool qt, int producers, bool blocking)
{
    const int   count   = blocking ? 4000 : 60000;
    const char* mode    = blocking ? "blocking" : "queued";
    unsigned    calls   = 0;
    auto        receive = [&](unsigned value) { calls += value; };

    if (qt)
    {
        Source  source;
        QThread worker;
        QObject receiver;
        receiver.moveToThread(&worker);
        QObject::connect(&source,
                         &Source::sample,
                         &receiver,
                         receive,
                         blocking ? Qt::BlockingQueuedConnection : Qt::QueuedConnection);

        worker.start();
        auto drain = [&] { check(QMetaObject::invokeMethod(&receiver, [] { }, Qt::BlockingQueuedConnection)); };
        drain();

        measure("Qt", mode, producers, 0, count, [&] { source.sample(1); }, drain);

        auto* mainThread = QThread::currentThread();
        check(QMetaObject::
                  invokeMethod(&receiver, [&] { receiver.moveToThread(mainThread); }, Qt::BlockingQueuedConnection));
        worker.quit();
        worker.wait();
    }
    else
    {
        qotik::Signal<unsigned> signal;
        qotik::Thread           worker;
        auto                    receiver = std::make_shared<qotik::Object>(worker.eventLoop());
        signal.connect(receiver,
                       receive,
                       blocking ? qotik::ConnectionType::BlockingQueued : qotik::ConnectionType::Queued);

        worker.start();
        auto drain = [&] { check(worker.eventLoop().handle().invokeBlocking([] { })); };
        drain();

        measure("Qotik", mode, producers, 0, count, [&] { signal(1); }, drain);

        worker.stop();
        worker.join();
    }

    check(calls == static_cast<unsigned>(count));
}

// Both libraries receive a synchronous request on the current owner thread.
// The measured operation includes the request and its acknowledgement.
void migrate(bool qt)
{
    const int count = 4000;

    if (qt)
    {
        QThread workers[2];
        QObject dispatchers[2];
        QObject receiver;
        auto*   mainThread = QThread::currentThread();
        receiver.moveToThread(&workers[0]);

        for (int i = 0; i < 2; ++i)
        {
            dispatchers[i].moveToThread(&workers[i]);
            workers[i].start();
            check(QMetaObject::invokeMethod(&dispatchers[i], [] { }, Qt::BlockingQueuedConnection));
        }

        const auto start = Clock::now();

        for (int i = 0; i < count; ++i)
        {
            const int from = i % 2;
            check(QMetaObject::invokeMethod(
                &dispatchers[from],
                [&] {
                    receiver.moveToThread(&workers[1 - from]);
                    check(receiver.thread() == &workers[1 - from]);
                },
                Qt::BlockingQueuedConnection));
        }

        report("Qt", "move", 1, 0, count, start);

        for (int i = 0; i < 2; ++i)
        {
            check(QMetaObject::invokeMethod(
                &dispatchers[i],
                [&] {
                    if (i == 0)
                    {
                        receiver.moveToThread(mainThread);
                    }

                    dispatchers[i].moveToThread(mainThread);
                },
                Qt::BlockingQueuedConnection));

            workers[i].quit();
            workers[i].wait();
        }
    }
    else
    {
        qotik::Thread workers[2];
        qotik::Object receiver(workers[0].eventLoop());

        for (auto& worker : workers)
        {
            worker.start();
            check(worker.eventLoop().handle().invokeBlocking([] { }));
        }

        const auto start = Clock::now();

        for (int i = 0; i < count; ++i)
        {
            const int from = i % 2;
            check(workers[from].eventLoop().handle().invokeBlocking(
                [&] { check(receiver.moveToThread(workers[1 - from])); }));
        }

        report("Qotik", "move", 1, 0, count, start);

        for (auto& worker : workers)
        {
            worker.stop();
            worker.join();
        }
    }
}
} // namespace

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);
    std::cout << "library,mode,producers,slots,ns_per_operation\n";

    for (bool qt : {argc == 1, argc != 1})
    {
        for (int producers : {1, 4})
        {
            for (int slots : {1, 8, 32})
            {
                direct(qt, producers, slots);
            }

            crossThread(qt, producers, false);
            crossThread(qt, producers, true);
        }

        migrate(qt);
    }
}

#include "Comparison.moc"
