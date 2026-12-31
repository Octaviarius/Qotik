# Windows rendering follow-up

The [roadmap](Roadmap.md#stability-and-rendering-follow-up) continues the
[previous series](RenderingResults.md). The baseline has the rendering
code of `790f938` and the Task fix in `0931353`. Build 258 is `0fc6ad9`.
Tests used release DLLs on Windows x64, MinGW 13.1, Qt 6.9.3, Fusion,
Segoe UI at 14 pixels and a scale factor of one. The reference buffer
matched byte for byte after each change across 13 styles, four scales
and two passes. The glass window comparison remains excluded because
the two hosts had different visibility.

## Independent replay

Baseline Qotik, build 258 and Qt rotated order on each workload. Values
are medians of five process runs after one discarded trial. Each first
draw was timed in a fresh process. Warm field and scaling measurements
used 128 preparatory draws and a 140 ms sample. Values are microseconds
per operation, including the full frame for the caption rows.

| Workload | Baseline | Build 258 | Qt | Baseline / 258 |
|---|---:|---:|---:|---:|
| First field draw | 9,602.40 | 9,220.70 | 958.10 | 1.04× |
| Warm field | 115.38 | 89.99 | 42.79 | 1.28× |
| Short static field sample | 160.35 | 92.25 | 44.27 | 1.74× |
| Alternate two field values | 117.49 | 93.40 | 52.82 | 1.26× |
| Button face, one appearance | 3.87 | 4.54 | 2.07 | 0.85× |
| Button face, four appearances | 4.02 | 4.60 | 2.09 | 0.87× |
| Button face, five appearances | 18.88 | 4.59 | 2.08 | 4.11× |
| Button face, 40 appearances | 19.46 | 4.52 | 2.18 | 4.31× |
| Button face, 240 appearances | 106.39 | 105.34 | 2.14 | 1.01× |
| 40 buttons without captions | 170.52 | 208.79 | 166.56 | 0.82× |
| 40 buttons, one caption | 301.35 | 364.36 | 531.25 | 0.83× |
| 40 buttons, 32 captions | 295.34 | 369.34 | 538.25 | 0.80× |
| 40 buttons, 33 captions | 409.41 | 370.89 | 531.07 | 1.10× |
| 40 buttons, 40 captions | 423.36 | 374.23 | 531.99 | 1.13× |
| Repaint the same table cell | 68.47 | 1.43 | 19.76 | 47.80× |
| First solid image scale | 1,009.20 | 1,034.50 | 761.60 | 0.98× |
| Warm solid image scale | 2.19 | 2.17 | 34.00 | 1.01× |
| Repeat a patterned image | 5.61 | 5.61 | 38.36 | 1.00× |
| Repeat a translucent image | 5.64 | 5.63 | 40.50 | 1.00× |
| Rotate 27 output widths | 90.54 | 6.97 | 37.76 | 12.99× |
| Rewrite 74 stripes and scale | 225.95 | 162.41 | 119.35 | 1.39× |

## Per-change checks

These earlier samples compared each build to its immediate predecessor.
Run-to-run variation includes changes in host load. Use the independent
replay above to assess the total effect. Units are microseconds.

| Workload | Baseline | 254 | 255 | 256 | 257 | 258 |
|---|---:|---:|---:|---:|---:|---:|
| First field draw | 10,008.70 | 9,271.70 | 9,319.70 | 9,400.00 | 9,402.80 | 9,443.20 |
| Button face, one appearance | 4.68 | 4.87 | 5.42 | 5.49 | 4.58 | 4.58 |
| Button face, five appearances | 21.50 | 21.89 | 5.41 | 5.43 | 4.54 | 4.50 |
| Button face, 40 appearances | 22.24 | 22.30 | 5.43 | 5.41 | 4.53 | 4.83 |
| Button face, 240 appearances | 122.02 | 121.54 | 110.95 | 108.02 | 111.65 | 107.90 |
| 40 buttons, 40 captions | 467.55 | 490.32 | 616.41 | 605.53 | 371.84 | 365.60 |
| Repaint the same table cell | 89.95 | 90.06 | 89.69 | 1.43 | 1.46 | 1.44 |
| Short static field sample | 185.19 | 140.05 | 136.74 | 135.18 | 92.47 | 91.59 |
| Alternate two field values | 134.51 | 138.66 | 136.48 | 133.84 | 93.11 | 92.35 |
| Warm field | 146.53 | 130.99 | 131.85 | 133.50 | 89.28 | 90.92 |
| Rotate 27 output widths | 110.41 | 109.38 | 108.14 | 107.91 | 90.42 | 6.93 |
| Rewrite 74 stripes and scale | 244.62 | 245.44 | 243.35 | 246.37 | 227.88 | 160.57 |

- **FIRSTDRAW-254** shares an exact stroke between targets of the same
  Direct2D factory. An isolated pair of one- and two-pixel inner strokes
  on a new target fell from 5,927 to 144 µs once the contour was known.
  A new process still needs geometry intersections and font initialization.
  The first-draw difference in the replay is too small to claim a fix.
- **FACES-255** retains repeated native faces at their exact pixel positions.
  Five and 40 appearances benefit. One to four appearances and whole frames
  with up to 32 captions regressed. The 240-appearance stream still exceeds
  the cache. Button face time excludes the caption.
- **CELLPAINT-256** defers an aligned clip on a software target. An isolated
  clipped fill and frame each took under 1 µs. The unchanged delegate over
  a known opaque fill can reuse its last caption. A changing background
  or text still took about 87 µs in separate diagnostics. The repeated
  cell result does not predict scrolling performance.
- **FIELDPAINT-257** keeps 64 immutable short lines. Wrapped paragraphs
  remain independent. The time jump between 32 and 33 captions disappeared.
- **SCALING-258** reuses native results by source revision, position, size
  and background. Widths cycle from 221 to 247 at a height of 127. A stream
  of unique sizes cannot count on the same savings. Changed source pixels
  require a fresh upload and filtering, even when the allocation is reused.

### Field contents

This Qotik-only probe used the same 320 × 48 host. Cursor and selection
changes used a focused field. The last row uses a different value on
every operation. Times are in microseconds.

| Workload | Baseline | 256 | 257 | 258 |
|---|---:|---:|---:|---:|
| Empty field | 84.46 | 84.65 | 77.12 | 75.93 |
| Fixed text | 115.95 | 115.64 | 89.58 | 88.31 |
| Move caret | 151.83 | 120.23 | 94.59 | 93.85 |
| Change selection | 120.50 | 120.33 | 95.35 | 93.76 |
| Unique text | 156.72 | 151.70 | 140.54 | 139.50 |

## Memory and binaries

Median change in process private bytes during warm-up, in MiB. These
figures include native allocations and depend on allocator reuse.

| Button appearances | Baseline | Build 258 | Qt |
|---|---:|---:|---:|
| 1 | 5.57 | 11.23 | 0.04 |
| 4 | 6.04 | 3.42 | 0.14 |
| 5 | 1.43 | 4.92 | 0.14 |
| 40 | 3.40 | 3.52 | 1.51 |
| 240 | 15.71 | 15.00 | 6.77 |

Each target retains up to 64 native faces within 1 MiB of pixel data.
A software target can retain a single caption up to 64 KiB. The combined
upload and scaled-image budget is 5 MiB, including at most 4 MiB for
uploads and 32 scale entries. These limits exclude object overhead.

Sizes in KiB after stripping copies of each release DLL with the same tool.

| Library | Baseline | 254 | 255 | 256 | 257 | 258 |
|---|---:|---:|---:|---:|---:|---:|
| Core | 147.0 | 147.0 | 147.0 | 147.0 | 147.0 | 147.0 |
| Gui | 203.5 | 203.0 | 205.0 | 208.0 | 208.0 | 212.5 |
| Widgets | 432.0 | 432.0 | 431.5 | 431.5 | 431.5 | 431.5 |

## Fusion after the new controls

SMALLFACES-260 followed the four Widgets changes. The previous column
uses `85c0bbc` with those controls and the original five-use threshold.
The baseline, previous build, new build and Qt rotated in a separate
run with one discarded trial and five measured trials. Values are µs.
All 104 reference images matched before and after the change.

| Workload | Baseline | Previous | Build 260 | Qt |
|---|---:|---:|---:|---:|
| 40 buttons without captions | 165.15 | 207.58 | 175.80 | 165.79 |
| 40 buttons, one caption | 289.22 | 365.44 | 306.38 | 518.27 |
| 40 buttons, 32 captions | 288.63 | 372.00 | 304.93 | 507.91 |
| 40 buttons, 33 captions | 400.12 | 373.59 | 305.03 | 508.62 |
| 40 buttons, 40 captions | 422.39 | 371.33 | 305.11 | 513.85 |
| Button face, one appearance | 3.85 | 4.51 | 4.15 | 2.07 |
| Button face, four appearances | 3.99 | 4.50 | 4.15 | 2.09 |
| Button face, five appearances | 19.05 | 4.51 | 4.14 | 2.08 |
| Button face, 40 appearances | 19.16 | 4.54 | 4.19 | 2.14 |
| Button face, 240 appearances | 107.57 | 105.70 | 105.82 | 2.16 |
| First field draw | 9,232.90 | 9,462.00 | 9,330.80 | 960.60 |
| Warm field | 113.11 | 88.41 | 88.04 | 42.20 |

Seeing a face at another position now triggers early capture while the
cache has free slots. Each position retains its own pixels. A full cache
requires an exact repeat. The 64-entry and 1 MiB limits are unchanged.
The stripped Widgets DLL grew from 450 to 450.5 KiB. Median private
memory growth for 40 appearances increased from 4,488 to 4,748 KiB.

In a separate nine-run probe of 40 identical backgrounds, the median
first frame grew from 2.95 to 3.86 ms. The first five frames together
fell from 7.47 to 4.78 ms. Warm frames took about 170 µs in both builds.
The short samples with up to 32 captions still trail the initial baseline
by 5–7%. The 240-appearance stream remains an open performance issue.
