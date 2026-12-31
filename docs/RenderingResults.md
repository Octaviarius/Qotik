# Rendering and text performance

The [second series](Roadmap.md#remaining-rendering-and-text-costs) starts
at `4bad5b0`, after the [first eight stages](OptimizationResults.md), and
ends at `790f938`. These are Windows x64 measurements. Each row times one
operation. Lower times are better. A ratio above 1 indicates a speedup.

## Independent comparison with Qt 6.9.3

The initial and final Qotik binaries and Qt ran in rotating order.
These measurements are separate from the runs used to evaluate changes.

| Workload | Before, µs | After, µs | Qt, µs | Before / after |
|---|---:|---:|---:|---:|
| Empty software painting session | 17.3 | 0.044 | 0.286 | 393.02× |
| Opaque fill, 800 × 500 | 98.8 | 22.3 | 14.9 | 4.43× |
| Opaque fill, 1,600 × 1,000 | 122.7 | 116.0 | 60.8 | 1.06× |
| Scale the same solid 513 × 256 image | 161.0 | 2.295 | 40.0 | 70.16× |
| Repeated patterned image on a solid background | 107.6 | 5.569 | 43.1 | 19.31× |
| Repeated translucent image on a solid background | 108.9 | 5.625 | 45.4 | 19.36× |
| Change the output width on each draw | 107.3 | 107.1 | 43.3 | 1.00× |
| Regenerate 74 stripes and scale the result | 458.0 | 241.4 | 110.8 | 1.90× |
| Repaint one cell in a wide table | 141.5 | 90.6 | 19.5 | 1.56× |
| Redraw a static text field | 163.8 | 187.5 | 42.8 | 0.87× |
| Change the field text and redraw | 162.7 | 133.9 | 51.4 | 1.22× |
| ASCII, 6 lines | 46.4 | 46.9 | 39.9 | 0.99× |
| ASCII, 32 lines | 228.9 | 34.7 | 68.6 | 6.59× |
| ASCII, 256 lines | 230.8 | 120.3 | 200.7 | 1.92× |
| Cyrillic, 6 lines | 42.0 | 42.5 | 39.0 | 0.99× |
| Cyrillic, 32 lines | 405.5 | 32.0 | 56.9 | 12.67× |
| Cyrillic, 256 lines | 3,168.3 | 115.7 | 203.3 | 27.37× |
| Switch between two 32-line versions | 242.2 | 0.676 | 58.8 | 358.20× |
| Edit and repaint 32 lines | 599.7 | 289.2 | 557.3 | 2.07× |
| Fusion button face, one appearance | 4.630 | 4.635 | 2.075 | 1.00× |
| Fusion button face, four appearances | 4.700 | 4.700 | 2.077 | 1.00× |
| Fusion button face, five appearances | 21.2 | 20.9 | 2.079 | 1.01× |
| Fusion button face, 40 appearances | 106.6 | 21.4 | 2.148 | 4.99× |
| Render a frame of 40 buttons with 40 captions | 457.7 | 467.0 | 513.6 | 0.98× |

The ASCII and Cyrillic cases cycle through 80 documents. Each change replaces
the first line in a 360 × 160 editor, with a trailing line break. They use
`TextEdit::setText` and `QPlainTextEdit::setPlainText` without painting.
Switching between two versions exercises a separate undo-like case. Reusing
one previous layout explains its unusually low cost.

The Fusion face driver paints 40 button backgrounds per frame and
reports the frame cost divided by 40. Moving from four to five distinct
appearances exceeds the four-entry tile cache. The full-frame case
varies button captions while keeping their backgrounds identical.

The patterned image is 513 × 256. It scales to 241 × 127 on a 320 × 168
target. The variable-width case cycles through widths 221–247. The changing
source case includes generating pixels. The repeated cases measure reuse of
an identical native resampling result, including its background where needed.
A changed revision, different output rectangle or incompatible paint state
forces the normal rendering path. Each software destination retains at most
one scaled region of 262,144 pixels (1 MiB).

## Each change against its predecessor

Each row uses the immediately preceding Qotik build as the baseline and
the Qt run alongside the new build. Controls for retention and invalid
inputs track the cost of the safeguards. Timing fluctuates across launches.

| Workload | Before, µs | After, µs | Qt, µs | Before / after |
|---|---:|---:|---:|---:|
| RASTER-245 · Opaque fill, 800 × 500 | 93.7 | 22.1 | 14.9 | 4.24× |
| RESAMPLE-246 · Repeat the patterned image | 108.3 | 5.537 | 42.5 | 19.55× |
| INTERIOR-247 · Partial table repaint | 139.2 | 88.9 | 19.1 | 1.57× |
| SHORTTEXT-248 · ASCII, 32 lines | 226.6 | 34.1 | 53.5 | 6.65× |
| CYRILLIC-249 · Cyrillic, 256 lines | 3,094.5 | 113.6 | 201.5 | 27.23× |
| BRUSHES-250 · 40 Fusion appearances | 108.0 | 19.2 | 2.140 | 5.61× |
| PATCHES-251 · Regenerate pixels and scale | 413.9 | 239.6 | 111.1 | 1.73× |
| FIELDS-252 · Change text and paint | 161.8 | 117.2 | 51.8 | 1.38× |
| RETENTION-253 · 40 appearances, retention control | 19.2 | 18.8 | 2.112 | 1.02× |
| 14f919d · Rectangle bounds control | 222.5 | 243.1 | 112.1 | 0.92× |
| 790f938 · Stroke width control | 21.3 | 21.4 | 2.170 | 1.00× |

## First draw and steady state

A separate driver ran each workload in a fresh process. The first draw
excludes application, widget and image construction. The timed steady
state starts after another 128 draws and runs for at least 140 ms. These
are medians of seven launches per binary after one warm-up launch.

| Workload | Before, µs | After, µs | Qt, µs | Before / after |
|---|---:|---:|---:|---:|
| Static field, first draw | 9,540.8 | 9,570.3 | 949.0 | 1.00× |
| Static field, steady state | 159.9 | 131.1 | 42.6 | 1.22× |
| Solid image, first scale | 668.0 | 998.8 | 791.5 | 0.67× |
| Solid image, steady state | 160.5 | 2.193 | 39.6 | 73.21× |

The shorter 25 ms field test above regressed even though the longer
steady-state test improved. The short run includes the cost of admitting
a repeated field into the tile cache. Four tiles share a 512 KiB source
pixel budget per destination with Fusion buttons. Only the background
and border of the field are reused. The text, selection and caret stay
live. Reuse requires matching colors, geometry, state-dependent appearance
and a known background.

## Profiling and limits

- In the alternating editor test, 1,420 of 1,696 original samples stopped
  in DirectWrite or TextShaping. After reuse, 1,207 of 1,684 stopped in
  the widget library. For the empty software session, 997 of 1,684
  original samples stopped in D3D11 or its software rasterizer. Deferring
  the native draw avoids that submission. Sampling ran separately from timing.
- Text layout reuse is limited to printable ASCII, LF and U+0400–U+045F.
  Complex scripts, combining marks, CRLF and bidirectional text keep a single
  native layout. The previous document is eligible only up to 4,096 bytes
  and 32 blocks. Rebuild clients because the private size of `TextEdit` changed.
- The partial table test clips to 24 × 16 in a 256-column table and checks
  one delegate paint per iteration. In a separate large-target probe a flat
  fill alone took 50 µs, compared with 64 µs for the clipped table. The
  native submission cost remains significant even for tiny regions.
- Brush and inner stroke caches keep 16 entries before expanding to at most
  64 on proven reuse. Up to 48 recently evicted keys are tracked separately.
  The stroke key includes both band widths. An isolated admission test with
  130 distinct widths of one path stayed at 16 entries after the correction.
  A repeating set of 40 contours with two widths stayed at 40.
- With 240 changing appearances, the median increase in process private
  bytes per extra target fell from 2.78 to 1.04 MiB at RETENTION-253.
  This probe allocated 12 images, warmed one and measured the incremental
  cost of rendering to the other 11. Each image saw 12 frames of 40 faces.
  Driver allocations are included. Single-target results varied in both
  directions, so this is a workload-specific estimate.
  One face in that stream took 104.8 µs before and
  104.7 µs after the retention change, against
  2.133 µs with Qt. Streaming unrelated shapes still
  incurs native geometry construction.
- The window damage test uses a visible Qotik window and a hidden Qt
  widget with translucent panels and no blur. Captured input also uses
  different routing in Qt. Both are diagnostics and are excluded from the
  headline comparison.

## Verification

MinGW 13.1, shared Release libraries, `-O3 -g1 -DNDEBUG`, C++11 library,
C++17 drivers, Qt 6.9.3, Fusion and Segoe UI at 14 px. The main suite
uses 71 scenarios, one warm-up and five measured process launches per
implementation, alternating order. Tables report medians. Use individual
scenarios to assess tradeoffs.

Each benchmark build matched the reference pixels in 104 renders covering 13 styles,
four scale factors (100%, 125%, 150%, 200%) and two passes. Separate tests
exercise cache invalidation, nonfinite bounds, alpha, fractional clips,
cursor positions and IME.

The initial verification run encountered a `core.Task` failure on MinGW
Debug. The subsequent suite at `0931353` passed all 601 test
executions across MinGW Debug static (149), MinGW Release shared
(151), MSVC Release static (150) and MSVC Release shared (151).
Each configuration included `core.Task` and the controls gallery smoke
and rendering checks. A separate static CRT build of ControlsExample
passed both checks. All 48 runs of TaskTest and 40 isolated stress runs
passed after the fix. Each isolated run repeated the 1,000-task workload
20 times. These runs cover Windows. Linux and macOS still
need native verification.
