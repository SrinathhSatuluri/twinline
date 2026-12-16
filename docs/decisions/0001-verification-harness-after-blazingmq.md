# 0001. Model the verification harness on BlazingMQ's test paradigms

Status: accepted (milestone 0)

## Context

TwinLine's claims are about correctness under loss and about tail latency.
Both need a harness that catches leaks, hidden allocations, undefined
behaviour, data races and malformed input from the first commit. Bloomberg's
BlazingMQ (and BDE, which it builds on) has a mature, public design for this.

## Decision

Adopt BlazingMQ's *paradigms*, not its code:

| BlazingMQ / BDE | TwinLine |
|---|---|
| `.h/.cpp/.t.cpp` per component, case 1 = breathing test | same; `twl_add_test_driver()` |
| `bmqtst::TestHelper` with test and default allocators | `twltst::TestGuard`: `std::pmr` counting resources, default-resource check, per-thread global `operator new` count |
| `BSLS_ASSERT_SAFE/ASSERT/ASSERT_OPT` and negative testing | `TWL_ASSERT_SAFE/TWL_ASSERT/TWL_ASSERT_OPT`, `TWLTST_EXPECT_CONTRACT_FAIL/PASS` |
| injected time sources | `twl::Clock` concept, `VirtualClock` |
| `ScopedLogObserver` | `twltst::ScopedLogObserver` |
| `etc/sanitizers.json`, suppression files | same layout; `scripts/check_suppressions.py` enforces an issue link per entry |
| instrumented libc++ for MSan in a Docker image | `docker/sanitizers/` |
| pytest integration suite with `tweak` decorators and markers | `tests/integration`, `@tweak.moldrecv.<option>`, markers quick/pr/nightly |
| tiered CI | `twinline.yml` (every push) and `twinline-nightly.yml` |

Differences: GoogleTest instead of BDE's `bmqtst`, `std::pmr` instead of
`bslma`, CMake presets instead of a build script, and libFuzzer instead of
BlazingMQ's protocol fuzzer.

## Consequences

Every preset is reproducible locally by name. The global-new check cannot run
under Clang TSan or MSan (see 0003).
