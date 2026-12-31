# Performance audit of Qotik

Revision `9c35edb`, Windows x64. This is an investigation with isolated experiments.
The [subsequent implementation report](OptimizationResults.md) tracks
which changes were adopted and how the measured costs changed.

[File and class catalog](audit/Catalog.md) · [Core](audit/Core.md) · [Gui](audit/Gui.md) · [Widgets](audit/Widgets.md) · [Models, text and layout](audit/Views.md) · [Build, tests and examples](audit/Ancillary.md)

The production register covers 196 files and 26,873 lines across the three
include and source trees. It identifies 121 class definitions, 114 structs
and 32 named enums, including local and private types. Another 158 C++
files belong to examples, tests, fixtures and benchmarks. The catalog
assigns work, risks and the nearest Qt concept to each production file.
Only selected operations were timed. Untimed complexity estimates are
source-level analysis.

## Recommended order

The priorities below take precedence over local module recommendations.
Rank combines user-visible stalls, likely frequency, evidence and risk.
Separate each implementation into its own feature and compare against
the preceding revision.

| Rank | Problem | First change to test | Acceptance condition |
|---:|---|---|---|
| 0 | Stale editor and hidden-page state | Separate internal invalidation from public notifications and inherited visibility. | Both reproductions below pass, with and without resizing. |
| 1 | Live tree construction | Add a bulk append path with one coherent range notification. Make incremental expansion aware of affected parents. | One traversal per batch. Keep IDs, editor, selection and expansion correct through mutations. |
| 2 | Incremental tab insertion | Retain per-caption widths and total extent. Recompute only the visible strip on demand. | O(N) measurements for N appends. Immediate tab bounds, selection and scrolling remain valid. |
| 3 | Multiline reflow | Cache measured paragraph blocks by width and font. Invalidate touched blocks. Preserve a complete fallback for complex input. | A one-line edit in a long document does not reshape unrelated text. Verify caret, selection, IME and scroll range. |
| 4 | Repeated Fusion surfaces and first-frame commit | Try a bounded cache for stable, opaque, pixel-aligned backgrounds with explicit invalidation. | Match reference pixels across translations, DPI, clipping and states. Show a net benefit under churn, including memory. |
| 5 | One-shot signal fan-out | Claim entries atomically, compact once at a safe boundary and release captures outside the mutex. | Near-linear removal. Retain direct emission throughput, recursive delivery and cancellation guarantees. |
| 6 | Timer notifications | Notify for a new earliest deadline or transition from no timers. | Preserve arrival order, migration, stop and a runner about to sleep. Validate p99 latency under contention. |
| 7 | Image and text cache cliffs | Admit uploads by total bytes. Keep natural text widths near their owners. | Smooth the measured transitions without an unbounded cache. Test randomized and streaming keys. |
| 8 | Small repaints and large effects | Bound blur dependencies, clip view columns, propagate inherited state and remove repeated ancestor mapping. | Count visited rows, columns, widgets, temporary bytes and affected pixels. Compare actual windows too. |

## Reproduced correctness failures

Both observations repeated in nine measured launches. They should become
regression tests before any further reuse of layout results.

1. **TextEdit.** Give the editor a 220 by 100 viewport and text `x`.
   Block its public `textChanged` signal with `SignalBlocker` while replacing
   the content with twelve one-character lines. After the blocker is gone
   the scrollbar remains hidden and `inputMethodRect()` throws
   `Invalid UTF-8 boundary` on valid ASCII. Resizing by one pixel makes the
   scrollbar appear. [The editor](../widgets/src/TextEdit.cpp#L12) relies
   on a suppressible signal for its own reflow. A private model-change hook
   must update internal state before external delivery.
2. **Hidden page.** Apply a StackLayout to a 120 by 80 parent with two
   pages. Pre-size the second page to the same extent. Give it a horizontal
   BoxLayout with a visible 77 by 31 fixed spacer. Query its preferred width
   while hidden, then select it without a size change. The cached result
   remains **0**, while a fresh `sizeHint()` returns **77**. A resize can
   mask the defect. Review [layout membership](../widgets/src/Layout.cpp#L8)
   and [visibility invalidation](../widgets/src/Widget.cpp#L227). Continue
   excluding explicitly hidden descendants.

## Matched workload measurements

Times are milliseconds per complete operation unless the row specifies
another unit. A ratio above one means Qotik took longer. Each comparison
uses a common driver and alternating process order. The cost boundaries
matter more than the name of a control.

| Workload | Qotik | Qt 6.9.3 | Qotik / Qt |
|---|---:|---:|---:|
| Append 128 root rows with tree attached | 0.367 | 0.455 | 0.81 |
| Append 512 root rows with tree attached | 5.627 | 3.042 | 1.85 |
| Append 2,048 root rows with tree attached | 87.268 | 18.655 | 4.68 |
| Append 2,048 rows then bind the tree | 0.216 | 1.287 | 0.17 |
| Add 16 named tabs at 720 by 50 | 0.024 | 0.170 | 0.14 |
| Add 256 named tabs at 720 by 50 | 242.262 | 16.174 | 14.98 |
| Add 256 tabs then size the strip | 1.963 | 16.178 | 0.12 |
| Replace 1,024 lines and render viewport | 16.026 | 1.386 | 11.57 |
| Emit to 128 one-shot subscribers | 0.009 | 0.008 | 1.18 |
| Emit to 8,192 one-shot subscribers | 15.940 | 0.544 | 29.28 |
| Measure 32 cycling captions, ns per width | 118 | 3,865 | 0.030 |
| Measure 33 cycling captions, ns per width | 7,801 | 3,866 | 2.02 |
| Scale 512 by 256 to 241 by 127, µs per draw | 161 | 40 | 4.04 |
| Scale 513 by 256 to 241 by 127, µs per draw | 227 | 40 | 5.69 |
| 40 Fusion buttons with one repeated caption | 1.033 | 0.518 | 2.00 |
| 40 Fusion buttons with 40 distinct captions | 1.175 | 0.512 | 2.29 |

- **Tree.** The driver constructs, populates, lays out, queries and destroys a
  hidden view and model. It forces Qt layout with uniform row heights.
  StringModel and QStandardItemModel store different payloads. A separate
  counter saw exactly **2,098,176** calls to `index` for live appends and
  **2,048** for late binding. The tree clears its flattened vector and
  position map for each insertion. [Qt rowsInserted](https://github.com/qt/qtbase/blob/v6.9.3/src/widgets/itemviews/qtreeview.cpp#L2400-L2429)
  receives a range and can defer layout or skip already pending work.
  Late binding is a control experiment, only equivalent when no one
  observes the intermediate states.
- **Tabs.** The test includes construction, insertion, the final geometry
  query and destruction. The captions are prebuilt. Qotik remeasures
  32,896 captions when building a sized strip of 256 tabs. Sizing after
  insertion leaves only one full width pass. The empty-strip path still
  rewrites the bounds vector. Avoid using a zero size as an API workaround.
- **Text.** 1,024 repetitions of a 26-character line plus a newline give
  an extra empty final block. Replacement alone took 14.635 vs 0.860 ms.
  The paint-inclusive test uses a 360 by 160 viewport. Qt works with
  [individual blocks](https://github.com/qt/qtbase/blob/v6.9.3/src/widgets/widgets/qplaintextedit.cpp#L308)
  and can defer work. Qotik obtains full metrics, repeats shaping on
  overflow and uses different caret placement. The two rendered documents
  need not have identical wrapping or scroll position.
- **Signals.** Time covers the first emission after setup. A second emission
  checks exact-once behavior. Qotik uses `Signal<>`, Qt uses direct
  `clicked(bool)` connections with a context and ignored payload.
  [Qt activation](https://github.com/qt/qtbase/blob/v6.9.3/src/corelib/kernel/qobject.cpp#L3818)
  retires a connection by record. In Qotik, individually removing the first
  live entry implies 33,550,336 shifted handles at 8,192 listeners.
- **Cache admission.** Cycling through 33 immutable strings defeats a
  32-entry FIFO. Increasing the limit moves the cliff. Upload times cover
  painter setup and completion, including scaling on a warm destination.
  The two neighboring controls at widths 511 and 514 gave 162 and 225 µs.
  A 513 by 256 source exceeds the per-entry threshold by 1,024 bytes.
  Compare output quality separately before changing interpolation.

## Where the time goes

The dedicated profiler collected **38,805 main-thread stack samples** in
23 separate runs. The observer sampled the benchmark's own thread at
jittered intervals, walked x64 unwind metadata and resolved Qotik addresses
against the matching build. The queue, driver and native workers can defer
work. Samples include waits. Inclusive frames overlap and must not be summed.
Qt system and toolkit frames are attributed at module level.

| Probe | Observation | Interpretation |
|---|---|---|
| 1,024-line replacement | TextEdit::reflow on 1,627 of 1,701 stacks | GetMetrics forces deferred shaping. Measure blocks laid out, not constructor time alone. |
| Blank Fusion buttons | Painter destruction on 1,508 of 1,613 | EndDraw drains pending graphics commands. Charging all this to C++ destruction is misleading. |
| Repeated labeled buttons | Painter::drawText on about 66% of stacks | Text may force earlier geometry to run. Blank faces still cost about 0.85 ms. |
| Static field | About 71% in painter destruction | Cache layout only after accounting for fixed target cost. |
| Glassmorphism | About 73% include Surface::background | Repeated capture, resampling and synchronization dominate this scene. |
| 4,096 zero timers | 1,198 of 1,672 include wakeRunner | The Windows dispatcher signals a native event per registration. |

An empty offscreen painter scope took 17.2 µs vs 0.28 µs. A 64 by 40
opaque fill with its own scope took 61.1 µs vs 0.42 µs. Batching 256 fills in
one scope reduced the per-command averages to 0.716 µs vs 0.113 µs.
Do not turn a fixed frame cost into a per-widget estimate.

In a counting dispatcher, 4,096 registrations caused 4,096 wake requests.
Calling SetEvent for every request cost **515 ns** per registration and
delivery. A controlled single-thread burst that signaled only on the first
request took **226 ns**. A no-event control took 227 ns. Neither control
models a sleeping consumer. [Qt's zero-delay path](https://github.com/qt/qtbase/blob/v6.9.3/src/corelib/kernel/qtimer.cpp#L297-L322)
queues a call. Blindly routing Qotik timers through post would change
observable ordering. Preserve delayed execution and test wake races.

## Fusion surface experiment

A separate executable drew the same enabled 145 by 42 button background
on an 800 by 500 opaque, uniform surface. It excluded captions, focus,
widget events and display presentation. Compare a direct style call with
one pre-rendered background per distinct fractional device-pixel origin.
Reuse includes compositing but excludes cold creation. These are the
100% scale medians of eleven timed launches after warm-up.

| Faces | Direct, µs | Reused, µs | Ratio |
|---:|---:|---:|---:|
| 1 | 151.0 | 103.0 | 1.47 |
| 10 | 359.6 | 120.9 | 2.97 |
| 40 | 808.1 | 163.4 | 4.95 |

A naive tile changed **151,136 of 625,000 pixels** at 125% scale. The
corrected prototype rasterized from the exact fractional offset, rounded
the outer bounds outward and copied at integer device coordinates.
All four comparison images matched the direct path byte for byte at
100%, 125%, 150% and 200%. This establishes one narrow case. Different
backgrounds, rotations, transformed clips, translucent faces, shadows, focus
and neighboring overlap need dedicated tests or a normal vector fallback.
A production key needs resolved colors, style revision, state, physical
dimensions, scale, phase and target generation. Limit retained bytes and
release dependent resources on target loss. Never retain caller-owned
pointers from a style option.

The first draw of 40 faces increased process private commit by 9.14 MiB
in the direct probe and 2.30 MiB with reuse, measured from a cleared image.
This includes native resources and allocator behavior. It does not show
that the same saving applies to a whole application. In the separate
standard suite the complete first frame used 14.25 MiB vs Qt's 6.89 MiB.
A memory series with metrics, window and image setup, then a clear, then
40 blank buttons reached 5.20 MiB after clear and 14.17 MiB after the blank
controls. This puts most growth before drawing captions. No leak is
established by these measurements.

## Preserve the fast paths

The standard suite was rerun on the unchanged step 228 binaries. Its
one-producer direct signal measured 16.1 vs 28.8 ns, posting and draining
124.9 vs 186.0 ns per callback, and a warm 100-button grid resize 2.59 vs
3.02 µs. Hit testing among 40 buttons took 80.8 vs 113.2 ns. A bare row
append averaged 53.2 vs 316.0 ns. These cases show why the live tree,
signal retirement and full-frame tests should stay separate. Avoid
rewriting stable dispatch or the entire model to fix observer overhead.

## Method and limits

Windows 11 x64, Ryzen 7 5800X, MinGW GCC 13.1, Release -O3 with NDEBUG,
C++11 Qotik and C++17 drivers, Qt 6.9.3 MinGW, Segoe UI 14 px. The
extended drivers used shared libraries with debug line information.
The standard suite also ran against static Qotik. Each series excludes
trial zero and reports medians. Extended timing used 11 trials with a
25 ms minimum batch for ordinary cases. The one-shot loop had a 32 ms
minimum including setup, and a separate emission timer. The second suite
used nine trials for tab and edit-with-paint measurements. Stage memory
used 17 fresh launches, while the regular suite used nine. Profiling
ran separately from throughput measurements. Timings are wall-clock
observations for this machine and input, without latency guarantees.

Rendering targets were Direct2D/WIC images and premultiplied QImages.
The library and Qt can perform different amounts of work. The controls
above separate some of these costs. No macOS, Linux desktop, GPU window
presentation or display frame rate was measured. The local audit bundle
contains the drivers, trial CSVs, stack traces and symbol mappings.
