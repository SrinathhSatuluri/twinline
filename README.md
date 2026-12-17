# twinline

An A/B line handler for NASDAQ ITCH over MoldUDP64, in C++20. It's built to
measure one thing: what a lossless feed costs in tail latency.

## Design

- **Zero-copy.** A packet is a view over the receive buffer, and its
  messages are spans into it.
- **No allocation on the hot path.** A test fails on any heap allocation it
  didn't ask for.
- **Time is injected.** Components read a `Clock`, so tests run on virtual
  time instead of sleeping.
- **Contracts, three levels.** Each build chooses which of the SAFE, DEFAULT
  and OPT checks compile in.

## Verification

Every push builds with GCC and Clang, at C++20 and C++23, and runs:

- AddressSanitizer, UBSan and ThreadSanitizer
- libFuzzer on the packet parser
- integration tests that drive the real binary over UDP

MemorySanitizer runs nightly against an instrumented libc++.

## Build

```bash
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

Other presets: `asan-ubsan` `tsan` `msan` `fuzz` `coverage` `release`.

---

[plan](docs/plan.md) · [decisions](docs/decisions) · [reading list](docs/research.md)
