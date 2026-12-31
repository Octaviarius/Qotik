# Core review

[Measurements and implementation order](../PerformanceAudit.md)

Reviewed all 29 public headers and seven implementation files at `9c35edb`.
Source locations below refer to that revision. The file inventory also covers
the platform, feature and visibility macros. They have no runtime search cost.

## What the existing timings cover

The earlier Windows Release run at step 228 measured the following medians.
This is historical evidence from the same implementation. The first three
rows use `core/benchmarks/Comparison.cpp`. The others use the local suite.
Times include drain where applicable. More producers change throughput and
contention, so the table uses one producer.

| Operation | Qotik ns | Qt 6.9.3 ns | Scope |
|---|---:|---:|---|
| Direct, one slot | 16.20 | 29.26 | Same unsigned argument and thread-local counter |
| Direct, 32 slots | 373.88 | 462.82 | Time per emission across all 32 callbacks |
| Queued, one slot | 306.87 | 327.38 | Object receiver on a worker, including a final barrier |
| Connect then disconnect | 97.95 | 104.80 | An isolated callback. Qt uses an object context |
| Post and drain | 126.75 | 184.44 | EventLoop::post and queued QMetaObject::invokeMethod |
| Zero-delay callback | 514.01 | 187.72 | Loop-targeted Timer::singleShot and context-targeted QTimer::singleShot |

The last two rows each register and deliver 4,096 callbacks per batch in
an application with the GUI dispatcher installed. The 387 ns difference
between the two Qotik rows includes allocation, notification, deadline
ordering and promotion. It cannot be attributed to any one of them.
The movement case in Comparison.cpp includes a synchronous round trip.
It cannot establish the cost of moving a receiver in isolation.

## First experiments

### 1. Retire subscriptions in batches

`Signal.h:323–365,379–391,558–583` and `Connection.h:69–75`.
The immutable snapshot makes stable dispatch linear in listener count.
Individual retirement still takes the state lock and searches and erases
from the mutable vector. With N directly connected one-shot listeners,
each next listener is the first live entry. Even perfect search leaves
N(N−1)/2 shifted handles. Expired tracked listeners take the same path.
Disconnecting the last handle repeatedly instead pays for the linear
search. Bulk `disconnectAll()` already swaps out the vector and is linear.

Keep the atomic claim before calling user code. Mark dead entries immediately
and compact once in stable order at a safe point, including exceptional exit.
Bound deferred work on signals that will never emit again. Release retired
captures after unlocking. Keep the current snapshot alive for existing
readers. Nested calls must skip retired listeners and see new connections.
Queued one-shots remain cancellable until delivery. Validate concurrent
claims, exceptions, recursive dispatch, disconnection of later slots and
destructor reentry. Time both setup and the first emission separately at
128, 512, 2,048 and 8,192 listeners. The audit uses a direct single-shot Qt connection from clicked(bool)
with a receiver context. The Qotik case uses a parameterless signal.
Callbacks ignore arguments in both cases. The timer covers the first
emission. The sampling window also includes setup, validation and teardown.

### 2. Avoid redundant timer wakes before changing the scheduler

`Timer.cpp:165–195`, `EventLoop.cpp:481–552,590–625,676–698,1061–1081`
and `gui/src/windows/Dispatcher.cpp`. Each accepted timer asks the runner
to wake. On Windows the GUI dispatcher calls SetEvent. Ordinary posts
already notify only on the empty-to-nonempty transition. Count calls
separately from actual thread wakeups. No thread need be sleeping for the
call to incur a cost.

Compare old and new minimum deadlines under the loop mutex. Notify when
the minimum advances to an earlier time or the first timer is inserted.
Preserve independent stop, migration and ready-work notifications. Test a
runner between deciding to sleep and entering the native wait, plus a far
future timer followed by an immediate one. Measure both an idle loop with
a counting dispatcher and a real worker. The ordered insertion hint only
affects one part of the timer path.

All due entries are moved into ready batches under the same lock before
a callback runs. Measure producer wait and time to first callback as well
as aggregate throughput. A segmented ordered prefix could reduce map-node
traffic for monotonic deadlines. Any fallback for an earlier deadline must
merge by the original deadline and global ticket, including after migration.
Directly mapping a zero timer to post changes observable order. If a zero
timer A precedes post B before manual dispatch, the current order is B, A.
Also preserve the manual batch boundary and the restart generation check.

For `run()`, `EventLoop.cpp:603–625` polls the native dispatcher before
each job and samples the clock even when no timers exist. The manual
`processEvents()` path snapshots the batch and polls once. Time the two
paths separately. Skipping the clock read on an empty timer heap is low
risk. Polling less often requires an input latency budget and a fairness
test under a sustained producer backlog.

### 3. Keep the indexed queue and fix growth under migration

`EventLoop.cpp:165–225,246–419,748–825`. Ready jobs are stored in blocks
of up to 32. Existing-route enqueue is amortized constant time. A heap
position per route avoids scanning the backlog. Heap adjustment takes
O(log r) for r active routes. Deadline ordering adds a per-route map.
The leaf transfer path grows index capacity geometrically. The tree path
calls reserve with the exact requested size for both destination indexes.
Moving many small families into the same idle destination can repeatedly
reallocate the index on implementations that reserve exactly the request.
One thousand jobs on one route cannot expose this issue.

Use a common checked geometric reserve helper for both indexes before
moving anything. Keep all-or-nothing transfer if allocation fails. Compare
many two-node trees against one large tree and track allocations and
pointer copies. Preserve breadth-first receiver order, per-receiver FIFO,
the active-call veto and total lock ordering. Gathering and sorting a
tree of k nodes already costs O(k log k) under the global tree lock.
`Object.cpp:75–148` also scans ancestors on attachment, shifts siblings
on removal and returns a copied child list. Bulk removal in insertion
order from one wide parent is quadratic. Preserve sibling order when
evaluating an indexed or bulk detach operation.

The generic `State::Job` stores both Delivery and a task pointer in
addition to blocking completion, route and ticket. Ordinary post creates
a shared task allocation. A compact tagged payload could reduce transient
queue memory. Verify actual Job size and peak allocations before adding
manual C++11 lifetime management. The existing block queue already avoids
one container allocation per delivery on long backlogs.

### 4. Account for idle state and payload copies

`Signal.h:75–77,397–405`, `Property.h:76–86`, `Pressable.h` and
`Button.h`. Every signal eagerly allocates shared state. A Button owns
three Pressable signals, toggled and text.changed. The constructor already
subscribes to text.changed. The other four are candidates for lazy
construction. Count allocations across 4,000 controls, including objects
with attached listeners. A reduction here would target per-control cost.
It would not establish the cause of the first-frame memory gap.

Preserve safe first subscription from multiple threads and the lifetime
of a SignalBlocker that outlives the signal. A lock or reference-counted
load on every empty emission could erase the benefit. For large strings
also count copies through Property, Signal, the slot wrapper and queued
delivery. Reentrant changes must not mutate the payload already observed
by later listeners. A by-reference substitution needs a lifetime proof.

## Secondary paths and safeguards

- `EventLoop.cpp:25–95,1033–1058`. BlockingCall traverses a global
  wait graph for cycle detection. A chain of d waiting senders costs
  O(d log w) among w entries. Keep this separate from ordinary posts.
  Preserve cancellation on stop and exception forwarding.
- `ThreadPool.cpp:16–76,126–183`. A list node is allocated per post.
  Compare a deque or fixed-capacity blocks with one and many producers.
  Measure queue bytes and completion latency for tiny jobs and actual
  work. Keep callback destruction outside the mutex and complete it
  before publishing worker idleness. Preserve first-error reporting and self-wait checks.
- `Task.h:47–178,266–466,714–895`. Atomic frame exchange arbitrates
  resume and cancellation. Continuations alias a callback, subscriptions
  claim once, group completion coordinates k input states and deadlines
  race a task against an alarm. Profile allocations per suspension,
  inline continuation depth and cancellation fan-out in C++20 separately.
  The C++11 builds do not run these templates.
- `Application.cpp:63–127`. DFS visits each module once, but linear
  name searches cost O(m² + me) string comparisons for m modules and e
  dependencies. Keep the simple registry for the current module count.
  A separate name index can preserve traversal order if this grows.
- `Logging.h:157–215`. Disabled streams skip formatting but C++ still
  evaluates argument expressions. Guard expensive producers at call sites.
  Keep handler invocation and user work outside framework locks.
