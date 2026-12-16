# TwinLine: plan

## Research standard

Every design decision must trace back to a source from the first two tiers, and to our own measurement.

| Tier | What counts | How we use it |
|---|---|---|
| **1. Primary and peer-reviewed** | Papers at top venues (SOSP, OSDI, NSDI, ASPLOS, SIGMOD, VLDB, SC; *Journal of Finance*, *QJE*, *Journal of Computational Finance*); exchange specifications (NASDAQ ITCH, MoldUDP64); regulation and regulators' orders (EU RTS 25, SEC releases) | Allowed as the basis for a design decision |
| **2. Named practitioners** | Conference talks by engineers at trading firms (CppCon, Meeting C++, firm tech talks); official library documentation | Allowed, but any performance claim must be reproduced by our own benchmark before we rely on it |
| **3. Everything else** | Blogs, Substack, Medium, unsourced write-ups, forum posts | Leads only. Never cited as the reason for a decision |

**Decision records.** Each non-trivial decision gets a short file in `docs/decisions/` (one per decision, numbered): the decision, the alternatives, the Tier 1 or 2 source, and the measurement from our own harness that confirms it held on our hardware. A decision with no source and no measurement isn't made yet.

---

## How much does a lossless market-data feed cost?

**The pitch in one sentence.** Replay a real NASDAQ trading day over two redundant multicast lines, break the network in controlled ways, prove that the line handler delivers every message exactly once and in order, and measure what that guarantee costs in tail latency.

**What it is not.** It isn't a product. No firm will run your line handler, because they build their own (often in FPGA) or buy one. It isn't a tour of every low-latency technique either. It is one narrow component, built to be provably correct, plus one measured answer to a question practitioners care about. That is what reviewers at trading firms respect: depth, honesty about methodology, and a finding.

**Why the component is real.** Exchanges publish every feed twice, on line A and line B. The line handler merges the two by sequence number (the first copy wins), detects gaps that both lines missed, and fills them from a retransmission service over TCP. If it gets this wrong the firm trades on a wrong view of the market, and if it stalls while recovering it trades late. The protocols are public: NASDAQ TotalView-ITCH 5.0 messages framed in MoldUDP64 packets, with a MoldUDP64 request server for retransmission. FPGA versions of this exact component are published research (Denholm et al., IEICE ✅; Morris, Thomas & Luk, HOTI 2009 ✅).

### Quant development principles (non-negotiable)

These are the rules quantitative developers are judged on. Each has a concrete place in TwinLine and a Tier 1 or 2 source.

1. **Keep event time and receive time separate, always.** Every delivered message carries three fields: the exchange's timestamp (ITCH's nanoseconds since midnight), the sequence number, and our receive timestamp. They are never merged or overwritten. Event time and processing time drift apart in any real pipeline, and reasoning about out-of-order data depends on keeping them distinct (Akidau et al., *The Dataflow Model*, VLDB 2015 ✅ [pdf](https://www.vldb.org/pvldb/vol8/p1792-Akidau.pdf)). In market data, timestamp precision changes research conclusions: second- versus millisecond-stamped TAQ data distorts liquidity measures, with effective spreads overstated by as much as 43% in one working-paper version (Holden & Jacobsen, *Journal of Finance* 69(4), 2014 ✅ [RePEc](https://ideas.repec.org/a/bla/jfinan/v69y2014i4p1747-1785.html)).
2. **Point-in-time correctness: no look-ahead.** At any moment, the handler's output contains only what could have been known at that receive time. Under the optimistic recovery policy, anything that depends on a still-open gap is flagged stale, and backfilled messages are tagged as late; they are never presented as if they had arrived on time.
3. **Raw data is immutable, and everything derived can be regenerated.** The input is the exact NASDAQ file, verified against the `.md5sum` file NASDAQ publishes next to it. Every derived artifact (the decoded stream, the column files, every results table) is rebuilt by one command from that file, a seed and a commit hash. This is event sourcing: state is a pure function of the input log (Fowler, *The LMAX Architecture* ✅ [article](https://www.martinfowler.com/articles/lmax.html)).
4. **One code path for research and production.** The live handler and the full-day research decoder share the same parser and decoder; only the driver differs (network replay versus file read). A research result computed by different code than production uses is a result about different code.
5. **Prices are integers, never floating point.** ITCH prices are integer fields with implied decimal places (TotalView-ITCH 5.0 specification ✅ [pdf](https://nasdaqtrader.com/content/technicalsupport/specifications/dataproducts/NQTVITCHspecification.pdf)). Keep them as fixed-point integers end to end, including in the column files; convert only for display. Goldberg, *What Every Computer Scientist Should Know About Floating-Point Arithmetic* (ACM Computing Surveys, 1991) explains why.
6. **Column-oriented research output.** Researchers scan a few fields across millions of rows, which is the workload column stores win on (Abadi, Madden & Hachem, SIGMOD 2008 ✅ [pdf](https://users.cs.utah.edu/~pandey/courses/cs6530/fall22/papers/rowvcolumn/abadi-sigmod08.pdf)). One file per field, per symbol, memory-mappable.
7. **Out-of-sample discipline for every tuned parameter.** The bounded-buffer size and the recovery timeout are tuned on one trading day and reported on a different day. Tuning and reporting on the same data is the backtest-overfitting trap in miniature (Bailey, Borwein, López de Prado & Zhu, *The Probability of Backtest Overfitting*, *Journal of Computational Finance* ✅ [SSRN](https://papers.ssrn.com/abstract=2326253); and the same authors' *Pseudo-Mathematics and Financial Charlatanism* ✅ [link](https://scholarworks.wmich.edu/math_pubs/40/)).
8. **Statistically rigorous measurement.**
   - Correct for coordinated omission: time from the intended send time, and use HdrHistogram's expected-interval recording where it applies (Tene, *How NOT to Measure Latency*, QCon SF 2015 ✅ [slides](https://videog.infoq.com/downloads/pdfdownloads/presentations/QConSF2015-GilTene-HowNOTtomeasureLatency.pdf)).
   - Randomize the experimental setup (link order, environment size, run order) so a lucky layout isn't mistaken for a speed-up; small setup details can bias results enough to reverse a conclusion (Mytkowicz et al., ASPLOS 2009 ✅ [page](https://sape.inf.usi.ch/publications/asplos09)).
   - Repeat runs and report effect sizes with confidence intervals, not single numbers (Kalibera & Jones, ISMM 2013 ✅ [page](https://evaluate.inf.usi.ch/node/364)).
   - Follow the twelve reporting rules in Hoefler & Belli, *Scientific Benchmarking of Parallel Computing Systems*, SC15 ✅ ([page](https://evaluate.inf.usi.ch/node/366)).
9. **Clock discipline to the regulatory standard.** EU RTS 25 (Delegated Regulation 2017/574) requires high-frequency algorithmic traders to stay within 100 µs of UTC with 1 µs timestamp granularity, and to document exactly where timestamps are applied (✅ [Red Hat summary](https://www.redhat.com/de/blog/mifid-ii-rts-25-and-time-synchronisation-red-hat-enterprise-linux-and-red-hat-virtualization), [NPL](https://www.npl.co.uk/getattachment/0234c718-8daf-40fc-b610-e0a7a8a025e4/NPLTime-Fact-sheet.pdf?lang=en-GB); check figures against the regulation's final text). TwinLine documents each timestamp point and reports measured clock error with every cross-host number.
10. **Fail loudly, never degrade silently.** Every gap is either filled or explicitly declared; configuration is validated at startup; an invariant violation stops the handler rather than letting it carry on with a wrong view. The reference failure is Knight Capital on 1 August 2012: a router sent more than 4 million orders in 45 minutes while trying to fill 212 customer orders, leading to the first SEC enforcement under the market access rule, 15c3-5 (SEC Release No. 70694, 2013 ✅ [press release](https://www.sec.gov/news/press-release/2013-222)).
11. **Single-writer state.** Exactly one thread owns sequence state (the arbiter); other threads communicate with it through queues. The aim is to avoid contention, not to maximize parallelism (Fowler, *The LMAX Architecture* ✅).

### The headline question

> **What does losslessness cost?** When packets are lost on both lines, the handler must hold back
> later messages until the gap is filled. How much does that inflate p99.9 and max latency, how
> does the cost grow with gap size and recovery round-trip time, and which recovery policy bounds it best?

Every other part of the project exists to answer that question credibly. Two secondary questions come for free from the same harness:

- **How much does A/B arbitration buy you?** Compare tail latency with one line versus the first-arrival merge of two, under realistic per-line delay and loss.
- **Where do the last microseconds go?** Trace one tail-latency spike to its root cause (an interrupt on the "isolated" core, false sharing, a page fault, a timer tick) and show the before and after histograms.

### Inputs: real data, not a toy generator

- **Full trading days of NASDAQ TotalView-ITCH 5.0.** NASDAQ's ITCH FAQ points to sample files at `https://emi.nasdaq.com/ITCH/Nasdaq%20ITCH/` ✅: daily files such as `12302019.NASDAQ_ITCH50.gz`, each with an `.md5sum` file, 5–10 GB compressed and 15–25 GB uncompressed. I couldn't confirm from here that the downloads still work, so check before you start. Use at least two days: one to tune parameters, one to report on (principle 7). Record the exact files and checksums in the repo. The open, the close and news bursts in those files are your load profile; you don't invent burstiness.
- **A replayer** that reads the file, packs messages into MoldUDP64 packets the way an exchange would (several messages per packet, real sequence numbers), and sends each packet on both lines at its recorded timestamp, scaled by a speed factor (1×, 10×, 100×, and as fast as possible).
- **A seeded fault script**, so every run is reproducible:
  - independent loss on each line (gaps that the other line covers);
  - correlated loss on both lines (gaps that force TCP recovery);
  - loss bursts concentrated at the open;
  - one line cut for N seconds, then restored;
  - a slow or dead retransmission server (recovery that times out).
- **A retransmission server** that answers MoldUDP64 requests over TCP, with a configurable response delay.

### Architecture (deliberately small)

```
  REPLAYER (host 1)                                  HANDLER (host 2, or same host for tier 0)
  ┌────────────────────────────┐                    ┌──────────────────────────────────────────────┐
  │ ITCH file ─► MoldUDP64     │── line A (mcast) ─►│ RX thread ─┐                                 │
  │ packer ─► scheduler        │── line B (mcast) ─►│ RX thread ─┴► SPSC ─► ARBITER ─► SPSC ─► SINK │
  │ (recorded time × speed)    │                    │                        │  ▲                   │
  │ seeded fault script        │                    │                gap req ▼  │ filled packets    │
  │ retransmit server (TCP) ◄──┼──── TCP ──────────►│                  RECOVERY thread              │
  └────────────────────────────┘                    └──────────────────────────────────────────────┘
                                                     SINK: decode, hash the output stream, stamp
                                                     latency, append to the run log (no printing)
```

- **RX threads**, one per line, pinned to isolated cores and busy-polling. One receive path is the baseline (`recvmmsg` on a non-blocking socket). One comparison path is enough: AF_XDP if you have a real network card that supports it, otherwise `io_uring` multishot receive. Two paths compared carefully beat five compared badly.
- **The arbiter** owns all sequence state (single-writer principle). It forwards the next expected sequence immediately, drops duplicates, and buffers out-of-order packets in a fixed-size ring while a gap is being filled.
- **The recovery thread** turns gap notices into MoldUDP64 requests, handles timeouts and retries, and feeds filled packets back to the arbiter. The arbiter never makes a system call.
- **The sink** decodes ITCH, updates a running hash of the delivered message stream, and records latency. It is the stand-in for "the strategy".

### Recovery policies to compare (this is the core experiment)

| Policy | Behaviour while a gap is open | Expected trade-off |
|---|---|---|
| **Stall** | Hold every later message until the gap is filled | Simplest and strictly ordered. Tail latency grows with recovery round-trip time. |
| **Bounded buffer, then give up** | Hold later messages up to a buffer limit or timeout, then declare the gap lost and deliver a "gap" marker | Bounded latency, but no longer lossless. How often does it fire on a real day? |
| **Optimistic release with a stale flag** | Deliver later messages at once, tagged "gap open"; deliver the filled messages late, tagged as backfill | Lowest tail latency and still lossless, but ordering is no longer total: the consumer must know its view is stale until the gap closes. This is closer to what production systems do. |

The third policy is the one that makes the project yours, because it moves the cost from latency to correctness bookkeeping. A tempting variant is "release only the symbols the lost packet didn't touch". It doesn't work: until the gap is filled you can't know which symbols the missing packet contained, so any symbol may be affected. Explaining why you rejected it is itself a good interview answer.

### Correctness: the part that earns trust

- **A reference decoder.** A deliberately boring program reads the ITCH file sequentially and writes the canonical message stream and its hash.
- **The equivalence check.** For every fault scenario and every speed, TwinLine's delivered stream must hash identically to the reference. Two exceptions are checked rather than excused: under the bounded-buffer policy the run log lists exactly which sequence numbers were given up and the rest must match; under the optimistic policy the *set* of delivered messages must match, and every out-of-order delivery must carry its tag.
- **Invariant checks in debug builds.** No sequence delivered twice, none delivered out of order without a tag, the buffer never overflows silently, every gap is either filled or declared.
- **A fuzzer on the packet parser** (libFuzzer), and the whole handler run under ThreadSanitizer in CI on a short slice of the day.
- **Deterministic runs.** Same file, same seed, same fault script: same output hash, every time. Put the hashes in the results table.
- **Integer-only price path.** A test fails the build if a price field passes through a floating-point type anywhere between parser and column file (principle 5).

### Measurement: honest or not at all

- **Where the clock starts.** Latency is measured from the packet's *intended* send time on the replayer's schedule, not from when the receiver happened to read it. That avoids coordinated omission: a stalled handler can't hide its own stall.
- **Clocks.** On one host, use the TSC (calibrated, invariant TSC checked). Across two hosts, use network-card hardware timestamps and PTP; report the measured clock offset and its error, and don't quote cross-host numbers smaller than that error.
- **Reporting.** HDR histograms: p50, p99, p99.9, p99.99 and max, plus the number of samples. Never a mean on its own. Each comparison is repeated over randomized setups and reported with confidence intervals (principle 8).
- **Hardware tiers, stated plainly in every table:**
  - **Tier 0, one machine over loopback.** Valid only for relative comparisons (policy A versus policy B). Label it that way.
  - **Tier 1, two machines with a direct cable and network cards that do hardware timestamping.** A used Mellanox ConnectX-4/5 pair or Intel i210 cards are cheap. Only tier 1 numbers are wire-to-wire.
- **Host setup recorded per run:** CPU model, kernel version, `isolcpus`/`nohz_full` settings, interrupt affinity, turbo and C-state settings. A result without its setup is not a result.

### The quant-developer output

Quant developers are judged on data correctness and research speed, so the same harness produces one research deliverable:

- **A full-day decoder** that turns the ITCH file into per-symbol, column-oriented event files (one file per field, memory-mappable from Python with `numpy.memmap`), parallelized by symbol. Report the throughput in GB/s and the wall-clock time for the full day.
- **Validation** of internal consistency (every executed or cancelled order was added first, share counts never go negative) and, where you can get one, against an independent source of daily per-symbol volume. Explain every mismatch.
- **One statistic about the day's traffic** that matters to the headline question, for example the distribution of 1 ms message-rate microbursts at the open, or how often real gap sizes would have exceeded the bounded buffer.

### Milestones with exit criteria

0. **Harness first.** Exit: CMake presets for every row of the verification build matrix; the sanitizer Docker image with instrumented libc++; CI running them on GCC and Clang; `twltst::TestGuard` (allocation and leak checks), the contract macros and the injectable clock; one component with its `.t.cpp` driver and breathing test; one pytest integration fixture launching real processes; one fuzz target. See *Verification toolchain* below. **Status: done.**
1. **Reference decoder and replayer.** Exit: the input files match NASDAQ's `.md5sum`; the reference hash for each day is recorded; the replayer reproduces the file's packet schedule at 1× and 100×; the first decision records are written.
2. **Single line, no faults.** Exit: TwinLine's output hash equals the reference at every speed; the parser fuzzer has run for an hour with no crash.
3. **Two lines and arbitration.** Exit: identical hashes under independent loss on each line; the "how much does A/B buy you" table at tier 0.
4. **Recovery.** Exit: identical hashes under correlated loss, a line cut and a slow retransmission server, with the stall policy.
5. **Policies and the headline experiment.** Exit: tail latency versus gap size and recovery round-trip time for all three policies, each passing its correctness check.
6. **Tier 1 hardware and the second receive path.** Exit: wire-to-wire histograms for both receive paths, with host setup recorded.
7. **The investigation.** Exit: one tail-latency spike traced to its cause and fixed, with before and after histograms.
8. **Quant output and write-up.** Exit: the decoder throughput and validation table, and a write-up that leads with the answer to the headline question.

### Lab notebook: collect your interview stories

Keep a dated `NOTEBOOK.md` in the repo. Each time something surprises you, write down what you saw, what you suspected, how you checked it, and what the fix was worth in numbers. Interviewers pick one thing and dig until you hit bottom; two or three well-documented entries (a spike traced to a timer interrupt, a false-sharing fix confirmed with `perf c2c`, a recovery bug found by the hash check) are worth more than any feature.

### Deliberately out of scope

A live dashboard, a snapshot server, broadcast fan-out to many consumers, PTP as a feature in itself, a third or fourth receive path, and an order book. Each is a reasonable feature in a real system and a distraction here. Add one only if the headline question needs it.

### What reviewers will see

- **For HFT engineers:** a correctness proof under injected faults, latency measured without coordinated omission on real hardware, and one clearly explained trade-off with numbers.
- **For quant developers:** a fast, validated full-day decoder that produces data researchers can load, and a statistic about real market traffic.
- **For both:** a repo where every number in the README can be regenerated with one command from a named input file and seed.

## Verification toolchain

Sanitizers, fuzzers and test harnesses go in from the first commit, not at the end. The design follows BlazingMQ's test harness (next subsection). Both plans now start with a milestone 0 that sets this up before any feature code. The tools below are standard, and each comes from a Tier 1 paper or the tool's official documentation.

### Modelled on BlazingMQ's test harness (its design paradigms, not its code)

[BlazingMQ](https://github.com/bloomberg/blazingmq) is Bloomberg's open-source C++ message broker. Its test apparatus is one of the most complete public examples of how a production C++ system is verified. I read it at commit `c751051` (15 Dec 2026). We follow its **paradigms** and build our own, smaller versions in standard C++. We don't copy its code or depend on its libraries; it is Apache-2.0 licensed, so if a snippet is ever reused, its licence notice comes with it.

| # | BlazingMQ paradigm | Where it lives in their repo | Our version |
|---|---|---|---|
| 1 | **One test driver per component.** Every component is a `.h`/`.cpp`/`.t.cpp` triple, in the BDE physical-design tradition (Lakos). Tests run by case number, and case 1 is a "breathing test" that exercises the basics. | `src/groups/bmq/*/*.t.cpp` | Same layout: `twl_arbiter.h/.cpp/.t.cpp`, `twl_moldparser.h/.cpp/.t.cpp`. Case 1 is always the breathing test. GoogleTest is the runner; the one-component-one-driver rule is what we keep. |
| 2 | **A test guard around every driver.** `bmqtst::TestGuard` (or the `TEST_PROLOG`/`TEST_EPILOG` pair) installs test allocators as the default and global allocators. At the end it fails the test if memory leaked, or if anything allocated through the default or global allocator instead of the one it was given. | `bmqtst_testguard.h`, `bmqtst_testhelper.h` | `twltst::TestGuard`: every component takes a `std::pmr::memory_resource*`; the guard installs a counting resource as the default, replaces global `operator new` with a counting version, and fails on leaks or on any allocation outside the resource the test passed in. For TwinLine this becomes the **zero-allocation hot-path check**, enforced in every component test rather than in one end-to-end test. |
| 3 | **Negative testing of contracts.** Preconditions are checked at three levels (safe, default, opt), and tests assert that a violated precondition actually fires, using macros such as `BMQTST_ASSERT_SAFE_FAIL`. | `bmqtst_testhelper.h` | `TWL_ASSERT_SAFE` / `TWL_ASSERT` / `TWL_ASSERT_OPT`, with `TWL_EXPECT_CONTRACT_FAIL(expr)` in tests. Safe-level checks are compiled out of release builds, so the hot path pays nothing. |
| 4 | **Time is injected, never read directly.** `bmqtst::MockTime` registers itself with the single time utility, so tests advance clocks by hand. | `bmqtst_mocktime.h` | All TwinLine code reads time through one `Clock` interface with three implementations: TSC, system, and virtual. The virtual clock is what makes the deterministic simulation possible. |
| 5 | **Tests assert on log output.** `bmqtst::ScopedLogObserver` captures log records so a test can check that, say, an alarm was raised. They also have integration tests for alarms. | `bmqtst_scopedlogobserver.h`, `src/integration-tests/test_alarms.py` | `twltst::ScopedLogObserver`. Every declared gap, timeout and contract failure must produce a record, and the tests check it. This is how the *fail loudly* principle is tested. |
| 6 | **Benchmarks live next to the tests of the same component.** Google Benchmark code sits in the `.t.cpp`, behind `BMQTST_BENCHMARK_ENABLED`, and runs as test case `-1`. | e.g. `bmqc_array.t.cpp` | Same: the SPSC ring's microbenchmarks live in `twl_spscring.t.cpp`, built only in the `release` preset. The end-to-end latency harness stays separate. |
| 7 | **Sanitizers in a reproducible image, with everything instrumented.** A Docker image builds libc++ itself with the chosen sanitizer, then every dependency, then the project. MSan is "especially unforgiving" without an instrumented standard library. One `sanitizers.json` holds each sanitizer's runtime options (`halt_on_error`, symbolizer path, suppression files), and the suppression files are checked in under `etc/`. CI runs ASan, MSan, TSan and UBSan, plus an ASan build of the fuzzers. | `docker/sanitizers/`, `etc/*sup.txt`, `.github/workflows/sanitize.yaml` | The same shape: `docker/sanitizers/` builds an instrumented libc++ and our dependencies; `sanitizers.json` holds the options; `etc/tsansup.txt` and friends exist but **start empty**, and each entry must link to an issue explaining why it's a false positive. This replaces the narrower "MSan only on the parser" plan above: with an instrumented libc++, MSan can cover everything. |
| 8 | **Unit and integration tests both run under every sanitizer.** The sanitized integration run is limited to breathing tests to keep it fast. | `sanitize.yaml` (`run-it.sh -k breathing`) | Same: the full unit suite under all four sanitizers, plus the `quick` integration preset (below) under ASan and TSan. |
| 9 | **Integration tests drive the real binaries from pytest.** Fixtures stand up whole topologies (`single_node`, `multi_node`, `multi7_node`), parametrized over modes and marked for presets (`quick_integrationtest`, `pr_integrationtest`). `tweak` decorators generated from the config schema change one setting for one test. A TCP relay process forwards connections and drops them all when killed. | `src/python/blazingmq/dev/it/` (`fixtures.py`, `tweaks/`, `tcprelay.py`), `src/integration-tests/` | A pytest package that launches the replayer, handler and retransmission server as real processes. Fixtures: `one_line`, `two_lines`, `two_lines_slow_recovery`, and `tier1_two_hosts`. Markers: `quick`, `pr`, `nightly`. `tweak` decorators generated from our config schema (`@tweak.arbiter.buffer_packets(64)`, `@tweak.recovery.policy("stall")`). A relay for the TCP recovery channel that can delay, cut or corrupt it, and a UDP impairer for the multicast lines. |
| 10 | **Black-box protocol fuzzing of the running binary, one target per message type.** Each request type is mutated and sent to a live broker, which must not crash. Nightly runs give each target up to 90 minutes. | `src/fuzz-tests/test_fuzz.py`, `nightly-fuzz-cron.yaml` | Two layers. In-process libFuzzer targets per component (fast and coverage-guided, from the earlier plan), **plus** a nightly black-box fuzzer that sends mutated MoldUDP64 packets per ITCH message type to the running handler, and mutated retransmission responses over TCP. |
| 11 | **A formal specification of the hardest protocol.** BlazingMQ keeps a TLA+ model of its Raft-derived leader election. | `etc/tlaplus/` | A TLA+ model of TwinLine's gap-recovery state machine (arbiter plus recovery thread, lossy lines, a slow or failing retransmission server), checked with TLC. Properties: no message delivered twice, and every gap eventually filled or declared. Industrial precedent: Newcombe et al., *How Amazon Web Services Uses Formal Methods*, CACM 2015. |
| 12 | **Tiered CI.** Pull requests build across C++ standards, run unit tests, the integration matrix and short fuzz runs. Separate workflows run sanitizers, nightly fuzzing, CodeQL, linting and Python test coverage. | `.github/workflows/` | PR: GCC and Clang × C++20 and C++23, unit tests, `pr` integration tests, 60-second fuzz runs. Sanitize workflow: the four sanitizers. Nightly: long fuzzing, thousands of simulation seeds, the full integration preset, TLC. Plus lint, CodeQL and coverage. |

**What we add that BlazingMQ's harness isn't built around**, because a latency-critical feed handler needs it:

- deterministic simulation on virtual time, with thousands of seeds per run;
- the full-day reference-hash equivalence check;
- model checking of the lock-free structures (GenMC or CDSChecker);
- a performance regression gate based on instruction and allocation counts;
- measurement methodology for tail latency (coordinated omission, randomized setups, confidence intervals).

**Sources for this table:** the BlazingMQ repository files named above (tier 2: official project code and documentation). John Lakos, *Large-Scale C++ Software Design* (1996) and *Large-Scale C++ Volume I: Process and Architecture* (2019) for the component and test-driver discipline. The C++17 `std::pmr` allocator model grew out of Bloomberg's allocator work (Pablo Halpern's polymorphic-allocator proposals). Newcombe et al., CACM 2015, for TLA+ in industry. I didn't re-check the books or the CACM paper by search this session.

### Build matrix (CMake presets, run in CI on GCC and Clang)

| Preset | Flags | What it catches | Runs |
|---|---|---|---|
| `debug` | `-O0 -g -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror`, `-D_GLIBCXX_ASSERTIONS` (libstdc++) or `-D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_DEBUG` (libc++) | Out-of-range container access, narrowing, shadowing | Every unit and property test |
| `asan-ubsan` | `-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer` | Heap, stack and global out-of-bounds, use-after-free, leaks (LeakSanitizer is on by default with ASan on Linux), undefined behaviour such as signed overflow and misaligned loads | All tests, plus the end-to-end replay on a one-hour slice of a trading day |
| `tsan` | `-fsanitize=thread` (a separate build: TSan can't be combined with ASan) | Data races between threads | Multithreaded stress tests and the end-to-end replay |
| `msan` | `-fsanitize=memory -fsanitize-memory-track-origins` (Clang only), linked against an MSan-instrumented libc++ built in the sanitizer image | Reads of uninitialized memory | All unit tests. Without the instrumented libc++ it would produce false positives, which is why BlazingMQ builds one (row 7 above). |
| `fuzz` | `-fsanitize=fuzzer,address,undefined` | Crashes and undefined behaviour on hostile input | Each fuzz target: 60 s per pull request, hours nightly |
| `coverage` | Clang `-fprofile-instr-generate -fcoverage-mapping`, reported with `llvm-cov` | Code the tests never reach | Nightly; the report is published as a CI artifact |
| `release` | `-O3`, plus the exact flags recorded with every result | Nothing; it's the only build we benchmark | Benchmarks only. **Never quote a number from a sanitized build.** |

Two caveats that matter for low-latency code:

- **TSan doesn't model standalone fences.** It does not support `std::atomic_thread_fence` and can report false races around it. GCC 11+ warns about this (`-Wtsan`), and Clang added a matching warning in late 2025. Write the lock-free structures with ordered atomic loads and stores rather than standalone fences, so TSan's reports can be trusted, and verify fence-based code with a model checker instead (below).
- **Sanitizers change timing.** ASan's average slowdown is about 73% (Serebryany et al.) and MSan's about 2.5× (Stepanov & Serebryany). That hides some races and can create spurious timeouts. Sanitized runs use relaxed timeouts; release runs use the real ones.

### Static analysis

- **Clang Thread Safety Analysis** (`-Wthread-safety`): annotate which mutex guards which field and which functions must hold it; the compiler rejects code that breaks the rule. Use it on everything off the hot path (recovery, configuration, the VMM's device bus).
- **`clang-tidy`** with the `bugprone-*`, `concurrency-*`, `performance-*` and `cppcoreguidelines-*` check groups, run in CI on changed files with warnings as errors.

### Test harness layers (TwinLine)

1. **Unit tests** (GoogleTest): parser fields, MoldUDP64 framing, the arbiter's state transitions.
2. **Property-based tests** (RapidCheck, the C++ port of QuickCheck; Claessen & Hughes, ICFP 2000). Generate random A/B packet sequences with random loss, duplication and reordering, and check that the arbiter's output always satisfies the invariants: every sequence delivered exactly once, in order or tagged, every gap filled or declared. Failing cases shrink automatically to a minimal example.
3. **Deterministic simulation.** The arbiter and recovery logic run single-threaded on virtual time against a seeded simulated network, so CI can run thousands of seeds per build and any failure is reproducible from its seed. FoundationDB is the industrial precedent (SIGMOD 2021), and this repository's own Raft, gossip and sharded-KV labs already work this way.
4. **Reference equivalence.** The full-day hash check against the reference decoder, under every seeded fault script (already in the plan).
5. **Fuzzing** (libFuzzer, structure-aware with `FuzzedDataProvider`). Targets: the MoldUDP64 packet parser, the ITCH message decoder, the retransmission-request handler (TCP input is untrusted), and the arbiter driven by fuzzed event sequences. Seed the corpus with slices of the real trading day, keep the corpus in the repository, and turn every crash into a permanent regression test.
6. **Model checking the lock-free structures.** Drive the SPSC ring (and any seqlock) with a two-thread, few-operation harness under GenMC (Kokologiannakis & Vafeiadis, CAV 2021) or CDSChecker (Norris & Demsky, OOPSLA 2013). Both explore every execution the C++ memory model allows, which catches ordering bugs that TSan and stress tests miss.
7. **TSan stress tests.** Run the real multithreaded pipeline on short slices under TSan, with randomized thread start delays.
8. **End-to-end fault injection.** The seeded replayer fault scripts, plus `tc netem` on tier 1 hardware.
9. **Hot-path allocation test.** A test-only global `operator new` counts allocations; after warm-up, replaying an hour of data must allocate zero times on the RX, arbiter and sink threads.
10. **Performance regression gate.** Shared CI runners are too noisy to gate on time. On CI, gate on deterministic proxies (instruction counts from `perf stat`, allocation counts, bytes copied). Time-based comparisons run on the dedicated tier 1 machine with repeated, randomized runs and confidence intervals (Kalibera & Jones; Mytkowicz et al.).

**Debugging.** `rr` records a failing run and replays it deterministically, with reverse execution in GDB (O'Callahan et al., USENIX ATC 2017). It runs one thread at a time, so it won't reproduce every race; pair it with TSan.

### Sources for this section

- ✅ Serebryany, Bruening, Potapenko & Vyukov, *AddressSanitizer: A Fast Address Sanity Checker*, USENIX ATC 2012 ([pdf](https://usenix.org/system/files/conference/atc12/atc12-final39.pdf))
- ✅ Serebryany & Iskhodzhanov, *ThreadSanitizer: data race detection in practice*, WBIA 2009 ([pdf](https://cs.columbia.edu/%7Ejunfeng/11fa-e6121/papers/thread-sanitizer.pdf))
- ✅ Stepanov & Serebryany, *MemorySanitizer: fast detector of uninitialized memory use in C++*, CGO 2015 ([page](https://research.google/pubs/memorysanitizer-fast-detector-of-uninitialized-memory-use-in-c/))
- ✅ TSan and `std::atomic_thread_fence`: GCC `-Wtsan` ([GCC bug 97868](https://gcc.gnu.org/pipermail/gcc-bugs/2021-September/756461.html)) and the Clang warning ([llvm-project PR 166542](https://github.com/llvm/llvm-project/pull/166542/files))
- ✅ Norris & Demsky, *CDSChecker: Checking Concurrent Data Structures Written with C/C++ Atomics*, OOPSLA 2013 ([project](https://plrg.ics.uci.edu/software_page/42-2/))
- ✅ Kokologiannakis & Vafeiadis, *GenMC: A Model Checker for Weak Memory Models*, CAV 2021 ([pdf](https://plv.mpi-sws.org/genmc/cav21-paper.pdf))
- ✅ O'Callahan et al., *Engineering Record and Replay for Deployability*, USENIX ATC 2017 ([arXiv](https://arxiv.org/abs/1705.05937))
- ✅ Schumilo et al., *Hyper-Cube: High-Dimensional Hypervisor Fuzzing*, NDSS 2020 ([page](https://ndss-symposium.org/ndss-paper/hyper-cube-high-dimensional-hypervisor-fuzzing)), and *Nyx: Greybox Hypervisor Fuzzing Using Fast Snapshots and Affine Types*, USENIX Security 2021 ([slides](https://usenix.org/system/files/sec21_slides_schumilo.pdf))
- Claessen & Hughes, *QuickCheck: A Lightweight Tool for Random Testing of Haskell Programs*, ICFP 2000
- Zhou et al., *FoundationDB: A Distributed Unbundled Transactional Key Value Store*, SIGMOD 2021 (its deterministic simulation testing)
- Official documentation: Clang's AddressSanitizer, ThreadSanitizer, MemorySanitizer, UndefinedBehaviorSanitizer, Thread Safety Analysis and libFuzzer pages; GCC's instrumentation options; RapidCheck and GoogleTest READMEs

---

