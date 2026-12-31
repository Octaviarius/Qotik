# Benchmarks

The [Windows rendering follow-up](RenderingFollowUp.md) compares builds
254–258 with the previous baseline and Qt, including memory and DLL sizes.

See [rendering and text results](RenderingResults.md) for the follow-up
measurements of software images, fields, tables and editor updates.

See [optimization results for stages 1–8](OptimizationResults.md) for the
per-change comparisons with Qt 6.9.3 and the final cross-check.

These measurements describe one Windows x64 machine. Use the same build,
number of producers and workload when comparing runs. The signal argument
is an unsigned integer. Each slot adds the value to a counter. Real callback
work, payload copies and the length of the existing queue can change the
results substantially.

## Qotik before and after snapshot caching

The same SignalBenchmark source ran with the core from `9aaa1bf` and
`21bd539` using MinGW 15.2, Release and static linkage. Each row is the
median of seven runs after warm-up, alternating the order of the binaries.
The new build includes receiver migration. Stable subscription lists reuse
one immutable snapshot until a subscription is added or removed.

| Mode | Producers | Slots | Before, ns | After, ns |
|---|---:|---:|---:|---:|
| Direct | 1 | 1 | 43.43 | 15.97 |
| Direct | 1 | 8 | 108.70 | 66.30 |
| Direct | 1 | 32 | 372.38 | 236.54 |
| Direct | 4 | 1 | 68.33 | 30.79 |
| Direct | 4 | 8 | 175.23 | 122.50 |
| Direct | 4 | 32 | 554.06 | 94.75 |
| Auto across threads | 1 | 1 | 454.75 | 406.35 |

## Queue allocations and transfers with a backlog

Build the optional static [QueueBenchmark](../core/benchmarks/QueueBenchmark.cpp)
with MinGW 15.2, C++11 and Release flags. The same driver ran against
`60b8ce9` and `02c0f54`. The numbers are medians of nine runs
after warm-up, alternating the order of the binaries.

```sh
cmake --preset release
cmake --build --preset release --target QueueBenchmark
build/release/core/QueueBenchmark
```

The allocation counter replaces scalar C++ `operator new` in the benchmark
executable only. It counts calls on the submitting thread while queuing
100,000 integer signals after an initial dispatch. Both loop and object
subscriptions fell from 300,000 to 25,012 requests, or 3.00 to 0.25012
per delivery. The counter measures allocation calls. Peak memory and allocated
bytes were outside this test. Large captures and different standard libraries may allocate more.

| Ready jobs | Jobs belonging to receiver | Before, ns/move | After, ns/move |
|---:|---:|---:|---:|
| 1,000 | 1,000 | 3,119.38 | 38.27 |
| 1,000 | 250 | 1,713.63 | 38.27 |
| 100,000 | 100,000 | 501,708 | 38.26 |
| 100,000 | 25,000 | 472,908 | 38.78 |

The driver moves one receiver back and forth between idle loops for at
least 25 ms per case. The mixed case starts with one receiver job followed
by three unbound tasks. Only the receiver jobs change loops. Both queues
drain after timing and the driver checks order and counts. This isolates
the cost of moving ready work. There are no pending timers, competing
consumers or thread handoffs in this measurement.

The [queue test](../core/tests/QueueTest.cpp) also checks 30,000 randomized
operations against a simple list model. Four producers build a backlog of
100,000 calls, followed by 1,001 transfers before dispatch. The test stops
the old loop and verifies the sequence from each sender on the new worker.

## Receiver schedules and growing queue blocks

The extended QueueBenchmark ran with the core from `02c0f54` and the
current core under the same static build settings. Each row is the median
of nine runs after one warm-up, alternating the two executables. The
first four cases use context-bound zero-delay single shots. Both loops
stay idle until the measurement ends, so all callbacks remain scheduled.
In the one-timer cases a second receiver owns all the other timers.

| Pending work | Entries | Entries moved | Before, ns/move | After, ns/move |
|---|---:|---:|---:|---:|
| Timers | 1,000 | 1 | 3,576 | 51.04 |
| Timers | 1,000 | 1,000 | 70,759 | 49.92 |
| Timers | 100,000 | 1 | 963,241 | 51.96 |
| Timers | 100,000 | 100,000 | 28,609,800 | 49.50 |
| Ready jobs | 1,000 | 1,000 | 38.72 | 40.58 |
| Ready jobs | 1,000 | 250 | 38.91 | 40.28 |
| Ready jobs | 100,000 | 100,000 | 38.72 | 40.05 |
| Ready jobs | 100,000 | 25,000 | 38.53 | 40.31 |

The timer index transfers one schedule per receiver. Its cost still depends
on how many distinct receivers have schedules in the two loops. These
figures exclude timer creation, callback dispatch and worker handoffs.
Moves with only ready work cost about 1–2 ns more in this run.

Both queue allocation cases fell from 25,012 to 6,258 requests per 100,000
integer signals, or 0.06258 requests per delivery after the change.

## Queue memory

The static [MemoryBenchmark](../core/benchmarks/MemoryBenchmark.cpp) records
the increase in live bytes requested through scalar C++ `operator new` while
queuing integer signals on one thread. The baseline includes the loop,
receivers, signals and connections. The peak includes first-use subscription
snapshots. It excludes measurement headers, allocator overhead and other
process memory. The driver checks the number of deliveries after draining.

```sh
cmake --build --preset release --target MemoryBenchmark
build/release/core/MemoryBenchmark
```

All three runs produced identical counts with MinGW 15.2 and static Release
builds. The baseline implementation is `7dd215f` with a deque per queue.
The current implementation uses growing blocks.

| Receivers | Jobs each | Peak before, bytes | Peak after, bytes | Reduction |
|---:|---:|---:|---:|---:|
| 10,000 | 1 | 6,451,064 | 2,691,064 | 58.3% |
| 10,000 | 2 | 6,451,064 | 4,131,064 | 36.0% |
| 10,000 | 4 | 10,611,064 | 6,611,064 | 37.7% |
| 10,000 | 8 | 14,771,064 | 11,171,064 | 24.4% |
| 10,000 | 16 | 23,091,064 | 19,891,064 | 13.9% |
| 1 | 100,000 | 10,728,240 | 10,525,320 | 1.9% |

After draining the single large queue, retained bytes above baseline fell
from 328,240 to 3,488. With 10,000 receivers, the cached connection
snapshots and heap index remain live. Both versions retained about 691 kB.

## Coroutine scheduling

Build `TaskBenchmark` with the static Release preset. The driver requires
C++20 and the library uses C++11. These are medians of nine pairs on MinGW
15.2 after a warm-up pair, alternating the order. The same driver ran on
`2c37df0` and the optimized implementation.

| Measurement | Before | After |
|---|---:|---:|
| Immediate task and result, ns | 124.56 | 87.59 |
| Allocations per immediate task | 3 | 2 |
| Peak bytes for 100,000 waiting tasks | 62,525,264 | 56,925,264 |
| Allocations per waiting task | 6.063 | 4.063 |
| Yield to the same loop, ns | 230.98 | 179.71 |
| Allocations per yield | 3.00 | 1.00 |
| Switch between two workers, ns | 1,238.2 | 939.7 |

The first allocation for the single-suspension integer coroutine was 128
bytes in both builds. This is the frame allocation for this compiler and
function. The total includes result state, cancellation and pending callbacks.
The vector of task observers was reserved before counting. Scalar allocation
counters are active in the single-thread tests only. These tests run 100,000
operations. The worker case times 10,000 alternating posts including the
final result wait. Scheduling noise affects the worker measurement.

The loop shares the continuation's allocation with its callback. Immediate
results avoid allocating a stop state. When the library supports C++20
atomic waiting, blocking observers wait directly on the completion flag.

## Qotik and Qt Core

The optional [comparison](../core/benchmarks/Comparison.cpp) runs both
libraries in one process. This run used the Qt 6.9.3 MinGW x64 kit, GCC
13.1, Release (`-O3 -DNDEBUG`) and shared libraries. The driver uses C++17
for Qt 6. The Qotik library still builds in C++11. This setup differs from
the static comparison above.

Each value is the median of ten runs after one warm-up run. The order of
libraries alternates. The metric is elapsed nanoseconds divided by the total
number of operations across all producers. Lower is better. With concurrent
producers the metric describes aggregate throughput. It cannot predict how
long a particular sender waits or the tail latency of an individual call.

| Mode | Producers | Slots | Qt, ns | Qotik, ns |
|---|---:|---:|---:|---:|
| Direct | 1 | 1 | 29.67 | 16.97 |
| Direct | 1 | 8 | 127.44 | 97.82 |
| Direct | 1 | 32 | 467.85 | 375.99 |
| Direct | 4 | 1 | 137.84 | 38.85 |
| Direct | 4 | 8 | 882.13 | 109.70 |
| Direct | 4 | 32 | 3232.19 | 114.54 |
| Queued | 1 | 1 | 302.89 | 321.95 |
| Queued | 4 | 1 | 631.05 | 263.92 |
| BlockingQueued | 1 | 1 | 48590.55 | 13202.90 |
| BlockingQueued | 4 | 1 | 13452.20 | 2987.82 |
| Move and acknowledge | 1 | 0 | 51502.10 | 14269.05 |

- Direct delivery shares one signal across all producers. Each run emits
  200,000 times and validates thread-local counters before the senders exit.
- Queued delivery sends 60,000 messages to one worker. A final synchronous
  call drains prior work. BlockingQueued runs 4,000 times. Both validate the
  final count. The single-producer ranges overlap (Qt 274–343 ns and Qotik
  297–343 ns). With four producers, Qotik measured 246–288 ns and Qt
  measured 605–669 ns. The previous Qotik medians on the same kit were
  326.66 ns with one producer and 277.03 ns with four.
- The transfer case moves an idle receiver 4,000 times between two workers.
  A coordinator posts a synchronous request to the current owner. The cost
  includes two thread handoffs. Measuring a receiver with a backlog would
  require specifying the number of pending messages and deadlines.
- Keep the Qt kit and the Qotik DLL on the runtime search path. To reproduce
  the test, select the matching compiler, set `CMAKE_PREFIX_PATH` to the Qt
  installation and run the commands below. The optional target requires
  `BUILD_TESTING=ON`, which is enabled by the release preset.

```sh
cmake --preset release -B build/comparison -DQOTIK_COMPARE_QT=ON -DBUILD_SHARED_LIBS=ON
cmake --build build/comparison --target Comparison
build/comparison/core/Comparison
build/comparison/core/Comparison reverse
```

## Concurrent transfer stress

The [stress test](../core/tests/MigrationStress.cpp) uses eight senders, eight
worker loops, four movers and 24 receivers. Each of the following seeds ran
100,000 rounds per sender on Windows with MinGW 15.2 in Release mode.

```text
42 81723 19937 777777 1000000007 4294967295 3947291 601307
```

All 19,800,000 expected deliveries passed the checks described in
[Architecture](Architecture.md#concurrent-migration-stress-test). There
were 1,665,633 confirmed changes of destination, plus 585,079 successful
requests on receivers with competing movers. The latter can include requests
for the current destination. The remaining 567,790 requests were rejected
while receivers were busy. No retries were needed to preserve queued work.

Separate GCC 13.3 runs under Ubuntu 24.04 in WSL checked 148,504 deliveries
with ThreadSanitizer and 618,760 with AddressSanitizer and UBSan. No diagnostic
was reported during these runs. Random testing covers a subset of possible
thread schedules.

## GUI performance on Windows

See the [performance audit](PerformanceAudit.md) for the follow-up profiles,
scaling limits, proposed experiments and source catalog.

The [performance priorities](Roadmap.md#performance-priorities) were measured
on Windows 11 x64 (build 26100), Ryzen 7 5800X, MinGW GCC 13.1, Release
(-O3, NDEBUG). The drivers used C++17 and shared libraries. Qotik used
C++11 with newer MinGW 15.2 Direct2D and Windows Storage headers. The
comparison used the Qt 6.9.3 MinGW kit.

All values are **microseconds** per operation, lower is better. Each column
is cumulative, starting at `8a9fa27` and continuing through `d17731c`,
`b6b07a4`, `ede6e55` and `ea4d2af`. The last column shows Qt from the
final series. Each result is the median of nine trials after warm-up.
The order of the libraries varied between trials. Each timed batch ran for
at least 32 ms. System load can vary between series.

| Operation | Baseline | STROKE | SIZEHINT | TEXTCACHE | UPLOAD | Qt |
|---|---:|---:|---:|---:|---:|---:|
| Edit and draw a Fusion field | 6171.08 | 185.86 | 204.37 | 160.42 | 160.78 | 52.52 |
| 40 Holo Dark buttons | 76982.30 | 3893.96 | 4203.14 | 3008.48 | 3088.76 | - |
| Resize the grid | 1744.58 | 1669.84 | 2.604 | 2.576 | 2.569 | 3.026 |
| Rename buttons and resize the grid | 1789.58 | 1698.03 | 878.44 | 22.78 | 22.39 | 389.21 |
| Measure a short line | 8.466 | 8.017 | 8.166 | 0.072 | 0.072 | 4.445 |
| Draw a short line | 13.81 | 13.25 | 13.77 | 3.397 | 3.431 | 8.688 |
| Scale an image | 17.69 | 16.72 | 17.08 | 16.80 | 1.246 | 4.447 |
| 40 Fusion buttons | 6202.98 | 3986.38 | 4299.59 | 3127.94 | 3188.09 | 480.59 |
| 40 Fusion buttons without text | 4760.00 | 2845.66 | 3078.66 | 2891.13 | 2866.96 | 163.13 |
| 40 Glassmorphism buttons | 25649.75 | 18652.20 | 23894.55 | 17537.70 | 17676.05 | - |

The local comparison driver used the following workloads.

- Hidden widget trees rendered into premultiplied software bitmaps via
  Direct2D/WIC and QImage, with Segoe UI at 14 px. The 800 by 500 scene
  used 40 buttons in eight rows. The field changed between two strings
  before each 320 by 48 frame. The default comparison style was Fusion.
- A 10 by 10 grid alternated between widths of 1280 and 1380 px. After
  SIZEHINT, a warm resize made zero sizeHint calls, down from 200.
  The rename case changed all captions between Apply and Cancel.
- Text operations reused a short caption. Scaling repeatedly drew the
  same 32 by 32 image into 48 by 48 destinations. Unique content or a cold
  cache can yield substantially different results.
- After each change, 104 full pixel buffers matched the baseline. Each
  scene contained enabled and disabled buttons, a checked box, a text
  field and two image draws. Each of 13 Qotik styles ran twice at 100%,
  125%, 150% and 200% scale.

The three stripped Qotik DLLs grew from 712 to 724 KiB. Private committed
memory per additional button increased by about 8 bytes across 4,000
buttons. These measurements exclude display presentation and GPU frame
pacing. In the final Fusion scene, even the buttons without text took
2.87 ms per frame, making button surfaces a useful next profiling target.

## Rendering and event dispatch on Windows

This series continues the same Release workload and platform described above.
The columns correspond to `ea4d2af`, `399239d`, `8e5eb3f`, `a1dd25e`, `e410b54`, `04cd479`, `45e7e86`.
Times are medians of nine runs after warm-up, in **microseconds**.
Each change passed the 104-image comparison against the original reference.

| Operation | UPLOAD | BRUSH | CONTOUR | BLUR | PAINTSTATE | TIMERS | PICK | Qt |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 40 Fusion buttons | 3188.09 | 1208.15 | 945.94 | 934.54 | 910.43 | 916.93 | 894.68 | 469.909 |
| 40 Fusion buttons without text | 2866.96 | 1034.18 | 795.30 | 789.75 | 751.42 | 758.07 | 741.30 | 161.349 |
| 40 Holo Dark buttons | 3088.76 | 1126.46 | 863.68 | 871.45 | 823.85 | 946.19 | 815.41 | - |
| 40 Glassmorphism buttons | 17676.05 | 20528.90 | 15047.00 | 5750.02 | 5765.98 | 7660.32 | 5684.12 | - |
| Change and repaint a Fusion field | 160.78 | 182.68 | 156.31 | 156.24 | 154.04 | 152.88 | 152.45 | 51.550 |
| Save, translate, clip and restore | 0.719 | 0.729 | 0.719 | 0.721 | 0.388 | 0.387 | 0.384 | 0.233 |
| Schedule and deliver a zero-delay timer | 0.535 | 0.553 | 0.529 | 0.528 | 0.544 | 0.527 | 0.514 | 0.188 |
| Hit test among 40 buttons | 0.186 | 0.192 | 0.189 | 0.190 | 0.199 | 0.193 | 0.084 | 0.113 |

A second run alternated all seven Qotik DLL builds for ten measured trials
per build. From UPLOAD to PICK the median speedup was 3.60x
for Fusion buttons, 3.09x for Glassmorphism buttons,
1.85x for painter state changes and 2.24x for hit tests.
The timer case registers and delivers 4,096 callbacks per batch. Ordered
insertion can avoid a tree search, but the measured difference was small.

The three stripped DLLs changed from 724 to 735.5 KiB.
Private committed memory at the first Fusion frame changed from
13.99 to 14.70 MiB, including Windows graphics resources. Alternating the
two builds for 25 more launches each gave medians of 13.72 and 14.55 MiB
with overlapping interquartile ranges. Repeating identical contours and
gradients favors warm caches.
The blur buffers reuse storage and sample the current background on every draw.
