# Qotik

Qotik is a small C++11 event core inspired by Qt signals and slots. It provides
an event loop, timers and cross-thread calls using the standard library,
without Qt or code generators.

## First event loop

```cpp
#include <qotik/core/Application.h>
#include <qotik/core/Timer.h>

int main()
{
    qotik::Application app;
    qotik::Timer timer(app.eventLoop());
    timer.timeout.connect([&] { app.quit(); });
    timer.start(10, true);
    return app.exec();
}
```

A timer uses milliseconds. Pass `true` for one shot. A repeating interval
must be positive. See the [architecture](docs/Architecture.md) for ordering,
lifetime and shutdown rules.

## Signals

```cpp
#include <qotik/core/Signal.h>
#include <qotik/core/ScopedConnection.h>

void example()
{
    qotik::Signal<int> changed;
    int last = 0;
    qotik::ScopedConnection subscription = changed.connect([&](int value) { last = value; });
    changed(42);
}
```

A plain `Connection` can disconnect a slot explicitly. A `ScopedConnection`
disconnects on destruction. Pass a shared receiver and a member function to
`connect` for weak lifetime tracking. A `SignalBlocker` temporarily suppresses
emissions from a signal and supports nesting.

Use `changed.connect(loop, slot, qotik::ConnectionType::Queued)` for a callback
on a specific loop. A shared `qotik::Object` receiver uses its own loop and
defaults to `Auto`. Keep the receiver alive for as long as it should receive
calls. Start the target thread before using `BlockingQueued`.
A `qotik::Property<T>` emits `changed` only when its value changes.

## Core headers

Use `<qotik/core/Version.h>` for `QOTIK_VERSION` and `QOTIK_VERSION_CHECK(major, minor, patch)`.
`Compiler.h` reports compiler, language, RTTI and exception support. `Platform.h`
identifies the OS and CPU. `Export.h` defines `QOTIK_EXPORT` for static and shared builds.
`Assert.h` provides `QOTIK_ASSERT` and `QOTIK_ASSERT_X`, both disabled by `NDEBUG`.

Use `Flags.h` to combine enum values, for example
`qotik::Flags<Access>(Access::Read) | Access::Write`. Check with `testFlag()`
and update with `setFlag()`. A zero flag matches only an empty set.

## Core module

Add Qotik to your CMake build with `add_subdirectory` and link your target
with `target_link_libraries(myapp PRIVATE Qotik::Core)`. The default library is static.

```cpp
#include <qotik/core/ClassMacros.h>

class Worker
{
public:
    Worker() = default;

private:
    QOTIK_DISABLE_COPY_MOVE(Worker)
};
```

| Macro | Disabled operations |
|---|---|
| `QOTIK_DISABLE_DEFAULT_CONSTRUCTOR(Class)` | Default construction |
| `QOTIK_DISABLE_COPY(Class)` | Copy construction and copy assignment |
| `QOTIK_DISABLE_MOVE(Class)` | Move construction and move assignment |
| `QOTIK_DISABLE_COPY_MOVE(Class)` | Both copy and move construction and assignment |

These macros declare special member functions with `= delete`. If the class
needs a default constructor, declare it explicitly as shown above. To make
a class move-only, use `QOTIK_DISABLE_COPY` and explicitly declare both move
operations. To keep copying available with `QOTIK_DISABLE_MOVE`, explicitly
declare the copy operations.
