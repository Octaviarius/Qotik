# Qotik architecture

The core provides typed signals, cross-thread delivery, timers and properties.
The public API is still subject to change.

## Scope

Qotik connects objects through typed signals and slots. A signal can call a
slot immediately or post a task to the receiver's event loop. Each loop merges
receiver queues and ordinary posts into one FIFO dispatch order.

The core uses C++11 and the standard library. All C++ types live in the
`qotik` namespace. The default build creates a static library with template
definitions in public headers. Applications can ship without a separate Qotik
DLL and choose how to link the C++ runtime.

The core excludes GUI components, reflection, network protocols and
device drivers. Socket and serial port readiness depend on platform APIs.
Adapters can use those APIs and post tasks to an event loop.

## Components

| Component | Responsibility |
|---|---|
| `Signal<Args...>` | Stores typed subscriptions to functions, lambdas and member functions. |
| `Connection` | Reports whether a subscription is active. Disconnecting it twice is safe. |
| `ScopedConnection` | Owns a subscription and disconnects it on destruction. |
| `Object` | Binds receivers to loops and manages optional names, notifications and child ownership. |
| `Pointer<T>` | Observes a shared receiver weakly and locks it for safe access. |
| `EventLoop` | Accepts tasks from multiple threads and runs tasks and timers on one thread. |
| `Property<T>` | Compares values before assignment and emits `changed` on a change. |
| `SignalBlocker` | Suppresses emissions for a scope. Nested blockers count independently. |
| `Task<T>` | Returns one asynchronous result and suspends on a loop, delay or another task in C++20 and later. |
| `Timer` | Schedules a single or recurring deadline and emits `timeout`. |
| `ThreadPool` | Runs queued computations on a fixed set of workers. C++20 run() returns an awaitable result. |
| `Thread` | Owns a worker thread and its event loop. Handles stop requests and joining. |
| `ScopeGuard` | Runs a cleanup action at scope exit unless dismissed. |
| `ScopedValueRollback<T>` | Restores a saved variable on scope exit. |
| `ElapsedTimer` | Measures intervals with a steady clock. |
| `DeadlineTimer` | Shares a timeout budget across successive waits. |
| `LoggingCategory` | Enables individual message levels for a set of logging sites. |
| `Debug` | Formats and delivers a complete diagnostic message. |
| `Application` | Owns the main loop and starts and stops registered modules. |

Direct connections work without `Application`, `Object` or a running loop.
Queued delivery requires an explicit loop or a receiver bound to a loop.

## Application modules

Put the declaration in a guarded header included by the module's public
types. This example assumes that Display.h imports the Display module.

```cpp
// Panel.h
#pragma once

#include "Display.h"
#include <qotik/core/Module.h>

QOTIK_DECLARE_MODULE(Panel)
```

Define the module at global scope in one translation unit. Its name must
be a unique C++ identifier. Dependencies are case-sensitive string literals.

```cpp
// Panel.cpp
#include "Panel.h"
#include <qotik/core/Application.h>

static void startup(qotik::Application& app)
{
    // Attach panel resources to app.eventLoop().
    (void)app;
}

static void shutdown() noexcept
{
    // Release panel resources while Display is still available.
}

QOTIK_MODULE(Panel, "Display")
```

Use ordinary library dependencies, for example
`target_link_libraries(Panel PUBLIC Display)`. The header references a
function defined in the module archive. The dependency strings only set
startup order. For a DLL, use `QOTIK_DECLARE_MODULE(Panel, PANEL_EXPORT)`
with the same export/import macro as the library's other functions.

Including a public header requests registration even when no object is
created. A template static member shares the import across translation
units. A local static in the module function guards against repeated
imports from different binaries. Registration adds a record to Core
without running module callbacks or allocating a container. Use one Core
instance across all libraries. All modules must be linked at startup and
stay loaded. Runtime loading and unloading are unsupported.

Construct `Application` in `main()`. Before invoking any callback it checks
for duplicate names, missing modules and cycles. Each dependency starts
once before its users. If startup throws, the failing module must clean
up its own partial changes. Core stops the event loop, shuts down already
started modules in reverse order and propagates the exception.

Destroy the application on the same thread. Destruction stops the loop
and runs the same cleanup even when `exec()` was skipped. With modules
registered, shutdown operates on shared resources, so only one application
can be active. A later application starts the modules again.

## Widget design

The `Qotik::Widgets` library shares one native `Window` and one
Core event loop across a widget tree. Simple controls keep MVC responsibilities
in the widget without requiring separate model and controller classes.

| Responsibility | How a control handles it |
|---|---|
| Model | Store values such as `text` and `checked` in `Property<T>`. Connect external data through signals and slots. |
| View | Request a repaint when visible state changes. Pass local options to the resolved style for painting. |
| Controller | Handle input in widget event handlers, update properties and emit signals such as `clicked`. |

`Label` derives directly from `Widget` and exposes text and alignment.
`Button` and `CheckBox` share mouse and keyboard activation through
`Pressable`. A `CheckBox` also tracks its checked state. For a shaped
control, drawing and hit testing use the same style-defined contour.

`Style` dispatches `Control` and `Primitive` IDs independently of the payload.
Subclass `CommonStyle` and forward unhandled IDs to the base implementation.
Use `initStyleOption()` to populate the common context, then add control data.
Check the result of `styleOptionCast<SliderOption>(option)` before accessing
the range. `partRect()` supplies the geometry for painting and hit testing.
List, table and tree delegates receive the same resolved colors as their view.

A widget looks up style and palette overrides separately along its parent chain.
Application defaults come next. Without an explicit palette the effective
style supplies `defaultPalette()`. All installed objects are borrowed.
Style changes schedule layout and repaint. Palette changes schedule repaint.
Keep the tree stable during synchronous appearance callbacks.

`Painter::drawBox()` uses `Shape` and an inward border in logical coordinates.
A custom path is borrowed in local coordinates. For gradients, pass the same
shape outline to `Painter::fillPath()`. A saved `clipPath()` mask remains in
target space until the matching `restore()`.

Report external decoration in `Style::visualBounds()` or override
`Widget::visualBounds()` for custom drawing. A full update covers both the
previous and new extents. Children stay inside their parent's layout clip.
Hit testing and size hints are independent of this extra paint area.

## Signal delivery

A worker thread polls a sensor. The controller updates application state on
the main thread. When the sensor emits `valueChanged(23)`, the main loop
delivers a copy of the value to the controller.

```text
Worker thread                         Main thread
Timer -> Sensor::poll()
         valueChanged(23)
             |
             +--- post(task) -------> EventLoop
                                          |
                                          +-> Controller::onValueChanged(23)
```

| Mode | When and where the slot runs |
|---|---|
| `Direct` | Immediately on the thread emitting the signal. |
| `Queued` | When the receiver's loop processes the task, even for a same-thread emission. |
| `Auto` | Immediately if the current thread runs the receiver's loop, otherwise through its queue. |
| `BlockingQueued` | Wait for the target loop to finish the call or cancel it during shutdown. |

A bound receiver defaults to `Auto`. A free handler without a context defaults
to `Direct`. Each emission evaluates `Auto` using the actual calling thread.
Applications must synchronize access when forcing `Direct` across threads.

1. Under a lock, the signal shares an immutable snapshot in subscription
   order. Only changes to the subscription list invalidate the cache. The
   next emission rebuilds it. Dispatch runs outside the lock and checks
   each subscription for disconnection before delivery.
2. The signal selects a delivery mode for each active connection. The core
   releases internal locks before calling user code.
3. A queued task owns copies of its arguments. The first version requires
   copyable values for queued delivery. Copying a raw pointer does not extend
   the lifetime of the object it points to.
4. Before calling a slot, the task checks the connection and the receiver.
   A slot can disconnect itself or a later subscriber, or emit the signal again.

## Lifetime and disconnection

Use shared ownership for receivers of `Object::postEvent()`. It uses
`shared_from_this()` and retains each event until dispatch or cancellation.
Keep property reads and updates on one thread or synchronize them externally.

For tracked member functions, the API accepts a `std::shared_ptr<T>`
to the receiver. The subscription stores only a `std::weak_ptr<T>`. Immediately
before calling the slot, the task calls `lock()` and holds the strong reference
until the slot returns. If the receiver has expired, the task skips the call.
A lambda that captures a raw `this` pointer has no such protection.

`disconnect()` marks the shared connection record inactive. Tasks already in
the queue check that record before dispatch. A call that has already passed
the check may finish after `disconnect()` returns. Destroying a signal
disconnects its subscriptions. Destroying a plain `Connection` handle leaves
the subscription active.

## Moving a receiver

Call `receiver->moveToThread(worker)` or pass an `EventLoop&` from any thread.
Check the boolean result. The request is synchronous and may briefly wait for
queue locks. It never waits for a slot to return. A move to the current live
loop succeeds without doing work. A different destination is rejected while
a delivery is active, a blocking sender has reserved the receiver, the
source is manually dispatching a batch, or either loop has stopped. Retry
a busy transfer after the callback returns. Avoid retry loops inside slots.

Each object has a shared routing record with a weak loop handle. The record
does not own the object. Posting and moving both lock the route before
locking queues. A move locks the two loops together using `std::lock`.
Taking a job reserves the route under the source queue lock. The reservation
lasts through the callback, including exception unwinding. Synchronous Auto
and BlockingQueued deliveries reserve the route before releasing its lock.
No queue lock is held during user code.

Each receiver with pending work has an indexed queue. A move detaches
that queue and appends it to the destination with one arrival ticket for
the entire transferred prefix. Later posts receive fresh tickets. Removing
a queue costs at most logarithmic time in the number of active queues.
Destination storage grows geometrically. The number of ready jobs in the
transferred queue does not affect the amount of work.

Context-bound single shots keep their deadlines. Each receiver has one
schedule in a separate indexed heap. A move transfers that schedule as a
unit. The destination reserves space for both heaps before detaching either
group. A multi-slot emission can span a transfer.
A slot can finish on the old thread and the next slot run on the new one.

Direct connections stay on the emitting thread and bypass reservations.
Access to shared data from those slots requires external synchronization.
Ordinary timers, loop-bound connections, raw posts and previously returned
loop handles stay on the original loop. Queue shutdown still cancels work
that has not been taken.

## Object ownership and migration

A parent holds strong references to its children. Each child keeps a weak
reference to the parent. Both endpoints must use the same live loop when
attaching. A child cannot become its own ancestor. Detaching a child or
destroying the parent releases that ownership. An external shared pointer
can keep a detached child alive. Use `Pointer<T>::lock()` to acquire a
temporary owner. A prior `isNull()` check alone cannot guarantee lifetime.

Hierarchy changes take a shared hierarchy mutex. For a tree transfer the
root collects descendants, locks their routes in address order, and locks
the source and destination queues. Both destination indexes reserve space
before the first transfer. A busy descendant prevents the entire transfer.
Ready queues arrive in breadth-first order. Each receiver keeps its FIFO
order and each scheduled callback keeps its deadline. Unrelated receivers
that have never joined a tree still use the single-route path.

Names, destruction notifications and family data are allocated on demand.
`deleteLater()` queues a strong reference and detaches the receiver on
dispatch. The last strong reference determines actual destruction. Stopping
the loop discards a pending detachment. Direct slots on `destroyed()` can
observe shutdown without touching an already destroyed derived object.

## Event loop and timers

One thread runs each loop. An increasing ticket records the admission
order of ready jobs. A min-heap of queue heads preserves FIFO order across
receivers and a shared queue for ordinary posts.

A fresh queue reserves one job. When the last block fills, the queue
requests space for as many jobs as are still pending, up to 32. A burst
therefore grows in blocks of 1, 1, 2, 4, 8, 16 and then 32 jobs. Appending
a block leaves existing jobs in place. Dispatch advances a cursor in the
first block and releases exhausted blocks. Each loop keeps one empty queue
with its last block for reuse.

A queued signal stores its weak connection separately from the callable
that owns the arguments. Small captures can use inline function storage.
The dispatcher checks the subscription again before invoking it.
Within each schedule, a map orders callbacks by steady-clock deadline and
a sequence number that breaks ties across receivers. The timer heap compares
only the earliest key in each schedule. Loop-owned timers share a schedule
and can be cancelled by deadline and task identity. The runner merges due
callbacks into the ready queue before dispatch.

1. Under the loop mutex, check for a stop request, append expired timers to
   the ready queue and take the first ready task if one exists.
2. If the queue is empty, wait on a `std::condition_variable`. Use `wait_until()`
   for the nearest deadline or wait indefinitely when no timer is active.
3. Wake the loop when a task arrives, the nearest deadline changes or a stop
   is requested. Recheck the state and deadlines after every wake-up.
4. Run the task outside the lock. A long slot delays later tasks and timers
   on that loop. Timers share the loop thread.

Stopping or restarting a timer changes its generation number. The loop
discards callbacks from older generations, even if they are already in the
ready queue. A periodic timer coalesces missed intervals into one callback.
Its next deadline follows the original schedule and skips elapsed periods.

## Coroutines

[Task.h](../core/include/qotik/core/Task.h) supplies the coroutine promise
in the consuming translation unit. The core library accepts ordinary
callbacks through `EventLoop::Handle::post()` and `Timer::singleShot()`.
The same C++11 library serves consumers in different language modes.

A task starts on the caller. Awaiting a loop or its handle always posts a
continuation, including a switch to the current loop. A duration in whole
milliseconds uses the last selected handle. This selection belongs to the
task and is independent of object migration. Before choosing a loop, a task
can await another task but cannot await a delay.

The task object owns the right to observe one result. A pending callback
owns the suspended frame. Dispatch takes the frame before resuming it.
If shutdown removes the callback first, releasing the callback destroys
the frame. Local destructors can therefore run on the cancelling thread.
A task already executing continues until it returns or suspends again.

Awaiting a child consumes its result observer. The child's completion and
the parent's registration share a mutex. If completion won the race,
the parent reads the value inline. Otherwise the child schedules one
continuation on the parent's selected loop after dropping the mutex.
With no selected loop the child resumes the parent directly on the thread
finishing or cancelling the child. Selecting a loop first makes the return
thread predictable.

Calling `cancel()` publishes a stop request and forwards it to the child
currently being awaited. A pending delay is removed from the timer index.
Delivery and cancellation claim a suspended frame through an atomic exchange.
Only the winner can resume or destroy it. Running user code may finish before
the task reports completion. The stop token tracks explicit requests.

A parent waiting for a child remains suspended until that child finishes.
Stopping the parent's loop prevents its next queued continuation from
running. Stopping the child's loop while its callback is pending reports
`std::future_errc::broken_promise` to an active parent. An exception in
the child propagates through `co_await` or `result()`. An unobserved error
is discarded. Only `result()` blocks a thread, so avoid calling it on a
loop needed to finish the task.

### Composing operations

`whenAll` consumes running tasks and collects their values in input order.
Each child decrements a shared counter once. The last completion produces
the tuple. `whenAny` claims one completion atomically and cancels the rest.
The result variant retains the winning index even for repeated types.
Both functions represent void with `std::monostate`.

Use `co_await timeout(operation(), 5s)` after selecting a loop. The task
competes with a single shot on that loop. The winner cancels the loser.
A timeout raises `std::system_error` with `std::errc::timed_out`. An
operation already executing can outlive that request. Pass its resources
by value or share ownership until the last user has finished.

## Manual dispatch and delayed calls

Call `processEvents()` on an idle loop to dispatch the current queue and
due timers once. Work posted during dispatch waits for the next call.
Manual dispatch cannot overlap another dispatch or `run()`. The calling
thread is the destination for automatic delivery during the batch, but
blocking calls require a continuously running loop.

Use `Timer::singleShot()` to defer a task on a loop or a shared object.
The object overload checks the context again at delivery, just like
`Signal::connect(context, callback)`. For one notification,
`connectOnce()` disconnects before the first invocation. A queued
invocation can still be cancelled until delivery.

## Diagnostics

Include `<qotik/core/Logging.h>` to use `debug()`, `warning()` and `critical()`.
A stream writes one line to standard error at destruction. Pass a category
to select a filter. Use `installMessageHandler()` to route complete messages
to an application handler. Handlers run synchronously on emitting threads.

```cpp
qotik::LoggingCategory sensor("sensor");
sensor.setEnabled(qotik::MessageType::Debug, false);

qotik::warning(sensor) << "Read failed on channel" << 2;
```

Configure with `-DQOTIK_ENABLE_LOGGING=OFF` to omit the logging implementation.
The CMake target propagates `QOTIK_NO_LOGGING` to consumers. Use the same
definition when consuming that build manually. Stream operands still undergo
normal C++ evaluation. Guard expensive work with `isEnabled()`.

## Shutdown

The shutdown policy lets the running task finish and cancels pending tasks.
Once a stop is requested, `post()` rejects new work. The loop wakes, cancels
timers, releases queued tasks outside the lock and returns from `run()`.
The worker's owner calls `join()` from another thread. Stopping the main loop
leaves the application responsible for stopping its workers.

Each loop and worker is single-use. Start and join a worker from its owner.
An uncaught asynchronous callback exception stops the loop and propagates from
`run()` or `Thread::join()`. A blocking callback exception propagates to the
sender. The destructor joins a worker without reporting exceptions.

`EventLoop::Handle` references the loop weakly. Its `invokeBlocking()` returns
false if the destination has not started, has stopped or cancels pending work.
A blocking signal skips such a call. A wait on the current thread or a cycle
formed entirely by Qotik blocking calls throws `std::logic_error`. Application
locks and arbitrary external waits are outside this check.

## Signal benchmark

See [Benchmarks](Benchmarks.md) for the Qt comparison, snapshot measurements
and concurrent migration results.

Build the optional benchmark with `cmake --build --preset release --target SignalBenchmark`
after configuring the release preset. Run `build/release/core/SignalBenchmark`
to measure direct and queued delivery. The CSV reports elapsed nanoseconds
divided by total emissions across producers. This measures throughput.
The queued case includes draining the destination queue. Direct callbacks
use thread-local counters to keep contention in the signal itself.

## Verification

| Stage | Checks |
|---|---|
| Direct connections | Call order, nested emissions, disconnection inside a slot and receiver destruction. |
| Queue and loop | FIFO order, concurrent producers, wake-ups and stopping an idle loop. |
| Cross-thread delivery | Slot thread identity in each mode, argument lifetime and pending call cancellation. |
| Timers | Earlier deadlines, cancellation, restarts and delays spanning multiple periods. |
| Application | Main loop exit, worker shutdown and joining, rejection of tasks after a stop request. |

For a size comparison, build a minimal application and an example with a signal,
a queue and a timer using the same compiler settings. Count the executable
and all libraries shipped with it.

### Concurrent migration stress test

Build the release target `MigrationStress` and run
`build/release/core/MigrationStress 81723 100000`. Arguments are the random
seed and number of rounds per sender. The seed reproduces the choices of
each random generator. Scheduling and the number of moves vary by run.
CTest uses a short run.

Eight producers send to 24 receivers across eight worker loops. Four more
threads move the receivers, including conflicting requests for eight of
them. The transfer counter excludes these contested successes because
another mover may already have selected the same loop. Each payload has a
unique ID and an expected mask of deliveries. Checks cover thread identity,
per-producer FIFO order of queued methods, lambdas and events, duplicate
delivery, concurrent entry, blocking completion and delayed callbacks.
Short-lived subscriptions exercise cache invalidation during dispatch.

Deferred object deletion remains outside the current API.
