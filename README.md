# Qotik

Qotik is a small C++11 event core inspired by Qt signals and slots. It provides
an event loop, timers and cross-thread calls using the standard library,
without Qt or code generators. The optional Gui module adds native windows,
input, vector drawing and text on Windows.

See the [roadmap](docs/Roadmap.md) for planned features and GUI milestones.

## Version and license

Qotik 0.2.0 is distributed under the [MIT license](LICENSE).
Until 1.0, a minor version may change the API or ABI. Rebuild consumers
when changing minor versions. Patch releases in a minor line preserve the
public API. CMake package selection uses the same major and minor numbers.
Check `QOTIK_VERSION` in Version.h for compile-time requirements.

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

The [CI workflow](.github/workflows/Core.yml) runs only on pushes to `main`
and manual dispatches. It tests consumer language modes
with GCC, Clang, AppleClang and MSVC. Set `QOTIK_TEST_STANDARD` to 11, 14,
17, 20 or 23 to select a mode for the tests. The core stays on C++11.
When supported, the coroutine tests also run in the default configuration.
Linux CI checks address, undefined behavior and thread sanitizers. The
MinSizeRel job limits the static library to 512 KiB and TimerExample to
192 KiB using `QOTIK_LIBRARY_LIMIT` and `QOTIK_SIZE_LIMIT`.

## Windows GUI

Link `Qotik::Gui` to use the same `qotik::Application` and event loop as Core.
For an installed package, use

```cmake
find_package(Qotik 0.2 CONFIG REQUIRED COMPONENTS Gui)
target_link_libraries(myapp PRIVATE Qotik::Gui)
```

Create a `Window` subclass after constructing `Application`. Call `update()`
to request a repaint and construct a local `Painter` inside `paintEvent()`.
Closing the last visible window exits the event loop.

Run `build/debug/examples/GuiExample.exe` after the debug build. Click the
shape or press Space to cycle through three contours. The
[example](examples/GuiExample.cpp) passes the window to `draw(PaintTarget)`
and uses the same `PainterPath` for drawing and hit testing. `PaintTarget`
borrows the destination and tracks its current size. Pass it by value to
start a drawing session. Pass `Painter&` to helpers that share the active
session, clip and translation.

Use Windows 10 version 1703 or later for per-monitor DPI support. Client
coordinates are logical pixels (96 per inch). `Window::devicePixelRatio()`
maps them to device pixels. `Window::setCursor()` selects a system cursor.
`Painter` supports affine transforms and linear or radial `Gradient` path
fills. A transformed rectangular clip uses its axis-aligned bounding box.

Load `Image` from a UTF-8 path through WIC or create a transparent bitmap
with `Image image(Size(320, 200))`. Construct `Painter painter(image)` inside
a scope. End that scope before reading pixels or drawing the image into
another target with `drawImage()`. Images live on the GUI thread.

Geometry, colors, pens and brushes are portable. Native windows, painting
and font metrics currently require Windows. Set `QOTIK_BUILD_GUI=OFF`
to build Core alone.

## Widgets on Windows

The [Widgets example](examples/WidgetsExample.cpp) runs as
`build/debug/examples/WidgetsExample.exe`. Click **Next style** to cycle
through the drawing styles in the registry. Toggle **Dark mode** or
**Enable button**. Try Tab, Shift+Tab and Space.

```cmake
find_package(Qotik 0.2 CONFIG REQUIRED COMPONENTS Widgets)
target_link_libraries(myapp PRIVATE Qotik::Widgets)
```

Create a `WidgetWindow` after `Application`. Attach controls to `&window.root()`
and place them in `layoutWidgets()`. The parent owns attached children.
Declare stack children after their parents. `Style` overrides are borrowed.
Keep them alive until detached. Use `Widget::setDefaultStyle()` for all
windows or `setStyle()` for a subtree. Reinstall after editing style values.

`StyleRegistry::names()` lists the drawing styles. Run
`WidgetsExample.exe "XP Luna"` to start with a particular style. The display
names below are also the exact, case-sensitive registry keys. These are Qotik
interpretations drawn with `Painter`. They use no native theme libraries.
See the [visual references](docs/StyleReferences.md) for each design.

| Family | Keys |
|---|---|
| Windows | `Classic`, `XP Luna`, `Fluent` |
| Apple | `Aqua` |
| Linux | `GNOME Adwaita`, `KDE Breeze` |
| Android | `Holo Dark`, `Material 3` |
| General | `Flat` (default), `Fusion` |
| Other | `Brutalism`, `Neumorphism`, `Glassmorphism` |

`Painter::drawBox()` accepts an optional borrowed `BoxEffects` through
`Box::effects`. It supports gradient and image layers, separate borders,
relief, outlines, inset and outer shadows. Keep the effects and referenced
images and gradients alive through the draw. Backdrop blur samples content
already painted into the target. An active path mask skips this sampling
and retains the surface tint. Rectangular clips support blur.
Use `setIcon()` on labels and buttons for state and scale variants.

Styles supply default palettes. Set borrowed colors independently with
`Widget::setDefaultPalette()` or `setPalette()`. An explicit palette survives
style changes. Keep both objects alive until detached. Use `resetPalette()`
and `resetStyle()` to resume inheritance.

```cpp
#include <qotik/widgets/StyleRegistry.h>
#include <qotik/widgets/WidgetWindow.h>

// Inside main, after constructing Application.
auto style = qotik::StyleRegistry::create("Fluent");
qotik::Palette colors;
colors.accent.normal = qotik::Color::fromRgb(0x086754);
qotik::WidgetWindow window;
window.root().setStyle(style.get());
window.root().setPalette(&colors);
```

Register a default-constructible `Style` subclass with
`StyleRegistry::add<MyStyle>("my-style")` on the GUI thread. Duplicate
keys are rejected. Unknown keys return a null pointer from `create()`.
Registrations last until Widgets shuts down.

Run [ControlsExample](examples/ControlsExample.cpp) with an optional style name.
Select a style or press Ctrl+T to cycle. The tabs cover a project browser, containers,
buttons, inputs, ranges, a scrolling canvas, a list, a table, a tree,
control states and a multiline editor. In Editor, drag to select text,
use Ctrl+Z and Ctrl+Y to undo or redo edits and Enter to start a new line. Use the wheel over the tab strip in narrow windows. Resize the window to exercise both
scroll axes. Pass `--verify` to render every style at 100%, 125%, 150% and
200% and check for blank controls and paint outside the window.
In **Buttons**, use **Allow presets** to enable the **Set count** menu.
In **States**, press Space on **Mixed selection** to cycle all three check
states. In **Ranges**, enter a percentage or use the arrows on the spin box
to update the slider, progress bar and scroll bar together.

Rebuild Widgets and its clients together when upgrading to these controls.
The layouts of Button, Menu and CheckBox and the virtual interface of
LineEdit have changed.

The gallery demonstrates automatic layouts,
radio buttons, a slider, progress, text editing and three views of one
shared `StringModel`. Select a cell, press F2 and confirm with Enter.
The default `ItemDelegate` edits UTF-8 text. Escape cancels. Each view has
its own single selection. `ListView` supports prefix search, `TableView`
shares the width between columns and `TreeView` expands with Right or
a click on an arrow. `LineEdit` moves by Unicode code point.

Each list, table, tree and combo box starts with its own editable, one-column
`StringModel`. Use `model()` for direct access and `sharedModel()` to
share the same data while keeping selection and scrolling local to each view.

```cpp
qotik::TableView table;
table.model()->setColumnCount(2);
auto project = table.model()->appendRow({"Atlas", "Active"});
table.model()->appendRow({"Design"}, project);

qotik::TreeView tree;
tree.setModel(table.sharedModel());
tree.setExpanded(project, true);

qotik::ComboBox projects;
projects.setModel(table.sharedModel());
```

A combo box displays column zero of the root rows. Edit a project name
in the gallery table to see it change in the lists on **States**.
`ComboBox::setItems()` replaces the source with a private model, leaving
the previous source intact.

`setModel(nullptr)` installs a new empty model. The pointer returned by
`model()` is borrowed. Retain a shared reference if a callback can replace
the data source. Appends preserve indices. After a removal, insertion before
an existing row, column count change or clear, reacquire indices from the
model. Custom read-only sources can inherit the default editing methods,
which return false or an invalid index. Rebuild clients and custom models
when upgrading because the virtual interface of `ItemModel` and the
layout of `ComboBox` have changed.

Install `BoxLayout` or `GridLayout` on a widget with
`setLayout<BoxLayout>(Orientation::Vertical, 8)`. The layout manages
visible direct children in stacking order. Size policies, margins and
spacers control the allocation. For a clipped viewport attach children to
`ScrollArea::content()` and set the total extent with `setContentSize()`.

The module builds by default with the Windows Gui backend. Set
`QOTIK_BUILD_WIDGETS=OFF` to omit it. See [widget design](docs/Architecture.md#widget-design).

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
find_package(Qotik 0.2 CONFIG REQUIRED COMPONENTS Core)
target_link_libraries(myapp PRIVATE Qotik::Core)
```

You can also use `add_subdirectory` and link the same target. Static builds are
the default. For a shared build set `BUILD_SHARED_LIBS=ON` and use compatible
compiler and C++ runtime versions in the application and library.

## Release symbols

Qotik separates debug symbols from its executables and shared libraries in
`Release` and `MinSizeRel` by default. Keep the matching symbols from the build
tree for each release. The install step leaves these files out of the package.

- On Linux and MinGW, `objcopy` writes `<binary>.debug` and strips the binary.
  GDB finds the file next to the binary through its GNU debug link.
- MSVC writes a linker `.pdb` with full debug information.
- On macOS, `dsymutil` produces a `.dSYM` bundle before `strip` runs.

Static libraries keep debug information for the final link, including in the
installed archive. On Linux, MinGW and macOS, the `stripped/` directory next
to the archive also contains a compact copy without source-level debug data.
The size check measures this copy when available.

To split symbols for your own application, call the following in the same
directory as `add_executable(myapp ...)` after loading Qotik.

```cmake
qotik_split_debug_symbols(myapp)
```

Avoid passing `-s` to the linker because it removes symbols before extraction.
Configure with `-DQOTIK_SPLIT_DEBUG_SYMBOLS=OFF` to disable the feature.
`Debug` and `RelWithDebInfo` keep their usual settings.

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

## Gui module

Link `Qotik::Gui` and include the public headers for the types you use.
They import the Gui module. Create a regular `qotik::Application` in main
and keep all native GUI objects on that thread within its lifetime.
Use `-DQOTIK_BUILD_GUI=OFF` to build Core alone.

## Application modules

Include a module's public header and link its library normally. Even an
inline type can pull in the module from a static archive. Construct
`qotik::Application` in `main()` to start the registered modules.

Module authors put `QOTIK_DECLARE_MODULE(Display)` in a common public header
and `QOTIK_MODULE(Display)` next to the startup and shutdown functions in
one source file. See [module registration](docs/Architecture.md#application-modules)
for dependencies, shared library exports and rollback.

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

## Coroutines in C++20 and later

Enable C++20 on the consuming target with
`target_compile_features(myapp PRIVATE cxx_std_20)`. The library stays
at C++11. Include `<qotik/core/Task.h>` and test `#if QOTIK_HAS_COROUTINES`
when sharing source with older builds. The header checks both compiler
and standard library support.

```cpp
#include <qotik/core/Task.h>

qotik::Task<int> readValue(qotik::EventLoop::Handle worker)
{
    using namespace std::chrono_literals;

    co_await worker;
    co_await 10ms;
    co_return 42;
}

qotik::Task<> refresh(qotik::EventLoop& mainLoop, qotik::EventLoop::Handle worker)
{
    co_await mainLoop;
    int value = co_await readValue(worker);
    mainLoop.stop(value == 42 ? 0 : 1);
}
```

A task starts immediately. The first await above queues work on the worker.
The timer releases that thread to run other tasks. In `refresh`, execution
continues on `mainLoop` when the value is available. Use `Task<>` for a void
return type. A variable can use class template argument deduction, as in
`qotik::Task work = refresh(mainLoop, worker.eventLoop().handle());`.

Await a task once, or call its blocking `result()` from outside the required
loops. Both operations propagate errors. Discarding the task leaves it
running. The [complete example](examples/TaskExample.cpp) handles errors
and shuts down both loops. See [coroutine lifetime](docs/Architecture.md#coroutines)
for cancellation and threading details.

A coroutine can await the next emission of a signal. For example, with
`qotik::Signal<int, std::string> received`, use
`auto [id, text] = co_await received;`. The task subscribes once and copies
the values before returning to the selected loop. A zero-argument signal
yields void and a single argument yields the value directly. Calling
`task.cancel()` disconnects the pending subscription.

## Receiver lifetime

Use `child->setParent(parent)` to give a parent shared ownership of a child
on the same loop. Move the root to transfer the whole tree. Call
`child->setParent(nullptr)` to detach. `objectName()` and `setObjectName()`
provide optional diagnostic names. Subscribe to `destroyed().connect(...)`
for direct shutdown notifications.

`deleteLater()` defers detachment and releases its queued reference on
dispatch. External shared owners can keep the object alive. To observe a
receiver without keeping it alive, include `<qotik/core/Pointer.h>` and
call `lock()` on a `qotik::Pointer<T>` before access.

## Worker pool

`qotik::ThreadPool pool(4);` starts four workers. In C++11 and later use
`pool.post(callback)` and `pool.waitForDone()` for independent computations.
Include `<qotik/core/ThreadPool.h>`. Call `pool.stop()` to discard waiting
work and prevent further submissions. Active operations finish normally.

Inside a C++20 task, `int answer = co_await pool.run([] { return 42; });`
returns the value on the previously selected loop. The callable runs on a
pool worker and any exception propagates through the await expression.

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
