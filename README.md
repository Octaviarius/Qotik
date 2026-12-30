# Qotik

Qotik is a small C++11 event core inspired by Qt signals and slots. Its goal
is to provide an event loop, timers and cross-thread calls using only the C++
standard library, without external dependencies or code generators.

The `core` module provides macros for controlling special member functions.
Direct signals work without an event loop. See the [architecture](docs/Architecture.md)
for queued delivery and timers.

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
with `target_link_libraries(myapp PRIVATE Qotik::Core)`. The module is currently
header-only.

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
