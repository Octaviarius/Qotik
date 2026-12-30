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

## Queue allocations and transfers with a backlog

Build the optional static [QueueBenchmark](../core/benchmarks/QueueBenchmark.cpp)
with MinGW 15.2, C++11 and Release flags. The same driver ran against
`7a1f301` and the optimized queue. The numbers are medians of nine runs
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
| Direct | 1 | 1 | 29.11 | 16.57 |
| Direct | 1 | 8 | 127.03 | 97.06 |
| Direct | 1 | 32 | 462.25 | 376.15 |
| Direct | 4 | 1 | 135.68 | 39.08 |
| Direct | 4 | 8 | 873.85 | 107.38 |
| Direct | 4 | 32 | 3148.30 | 112.51 |
| Queued | 1 | 1 | 314.41 | 326.66 |
| Queued | 4 | 1 | 635.78 | 277.03 |
| BlockingQueued | 1 | 1 | 30487.85 | 12753.15 |
| BlockingQueued | 4 | 1 | 6589.34 | 3038.66 |
| Move and acknowledge | 1 | 0 | 34103.20 | 14320.95 |

- Direct delivery shares one signal across all producers. Each run emits
  200,000 times and validates thread-local counters before the senders exit.
- Queued delivery sends 60,000 messages to one worker. A final synchronous
  call drains prior work. BlockingQueued runs 4,000 times. Both validate the
  final count. The single-producer ranges overlap (Qt 273–344 ns and Qotik
  302–377 ns). With four producers, Qotik measured 256–293 ns and Qt
  measured 614–665 ns. The previous Qotik medians on the same kit were
  502.46 ns with one producer and 508.50 ns with four.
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
were 3,457,289 confirmed changes of destination, plus 1,200,739 successful
requests on receivers with competing movers. The latter can include requests
for the current destination. The remaining 954,067 requests were rejected
while receivers were busy. No retries were needed to preserve queued work.

Separate GCC 13.3 runs under Ubuntu 24.04 in WSL checked 148,504 deliveries
with ThreadSanitizer and 618,760 with AddressSanitizer and UBSan. No diagnostic
was reported during these runs. Random testing covers a subset of possible
thread schedules.
