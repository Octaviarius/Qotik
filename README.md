# Qotik

Qotik is a small C++11 event core inspired by Qt signals and slots. It provides
an event loop, timers and cross-thread calls using the standard library,
without Qt or code generators.

## Build and test

The presets use CMake 3.21 or later, Ninja and a C++11 compiler. Run these
commands from the repository root with the compiler on your path.

```sh
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
cmake --build --preset check-format
```

The format check requires clang-format. Tests use the standard library and
CTest. The package test installs into the build tree and builds the
[standalone example](examples/TimerExample.cpp) against the installed package.

## API reference

Run `doxygen Doxyfile` from the repository root and open
`build/docs/html/index.html`. The reference covers signals and properties,
event loops and threads, flags and class declarations, and build information.
The same command writes XML to `build/docs/xml`. Doxygen is optional for
building and using Qotik.

## Install and consume

```sh
cmake --preset release
cmake --build --preset release
ctest --preset release
cmake --install build/release --prefix ./install
```

Pass the absolute installation prefix to the consuming project through
`CMAKE_PREFIX_PATH`. In its CMakeLists.txt, after creating the application target, use

```cmake
find_package(Qotik 0.1 CONFIG REQUIRED COMPONENTS Core)
target_link_libraries(myapp PRIVATE Qotik::Core)
```

You can also use `add_subdirectory` and link the same target. Static builds are
the default. For a shared build set `BUILD_SHARED_LIBS=ON` and use compatible
compiler and C++ runtime versions in the application and library.

## Measure executable size

```sh
cmake --preset size
cmake --build --preset check-size
```

The target reports the size of an empty executable, an executable that delivers
a timer signal through the queue, their difference and the library file size.
With MinGW the static size examples also link the runtime statically. Other
applications choose their own runtime linkage. The size check measures files
on disk, excluding any separately shipped shared libraries. Set
`QOTIK_SIZE_LIMIT` at configure time to enforce a maximum example size in bytes.
The default of zero reports sizes without enforcing a limit.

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

Use `ClassMacros.h` to disable specific special member functions.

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
