# twinline

[![ci](https://github.com/SrinathhSatuluri/twinline/actions/workflows/ci.yml/badge.svg)](https://github.com/SrinathhSatuluri/twinline/actions/workflows/ci.yml)
[![c++](https://img.shields.io/badge/C%2B%2B-20-blue.svg)](https://isocpp.org/)

TwinLine is an A/B line handler for NASDAQ ITCH over MoldUDP64, written in
C++20 and built to measure one thing: what a lossless feed costs in tail
latency. It parses MoldUDP64 without copying, keeps allocation off the hot
path, injects every clock, and checks contracts at three levels. Each
component is built and tested under ASan, UBSan, TSan, MSan and libFuzzer
from its first commit.

## Highlights

- Zero-copy MoldUDP64 parser: a packet is a view, its messages are spans.
- Rejects truncation, trailing bytes, malformed heartbeats and sequence wrap.
- No heap allocation on the hot path, enforced by the test harness.
- Injected time: TSC, monotonic and virtual clocks behind one concept.
- Contracts at SAFE, DEFAULT and OPT levels, chosen per build.
- UDP receiver with gap and duplicate detection, driven by pytest over UDP.
- CI on GCC and Clang, C++20 and C++23, under every sanitizer.

## Architecture

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/diagrams/architecture-dark.svg">
    <source media="(prefers-color-scheme: light)" srcset="docs/diagrams/architecture-light.svg">
    <img src="docs/diagrams/architecture-light.svg" width="860" height="440" alt="TwinLine architecture: a replayer sends two MoldUDP64 lines to a handler whose RX threads feed an arbiter, a sink and a recovery thread">
  </picture>
</p>

A replayer sends recorded ITCH on two lines with seeded faults. In the
handler, each line has its own receive thread. An arbiter merges the two and
owns all sequence state. A recovery thread fills gaps over TCP. The sink
hashes the output stream, so it can be checked against a reference.

## Architecture Details

### Packet Parsing

- `MoldPacketView` validates the 20-byte header and every block length up front.
- A forward iterator yields each message as a `std::span<const std::byte>`.
- Heartbeats and end-of-session must carry no payload; sequence overflow is rejected.
- `parse` is `noexcept` with a wide contract; accessors assert validity.

### Time

- `twl::Clock` is a concept: `MonotonicClock`, `RealtimeClock`, `TscClock`, `VirtualClock`.
- `TscClock` checks for an invariant TSC and calibrates in 32.32 fixed point.
- `VirtualClock` lets tests advance time explicitly instead of sleeping.

### Contracts and Logging

- `TWL_ASSERT_SAFE`, `TWL_ASSERT` and `TWL_ASSERT_OPT` cost nothing when compiled out.
- The violation handler is replaceable, so tests check that preconditions fire.
- Log records format into a fixed stack buffer: logging never allocates.

## Verification

The test harness follows the design of
[BlazingMQ's](https://github.com/bloomberg/blazingmq): one
`.h`/`.cpp`/`.t.cpp` triple per component, and a guard around every test.

- `TestGuard` fails a test on a leak, or on a free with the wrong size.
- It also fails a test that uses the default memory resource or calls the
  global `operator new`.
- An unexpected contract violation fails the test at the line that raised it.
- libFuzzer checks parser invariants: every byte is accounted for and
  sequence numbers never wrap.
- pytest starts the real receiver, sends it UDP traffic and checks its summary.
  Tests are tiered `quick`, `pr` and `nightly`.
- Sanitizer suppressions start empty, and CI rejects any without a linked issue.

The size check caught a real bug: libc++ 18's `basic_string` allocates *n + 1*
bytes and frees *n*. The MSan build uses libc++ 19, and a regression test
guards it ([decision 0002](docs/decisions/0002-libcxx-19-for-msan.md)).

## Quick Start

```cpp
#include <twl_moldparser.h>

void onPacket(std::span<const std::byte> datagram)
{
    twl::MoldPacketView packet;
    if (packet.parse(datagram) != twl::MoldParseStatus::e_OK) {
        return;  // truncated, trailing bytes, sequence overflow, ...
    }
    for (std::size_t i = 0; auto message : packet) {  // spans into the datagram
        handle(packet.sequenceOf(i++), message);
    }
}
```

A receiver session with two packets lost and one duplicated:

```console
$ twl_moldrecv --port 0
LISTENING port=39237
WARN  moldrecv twl_moldrecv.cpp:106 gap: expected sequence 4, got 6 (2 missing)
INFO  moldrecv twl_moldrecv.cpp:112 duplicate or late packet at sequence 6
SUMMARY {"packets": 6, "messages": 7, "heartbeats": 1, "malformed": 0, "gaps": 1, "missing": 2, "duplicates": 1, "next_sequence": 8, "end_of_session": true}
```

## Build and Test

### Prerequisites

- GCC 13+ or Clang 18+
- CMake 3.25+ and Ninja
- Python 3 with pytest, for the integration tests

GoogleTest is fetched on first configure.

### Configure, Build, Test

```bash
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

### Presets

| Preset | Build |
| --- | --- |
| `debug` | `-O0`, libstdc++ assertions, all contracts |
| `asan-ubsan` | AddressSanitizer and UBSan, no recovery |
| `tsan` | ThreadSanitizer |
| `msan` | MemorySanitizer against an instrumented libc++ ([image](docker/sanitizers)) |
| `fuzz` | libFuzzer with ASan and UBSan |
| `coverage` | Clang source-based coverage |
| `release` | `-O3`, OPT contracts only |

### Build Options

| Option | Default | Description |
| --- | :---: | --- |
| `TWL_BUILD_TESTS` | &#10003; | Unit tests and integration tests |
| `TWL_BUILD_FUZZERS` | &#10003; | Fuzz targets, or corpus replayers without libFuzzer |
| `TWL_LIBFUZZER` | &#10007; | Link fuzz targets with libFuzzer (Clang) |
| `TWL_COVERAGE` | &#10007; | Source-based coverage (Clang) |
| `TWL_WERROR` | &#10003; | Warnings are errors |
| `TWL_SANITIZER` | | `-fsanitize=` list |
| `TWL_CONTRACT_LEVEL` | `SAFE` | `SAFE`, `DEFAULT` or `OPT` |

## CI

- Every push builds debug, asan-ubsan, tsan and release on GCC and Clang.
- The debug build also runs at C++23.
- Each push also runs a 60-second fuzz pass, clang-format, clang-tidy and
  the suppression check.
- Nightly runs MSan in the sanitizer image, 30 minutes of fuzzing, coverage
  and the long integration tests.

## Known Limits

TwinLine is early. The parser, the clocks, the test harness and a
single-line receiver are built. These parts are not built yet: the A/B
arbiter, recovery, the replayer, and the ITCH decoder (all dashed in the
diagram). There are no latency numbers yet. They come once the replayer
exists, so they can be measured on real NASDAQ data.

## Documentation

- [`docs/plan.md`](docs/plan.md): design, recovery policies, measurement method
- [`docs/decisions`](docs/decisions): decision records
- [`docs/research.md`](docs/research.md): talks and papers behind the design
