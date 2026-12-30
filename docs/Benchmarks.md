# Signal delivery and receiver migration

These measurements describe one Windows x64 machine. Use the same build,
number of producers and workload when comparing runs. The signal argument
is an unsigned integer. Each slot adds the value to a counter. Real callback
work, payload copies and the length of the existing queue can change the
results substantially.

## Qotik before and after snapshot caching

The same SignalBenchmark source ran with the core from `837f3b9` and
`f88d51c` using MinGW 15.2, Release and static linkage. Each row is the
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
| Direct | 1 | 1 | 29.08 | 16.34 |
| Direct | 1 | 8 | 127.64 | 96.96 |
| Direct | 1 | 32 | 463.11 | 375.10 |
| Direct | 4 | 1 | 136.52 | 37.73 |
| Direct | 4 | 8 | 887.77 | 107.17 |
| Direct | 4 | 32 | 3148.21 | 112.22 |
| Queued | 1 | 1 | 303.17 | 502.46 |
| Queued | 4 | 1 | 630.63 | 508.50 |
| BlockingQueued | 1 | 1 | 30510.70 | 12790.85 |
| BlockingQueued | 4 | 1 | 6180.86 | 3044.05 |
| Move and acknowledge | 1 | 0 | 33314.75 | 14218.80 |

- Direct delivery shares one signal across all producers. Each run emits
  200,000 times and validates thread-local counters before the senders exit.
- Queued delivery sends 60,000 messages to one worker. A final synchronous
  call drains prior work. BlockingQueued runs 4,000 times. Both validate the
  final count. The single-producer queue was faster in Qt in all ten runs.
  The four-producer ranges overlap (Qt 613–665 ns, Qotik 477–734 ns).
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
were 4,284,281 confirmed changes of destination, plus 1,488,078 successful
requests on receivers with competing movers. The latter can include requests
for the current destination. The remaining 1,180,474 requests were rejected
while receivers were busy. No retries were needed to preserve queued work.

Separate GCC 13.3 runs under Ubuntu 24.04 in WSL checked 148,504 deliveries
with ThreadSanitizer and 618,760 with AddressSanitizer and UBSan. No diagnostic
was reported during these runs. Random testing covers a subset of possible
thread schedules.
