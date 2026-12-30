#include <atomic>
#include <future>
#include <qotik/core/Pointer.h>
#include <qotik/core/Thread.h>
#include <qotik/core/Timer.h>
#include <stdexcept>

namespace
{
using namespace qotik;

void check(bool valid)
{
    if (!valid)
    {
        throw std::runtime_error("Object invariant failed");
    }
}

void checkOwnership()
{
    EventLoop loop;
    EventLoop remote;
    auto      first   = std::make_shared<Object>(loop);
    auto      second  = std::make_shared<Object>(loop);
    auto      child   = std::make_shared<Object>(loop);
    auto      foreign = std::make_shared<Object>(remote);

    check(first->objectName().empty());
    first->setObjectName("root");
    check(first->objectName() == "root");
    check(child->setParent(first) && child->setParent(first));
    check(first->children().size() == 1 && child->parent() == first);
    check(!first->setParent(child) && !child->setParent(child));
    check(!child->setParent(foreign) && child->parent() == first);
    check(child->setParent(second) && first->children().empty());
    check(second->children().front() == child);

    Pointer<Object> pointer = child;
    auto            copy    = pointer;
    copy.clear();
    check(copy.isNull() && !pointer.isNull());
    child.reset();
    auto owner = pointer.lock();
    second.reset();
    check(owner && !owner->parent());
    owner.reset();
    check(pointer.isNull() && !pointer.lock());
}

void checkMigration()
{
    EventLoop first;
    EventLoop second;
    auto      root  = std::make_shared<Object>(first);
    auto      child = std::make_shared<Object>(first);
    auto      leaf  = std::make_shared<Object>(first);
    check(child->setParent(root) && leaf->setParent(child));
    check(!root->setParent(leaf) && !leaf->moveToThread(second));
    Signal<> signal;
    int      hits = 0;

    for (auto object : {root, child, leaf})
    {
        signal.connect(
            object,
            [&] {
                check(second.isCurrentThread());
                ++hits;
            },
            ConnectionType::Queued);

        check(Timer::singleShot(0, object, [&] {
            check(second.isCurrentThread());
            ++hits;
        }));
    }

    signal();
    check(root->moveToThread(second));
    check(!first.processEvents() && second.processEvents() && hits == 6);

    int  destroyed     = 0;
    bool correctThread = false;
    leaf->destroyed().connect([&] {
        correctThread = first.isCurrentThread();
        ++destroyed;
    });

    Pointer<Object> pointer = leaf;
    check(leaf->deleteLater());
    leaf.reset();
    check(!pointer.isNull() && root->moveToThread(first));
    check(first.processEvents() && correctThread && destroyed == 1);
    check(child->children().empty() && pointer.isNull());
}

void checkBusyTree()
{
    Thread    worker;
    EventLoop target;
    auto      root  = std::make_shared<Object>(worker.eventLoop());
    auto      child = std::make_shared<Object>(worker.eventLoop());
    check(child->setParent(root));
    std::promise<void> entered;
    std::promise<void> release;
    Signal<>           signal;
    signal.connect(
        child,
        [&] {
            entered.set_value();
            release.get_future().wait();
        },
        ConnectionType::Queued);

    worker.start();
    signal();
    entered.get_future().wait();
    const bool moved = root->moveToThread(target);
    release.set_value();
    check(!moved);
    check(worker.eventLoop().handle().invokeBlocking([] { }));
    check(root->moveToThread(target));
    worker.stop();
    worker.join();
    check(!child->eventLoop().isStopped() && !root->eventLoop().isStopped());
}

void checkConcurrentChanges()
{
    EventLoop source;
    EventLoop destination;
    auto      root  = std::make_shared<Object>(source);
    auto      left  = std::make_shared<Object>(source);
    auto      right = std::make_shared<Object>(source);
    auto      child = std::make_shared<Object>(source);
    check(left->setParent(root) && right->setParent(root) && child->setParent(left));
    Signal<> signal;
    int      calls = 0;
    signal.connect(child, [&] { ++calls; }, ConnectionType::Queued);

    std::thread sender([&] {
        for (int i = 0; i < 5000; ++i)
        {
            signal();
        }
    });

    std::thread reparent([&] {
        for (int i = 0; i < 1000; ++i)
        {
            check(child->setParent(i % 2 ? left : right));
        }
    });

    for (int i = 0; i < 1000; ++i)
    {
        check(root->moveToThread(i % 2 ? source : destination));
    }

    sender.join();
    reparent.join();
    check(!destination.processEvents() && source.processEvents());
    check(calls == 5000 && left->children().size() == 1 && right->children().empty());
}

void checkRelease()
{
    EventLoop loop;
    auto      root  = std::make_shared<Object>(loop);
    auto      child = std::make_shared<Object>(loop);
    check(child->setParent(root) && child->deleteLater());
    Pointer<Object> pointer = child;
    child.reset();
    loop.stop();
    check(!pointer.isNull() && !root->deleteLater());
    root.reset();
    check(pointer.isNull());
}
} // namespace

int main()
{
    checkOwnership();
    checkMigration();
    checkBusyTree();
    checkConcurrentChanges();
    checkRelease();

    return 0;
}
