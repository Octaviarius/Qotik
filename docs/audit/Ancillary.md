# Auxiliary code and verification

[Measurements and implementation order](../PerformanceAudit.md)

At `9c35edb` the tracked tree has 158 C++ files outside library sources.
They comprise six benchmark files (881 lines), six examples (1,139 lines)
and 146 test or fixture files (9,022 lines). The last number includes
headers and module providers. It is a file count. The review checked test
names against their CMake lists, inspected fixture types and reviewed
the measurement boundaries and the higher-risk verification paths. This
is a source review. The CI workflow describes configured coverage only.

## Priorities for reliable optimization decisions

1. **Separate correctness from timing.** Keep reference-pixel comparisons
   outside the timing window. In `examples/ControlsExample.cpp:261–411`,
   `Showcase::verify` renders a fresh image for each style, page and scale.
   For 13 styles, 11 pages and four scales that is 572 renders. The test
   examines four lines of the exterior guard band and looks for variation
   at two-pixel strides within selected bounds. A one-pixel overflow next
   to the boundary can escape this check. A border alone can satisfy the
   variation test even when a caption is missing. Pages 6–9 use the page
   itself as the sample for their contents. Add adjacent guard pixels and
   per-control checks for these pages. Render changed states repeatedly
   to the same target to expose stale caches. Compare focused, hovered,
   disabled and clipped controls with their corresponding references.
2. **Price the whole operation, then isolate each phase.** Preserve the
   current throughput cases. Add separate cold setup, warm steady state,
   invalidation, teardown and tail-latency rows. The mixed Qt comparison
   uses one process and switches library order. Compare runs with equal
   payloads, connection policy, receiver lifetime and producer count.
   Treat timer, queue, blocking call and migration cases independently.
   Exclude concurrent compiler, gallery and test runs from measurements.
3. **Check the executable actually loaded.** The shared Windows targets
   copy DLLs on post-build steps in `widgets/CMakeLists.txt:59–64` and
   `examples/CMakeLists.txt:10–32`. A dependency rebuilt without relinking
   the consumer can leave an earlier copy in the executable directory.
   The existing MinGW and MSVC shared Release copies under widgets and
   examples matched the corresponding module binaries by SHA-256 during
   this review. Still record loaded module paths and hashes per run.
   `cmake/CheckPackage.cmake` reuses per-configuration prefixes. Use a
   fresh staging prefix and consumer build when checking removed files
   or optional components.
4. **Make regressions reproducible.** Only the Core comparison driver is
   tracked among the direct Qotik versus Qt benchmarks. A report from
   ignored work directories needs the exact source bundle, configuration,
   machine details and raw trials. Keep low-noise operation counts and
   scaling assertions in functional CI. Run timing thresholds on a
   dedicated idle host with repeated alternating builds.

## Benchmark algorithms and boundaries

| Driver or helper | What it observes | Risk and next control |
|---|---|---|
| `core/benchmarks/Comparison.cpp:13–119`, Source | A QObject emits unsigned values and Qotik emits the same argument. A ready barrier starts senders. The measured duration includes their completion and join. | Division by total sends gives aggregate cost per emission. Multiple slots run per emission. Add per-receiver completion percentiles and a large value parameter. |
| `Comparison.cpp:120–257` | The worker processes 60,000 queued or 4,000 blocking deliveries. A blocking barrier verifies drain. Each move uses a synchronous call on the current owner thread. | A migration timing includes marshalling and acknowledgement. Keep a no-move round-trip control and a separate backlog test. |
| `SignalBenchmark.cpp:22–99` | Stable listeners and a thread-local count for 0, 1, 8 and 32 slots. The worker case uses default Auto delivery and a final barrier. | The mixed comparison uses explicit queued delivery. Keep the policy in the row label and check the barrier return. Include churn and mass expiry. |
| `QueueBenchmark.cpp:55–194` | The submission thread counts scalar allocations after warm-up. A second test repeatedly moves one receiver between two idle loops for at least 25 ms before draining. | The varying backlog leaves receiver cardinality almost fixed. Add many independent trees, scheduled receivers and an active consumer. |
| `Allocation.h:10–80`, Header and `MemoryBenchmark.cpp:12–46` | A max-aligned size prefix supports scalar new and delete counters. Peak and retained requested bytes are deltas after setup. | Prefix bytes, allocator metadata, external DLLs and native graphics memory are excluded. Over-aligned allocation paths can bypass this hook. Use separate process-commit and native-allocation measurements. |
| `TaskBenchmark.cpp:53–132` | Measures immediate completion, pending coroutine batches, manual-loop yields and worker switches. Single-threaded counters stop before creating workers. | The first allocation size does not establish coroutine frame size. Keep the full live-byte delta and use allocation call sites to identify frames. |

## Test-only types and stress coverage

- **Core, 24 files.** NoDefault, MoveOnly, CopyOnly and Fixed test
  constructor restrictions at compile time. Access is the flag fixture.
  The Receiver types in Context, Delivery and Signal distinguish tracked
  object routes from ordinary weak receivers. In
  `core/tests/MigrationStress.cpp:18–74,234–289`, Results owns atomic
  delivery masks and counters. Receiver checks exclusivity, affinity,
  duplicate delivery and per-sender ordering. Sender throttling and
  deliberate yields make this a stress oracle. Measure throughput in a separate
  run. Add deadlines and progress diagnostics to spins before join,
  including `DeliveryTest.cpp:219`. Queue and Schedule compare randomized
  fixed-seed operations against reference state. Retain the current seeds
  and publish any additional failing seeds. Root and Provider fixtures
  exercise registration across a module boundary.
- **Gui, 38 files.** Backdrop's Host and the Window-derived Probe classes
  exercise native events, DPI conversion, text, gradient and image
  drawing, painter targets, input methods and repaint. DpiTest injects
  a 144-DPI message and verifies mouse conversion. Add a real transition
  across displays for native device lifecycle coverage. ClipboardTest
  deliberately rejects invalid text before touching the user's clipboard.
  FileDialogTest checks rejection paths. Test successful clipboard and
  dialog interactions only in an isolated desktop fixture.
- **Widgets, 84 files.** Host mostly exposes protected event handlers.
  Probe subclasses count calls, inspect styles, supply sizes or capture
  bounds, clipping, damage, focus, capture and selection. Editor, Tabs
  and Question expose protected input routes. Direct handler tests omit
  native input queueing and OS text composition. Custom records the
  delegate's last model value. Fill arranges child geometry. Slope,
  Half, HalfStyle and Wide vary shape or visual bounds. Parent checks
  painting outside child geometry. Preserve these extension points in
  any fast path. The Handle constant in PickingTest belongs to an
  anonymous enum with PartId as its underlying type.
- **Rendering oracle cost.** `widgets/tests/ThemeTest.cpp:39–191`
  compares normal and selected tabs, inspects scrollbar parts and
  compares complete button fingerprints across styles. Distinctness
  costs up to O(styles² × pixels) and cannot establish similarity to
  a reference OS. `gui/src/windows/Image.cpp:232–242` calls WIC
  CopyPixels for each pixel read. For large suites, batch the readback
  in test code and use a digest to select candidates for byte comparison.
  Keep correctness checks separate from render throughput.

## Examples and build policy

- Baseline and TimerExample measure the size of a minimal program and
  one queued timeout. TaskExample awaits a worker delay and returns a
  value to the main loop. These examples check integration and lifetime.
- GuiExample's ShapeWindow exercises paths and hit testing. WidgetsExample's
  Backdrop, Options and Showcase exercise custom painting, palette changes,
  enabled state and style-specific hit testing. ControlsExample's separate
  Showcase also checks editing one shared model across views and scrollbar
  visibility after resizing. Its gallery timeout is 90 seconds.
- `.github/workflows/Core.yml` runs on main pushes and manual dispatch.
  Its compiler matrix varies consumer standards. The library baseline
  stays C++11. Shared builds are attached to the C++20 matrix entries.
  The Linux sanitizer jobs cover the portable subset. Windows adds the
  native backend and Widgets. `gui/CMakeLists.txt:42–47` registers only
  Paint, Color, Geometry and Module on non-Windows platforms.
- `core/CMakeLists.txt:39–105` makes comparisons opt-in and benchmark
  binaries excluded from the default build. CTest passes do not imply a
  benchmark ran. The normal presets use Ninja, tests and static linkage.
- The size job gates TimerExample and QotikCore only. `cmake/CheckSize.cmake`
  reports the difference from Baseline but limits total example size.
  `QotikSymbols.cmake` and `SplitSymbols.cmake` keep the original static
  archive for linking and measure a stripped copy on non-MSVC builds.
  Report stripped runtime, link archive and symbol files independently.
  `CheckSymbols.cmake` inspects sections for GNU debug links when objdump
  is available. The other symbol formats receive a nonempty-file check.
  Add a known-address symbolization probe before relying on profiling
  output from a different toolchain.
