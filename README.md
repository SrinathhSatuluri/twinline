# twinline

An A/B line handler for NASDAQ ITCH over MoldUDP64, built to answer one
question: **what does losslessness cost?**

Milestone 0: the verification harness, the packet parser and a receiver.
The plan is in [`docs/plan.md`](docs/plan.md); the reading list behind it is in
[`docs/research.md`](docs/research.md).

```bash
cmake --preset debug && cmake --build --preset debug && ctest --preset debug
```

Presets: `debug` `asan-ubsan` `tsan` `msan` `fuzz` `coverage` `release`.
MSan needs an instrumented libc++; see [`docker/sanitizers`](docker/sanitizers).

```
src/twl       components
src/twltst    test support
apps          twl_moldrecv
fuzz          libFuzzer targets and corpus
tests         integration tests against real processes
```

## Conventions

- A component is `x.h`, `x.cpp` and `x.t.cpp`.
- Every test runs under a guard. A leak, a stray allocation or an
  unexpected contract violation fails it.
- The hot path doesn't allocate, and a test checks that.
- No sanitizer suppression without a linked issue.
- Decisions are recorded in [`docs/decisions`](docs/decisions).
