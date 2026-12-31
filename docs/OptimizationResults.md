# Optimization results for stages 1–8

The [performance audit](PerformanceAudit.md) identified two correctness
failures and several workloads with steep increases in cost. The
[roadmap](Roadmap.md) records the changes from `3e91909` through `c6d0d15`.
Each row compares a change with its immediate predecessor. Qt ran alongside
the new revision. Smaller times are better. Gains are ratios of medians.

| Stage | Change | Workload | Unit | Before | After | Qt 6.9.3 | Gain |
|---:|---|---|---|---:|---:|---:|---:|
| 1 | REFLOW-229 | Replace 1,024 lines, control | ms | 14.5 | 14.7 | 0.849 | — |
| 1 | VISIBILITY-230 | 40 buttons, control | ms | 1.027 | 1.039 | 0.515 | — |
| 2 | TREEROWS-231 | Append 2,048 roots to an attached tree | ms | 88.6 | 0.464 | 19.0 | 191.17× |
| 2 | TABWIDTH-232 | Append 256 tabs to a sized strip | ms | 246.5 | 1.966 | 16.2 | 125.36× |
| 3 | PARAGRAPHS-233 | Replace 1,024 lines and render | ms | 16.1 | 0.614 | 1.419 | 26.22× |
| 4 | FACE-234 | 40 buttons with the same caption | µs | 1040.0 | 327.0 | 510.3 | 3.18× |
| 5 | RETIRE-235 | Emit to 8,192 one-shot slots | µs | 15751.7 | 401.3 | 573.8 | 39.26× |
| 6 | WAKE-236 | Zero-delay timer, batch of 4,096 | ns | 453.1 | 165.8 | 190.1 | 2.73× |
| 7 | ADMISSION-237 | Scale a 513 × 256 image | µs | 229.1 | 167.7 | 39.8 | 1.37× |
| 7 | TEXTWIDTH-238 | Measure a caption, 33 repeating labels | ns | 7789.1 | 42.8 | 4603.2 | 182.06× |
| 8 | CELLS-239 | Repaint 24 × 16 in a 256-column table | µs | 210.4 | 141.3 | 19.0 | 1.49× |
| 8 | ROUTE-240 | Captured motion, depth 64 | ns | 1868.8 | 110.8 | 1917.6 | 16.87× |
| 8 | BLURAREA-241 | Repaint 32 × 32 between two panels | µs | 350.2 | 133.7 | 15.6 | 2.62× |
| 4 | REUSE-242 | Fusion face, five rotating appearances | µs | 455.1 | 20.9 | 2.091 | 21.78× |
| 2 | ROOTS-243 | Attach a populated tree with 2,048 roots | µs | 242.8 | 231.4 | 1253.6 | 1.05× |
| 2 | ROWKEYS-244 | Attach a populated tree with 2,048 roots | µs | 231.4 | 174.4 | 1270.2 | 1.33× |

## Interpretation

- **Correctness.** Blocking the editor's public signal leaves layout, caret
  and scrolling current. A hidden page measures its locally visible children.
  The first two timings monitor unrelated throughput. Regression tests
  establish correctness.
- **Model and tabs.** The incremental tree case uses one public append per
  row. A collapsed tree extends its root prefix. Expanded trees still rebuild
  their visible rows. Dense visible keys map directly to verified array slots.
  Reordered or sparse keys fall back to a hash table. A first cross-check
  showed a slowdown on attaching a preloaded model. ROOTS-243 and ROWKEYS-244
  target this case. `StringModel::appendRows` publishes a single insertion
  after committing a batch. Tab widths survive changes in selection and size.
  The later text width cache also benefits repeated construction of strips
  with identical labels.
- **Text editing.** Only the first character changes between two ASCII
  documents with repeated LF-terminated lines. Native layouts cover groups
  of up to 16 paragraphs. The editor retains the source to compare blocks,
  scans the input and draws the visible range and its neighbors. Complex
  text, CRLF, short input and non-ASCII text keep a single native layout.
  The result does not predict arbitrary Unicode editing performance.
- **Fusion.** These frames render to a software image. A tile requires a
  known opaque background, matching resolved colors, size and stroke,
  unmasked integral translation and an untouched clip equal to its bounds.
  The vector path handles other cases, including native windows. Four tiles
  can retain up to 512 KiB of source pixels per destination, plus uploads
  and backend allocations.
- **Core.** Single-shot timing excludes registration. Dense removal keeps
  dispatch order while compacting the mutable list in batches. Rebuilding
  a snapshot after mutations remains linear. Scheduling 4,096 zero-delay
  timers before processing now requests one wake. The timer benchmark
  includes enqueue and delivery. Qt uses a queued call at zero delay.
- **Resource limits.** Bitmap uploads share a 4 MiB pixel budget across
  up to eight entries per target. The separate width cache retains up to
  512 exact strings of at most 64 bytes for the last measured font. A scalar
  width hit does not imply that a shaped layout for drawing is cached.
- **Partial work.** Table column intervals use the same floor boundaries
  as hit testing. Mouse motion includes one ancestor walk in Qotik. The
  Qt control maps the position and sends an event to a known recipient.
  The gap test uses real Win32 paint events in Qotik and an offscreen
  QWidget with translucent panels in Qt. Qt does no backdrop blur. These
  last two controls measure different event paths and have limited comparability.

## Cache pressure and event latency

A separate run cycled 40 clipped Fusion faces on an 800 × 500 image.
The initial tile cache repeatedly allocated WIC images above four distinct
keys. REUSE-242 waits for 16 prior uses of a resident key before allocating
a tile. Times below are per face. The first column uses PARAGRAPHS-233.

| Variants | Vector, µs | Immediate cache, µs | Deferred cache, µs | Qt, µs |
|---:|---:|---:|---:|---:|
| 1 | 20.81 | 4.58 | 4.63 | 2.07 |
| 4 | 21.05 | 4.68 | 4.71 | 2.09 |
| 5 | 20.96 | 455.12 | 20.90 | 2.09 |
| 40 | 107.94 | 449.01 | 107.06 | 2.13 |

The width tests below use 4,096 requests, a deterministic shuffle and
mixed English and Cyrillic captions. The sequential stream has no repeats
within a batch. The cache primarily benefits workloads with reuse.

| Width trace | Before, ns | Final, ns | Qt, ns |
|---|---:|---:|---:|
| random32 | 114.9 | 46.1 | 6326.9 |
| random256 | 5486.6 | 58.4 | 6359.0 |
| random1024 | 6023.8 | 3679.3 | 6333.2 |
| stream4096 | 6119.6 | 6264.5 | 6360.2 |

## End-to-end cross-check

A further run interleaved binaries built from the original and final
sources and the same Qt installation. This reduces the impact of
temperature and background load across a long sequence of builds.
The tree and tab workloads include repeated identical labels across
iterations. The warm results depend on reuse across instances.

| Workload | Unit | Original | Final | Qt | Gain |
|---|---|---:|---:|---:|---:|
| Append 2,048 roots to an attached tree | ms | 86.9 | 0.450 | 18.8 | 193.29× |
| Attach a populated tree with 2,048 roots | µs | 220.2 | 258.1 | 1247.8 | 0.85× |
| Append 256 tabs to a sized strip | ms | 243.6 | 0.050 | 16.3 | 4909.21× |
| Replace 1,024 lines and render | ms | 16.0 | 0.584 | 1.413 | 27.40× |
| 40 buttons with the same caption | µs | 908.8 | 287.1 | 510.1 | 3.17× |
| Emit to 8,192 one-shot slots | µs | 15814.4 | 472.6 | 611.0 | 33.46× |
| Zero-delay timer, batch of 4,096 | ns | 450.8 | 174.0 | 185.9 | 2.59× |
| Scale a 513 × 256 image | µs | 204.7 | 140.3 | 34.1 | 1.46× |
| Measure a caption, 33 repeating labels | ns | 7885.2 | 41.6 | 3953.4 | 189.49× |

### Timer delivery under contention

Four producer threads submitted zero-delay timers to one receiver on the
main event loop. Each producer waited after 64 submissions. After eight
warm-up batches per producer, each process recorded 32,768 delays from
submission to callback entry. The table shows medians of 15 process
percentiles, comparing RETIRE-235 with the final build.

| Percentile | Before, µs | Final, µs | Qt, µs |
|---|---:|---:|---:|
| p50 | 5.0 | 5.0 | 71.1 |
| p95 | 28.6 | 31.4 | 91.8 |
| p99 | 104.7 | 106.4 | 122.6 |

### Tree attachment variability

Preloaded tree construction was sensitive to the run. The 2,048-row
case took 174 µs in the last per-change run and 258 µs in the interleaved
suite. This scenario includes creating the model and appending the rows
before attaching the view. As a further check, the same workloads ran
alone on one logical processor, using 15 fresh processes per binary after
warm-up and an 80 ms minimum per sample.

| Rows loaded before attachment | Original, µs | Final, µs | Final range, µs | Qt, µs |
|---:|---:|---:|---:|---:|
| 512 | 67.4 | 35.8 | 34.5–37.6 | 598.1 |
| 2048 | 210.4 | 128.3 | 124.3–131.7 | 1367.2 |

Keep preloaded construction in the regression suite. The large speedup
for inserting rows into an attached tree does not apply to this case.

## Measurement limits

The final test matrix passed 601 test executions across MinGW Debug
static (149), MinGW Release shared (151), MSVC Release static (150)
and MSVC Release shared (151). The static MSVC controls example also
passed its smoke and rendering checks.

Windows x64, MinGW 13.1, shared Release builds with `-O3 -DNDEBUG`,
C++11 library and C++17 drivers, Qt 6.9.3, Fusion, Segoe UI at 14 px.
Each throughput comparison uses one warm-up and five measured process
launches per library with alternating order. Retain the same viewport,
font, workload, compiler and build mode when comparing runs.

Each implementation passed a separate comparison with the original pixel
buffer for 13 styles at 100%, 125%, 150% and 200% scale, twice each. The
fixture covers two buttons, a checkbox, a field and images. Additional
tests compare hot Fusion tiles and editor layout with their uncached
paths. These fixtures sample rendering states. They do not cover every
possible scene, GPU presentation or other operating systems.

The remaining gaps include scaling images, partial table rendering, short
documents and unique Fusion faces. The numbers describe these specific
operations on one host. They should not be combined into one framework
speedup. Rebuild consumers because widget layouts, virtual methods and
signal template storage changed.
