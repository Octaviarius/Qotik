# Qotik

Qotik is a small C++11 event core inspired by Qt signals and slots. Its goal
is to provide an event loop, timers and cross-thread calls using only the C++
standard library, without external dependencies or code generators.

See the [architecture](docs/Architecture.md) for the proposed signal delivery,
event loop, timer and object lifetime rules.
