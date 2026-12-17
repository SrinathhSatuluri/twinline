# Research library

Items marked ✅ were checked against a live source and carry a link. Unmarked
items are standard references that were not re-checked; find them by title and
venue, since titles are stable and URLs move.

## Conference talks: trading and low latency

| Talk | Venue | Why |
|---|---|---|
| ✅ Carl Cook, *When a Microsecond Is an Eternity: High Performance Trading Systems in C++* | CppCon 2017 ([isocpp](https://isocpp.org/blog/2018/09/cppcon-2017-when-a-microsecond-is-an-eternity-high-performance-trading-syst), [slides](https://www.smallake.kr/wp-content/uploads/2023/04/When-a-Microsecond-Is-an-Eternity-Carl-Cook-CppCon-2017.pdf)) | The canonical starting talk: hot path, cache warming, no allocations, measurement. |
| ✅ Carl Cook, *The Speed Game: Automated Trading in C++* | Meeting C++ 2016 ([slides](https://meetingcpp.com/files/mcpp/2016/Carl%20Cook%20-%20The%20Speed%20Game-%20Automated%20trading%20in%20C++.pdf)) | An earlier and more compact version. |
| ✅ David Gross, *When Nanoseconds Matter: Ultrafast Trading Systems in C++* | CppCon 2024 keynote ([isocpp](https://isocpp.org/blog/2025/05/cppcon-2024-when-nanoseconds-matter-ultrafast-trading-systems-in-cpp-d), [Optiver write-up](https://www.optiver.com/insights/technology-blog/designing-low-latency-cpp-systems/)) | Concurrent queues, designing for low latency from day one. The most relevant talk for TwinLine. |
| ✅ David Gross, *Trading at Light Speed: Designing Low Latency Systems in C++* | Meeting C++ 2022 ([page](https://www.meetingcpp.com/2022/Talks/items/Trading_at_light_speed__designing_low_latency_systems_in_Cpp.html)) | Companion to the keynote. |
| ✅ Sarthak Sehgal, *Concurrency in Low-Latency Trading Systems* (SPSC tuning, RCU) | Meeting C++ 2025 ([page](https://meetingcpp.com/2025/Talks/items/Concurrency_in_Low_Latency_Trading_Systems.html)); the schedule marks it **canceled**, so check for a recording | Topic list maps directly to TwinLine. |
| ✅ Tudor Brindus, *System Jitter and Where to Find It* | Jane Street tech talk ([link](https://www.janestreet.com/tech-talks/system-jitter-and-where-to-find-it)) | Finding tail-latency sources: interrupts, SMIs, the scheduler. |
| ✅ *Safe at Any Speed: Building a Performant, Safe, Maintainable Packet Processor* | Jane Street ([link](https://janestreet.com/tech-talks/safe-at-any-speed)) | Packet processing design. |
| ✅ *How to Build an Exchange* | Jane Street ([link](https://www.janestreet.com/tech-talks/building-an-exchange/)) | The other side of the wire. Shows how feeds and recovery are designed. |
| ✅ Carl Cook (now Citadel Securities) on C++26 and performance regressions | [Citadel Securities](https://www.citadelsecurities.com/careers/career-perspectives/how-cpp26-helps-prevent-performance-regressions-in-low-latency-systems/), plus [If you can't measure it…](https://www.citadelsecurities.com/careers/career-perspectives/if-you-cant-measure-it-you-cant-improve-it/) | Measurement culture. |
| ✅ *Electronic Trading for Programmers* | ACCU 2023 ([slides PDF](https://accu.org/conf-docs/PDFs_2023/XElectronicTradingforProgrammers.pdf)) | Domain primer. |
| Nimrod Sapir, *High-Frequency Trading and Ultra Low Latency Development Techniques* | Core C++ 2019 | Practical checklist. |
| Mateusz Pusz, *Striving for Ultimate Low Latency* | code::dive / Meeting C++ | Compiler and hardware-level techniques. |

## Conference talks: hardware, concurrency, performance (the fundamentals)

- Herb Sutter, *atomic<> Weapons: The C++ Memory Model and Modern Hardware* (C++ and Beyond 2012, 2 parts). Required viewing before writing any lock-free code.
- Fedor Pikus, *Read, Copy, Update, then what? RCU for non-kernel programmers* (CppCon 2017); *C++ atomics, from basic to advanced* (CppCon 2017); *Branchless Programming in C++* (CppCon 2021).
- Timur Doumler, *Want fast C++? Know your hardware!* (CppCon 2016); *Real-time programming with the C++ standard library* (CppCon 2021).
- Chandler Carruth, *Tuning C++: Benchmarks, and CPUs, and Compilers! Oh My!* (CppCon 2015); *Efficiency with Algorithms, Performance with Data Structures* (CppCon 2014).
- Mike Acton, *Data-Oriented Design and C++* (CppCon 2014).
- Scott Meyers, *CPU Caches and Why You Care* (code::dive 2014).
- Matt Kulukundis, *Designing a Fast, Efficient, Cache-friendly Hash Table, Step by Step* (CppCon 2017, Abseil Swiss tables).
- Tony Van Eerd, *Lock-free by Example* (CppCon 2014–2016 series).
- Andrei Alexandrescu, *Speed Is Found in the Minds of People* (CppCon 2019).
- Bryce Adelstein Lelbach, *The C++20 Synchronization Library* (CppCon 2019).
- Alfred Bratterud ✅, *#include &lt;os&gt;: From bootloader to REST API with the new C++* (CppCon 2016), and *Deconstructing the OS* (CppCon 2017) ([IncludeOS blog](https://includeos.org/blog/2017/cppcon-2017.html)). Most relevant to Microvisor.

## Systems research papers

**Kernel bypass and microsecond-scale OS** (for both projects)
- ✅ Zhang et al., *The Demikernel Datapath OS Architecture for Microsecond-scale Datacenter Systems*, SOSP 2021 ([pdf](https://homes.cs.washington.edu/~patelp1/papers/demikernel-sosp21.pdf))
- ✅ Belay et al., *IX: A Protected Dataplane Operating System for High Throughput and Low Latency*, OSDI 2014 ([pdf](https://pdos.csail.mit.edu/6.S081/2018/readings/osdi14-paper-belay.pdf))
- Ousterhout et al., *Shenango*, NSDI 2019; Fried et al., *Caladan*, OSDI 2020 (✅ summarized in [Fried's MIT thesis](https://dspace.mit.edu/handle/1721.1/164061))
- Peter et al., *Arrakis: The Operating System is the Control Plane*, OSDI 2014
- Kalia et al., *Datacenter RPCs can be General and Fast (eRPC)*, NSDI 2019 (best paper)
- Jeong et al., *mTCP*, NSDI 2014; Kaufmann et al., *TAS: TCP Acceleration as an OS Service*, EuroSys 2019
- Marty et al., *Snap: a Microkernel Approach to Host Networking*, SOSP 2019
- ✅ *Understanding Delays in AF_XDP-based Applications*, arXiv 2402.10513 ([pdf](https://arxiv.org/pdf/2402.10513)). Use it as the measurement-methodology template.
- ✅ *Comparing UPF Dataplane I/O Modes: AF_PACKET, AF_XDP, CNDP, DPDK*, arXiv 2608.14589 ([pdf](https://arxiv.org/pdf/2608.14589))
- ✅ TU Darmstadt, *wakeup call* (DaMoN), which argues io_uring alone is ≥6× the per-message budget ([pdf](https://www.informatik.tu-darmstadt.de/media/systems/pdf_publications/wakeup_call_damon.pdf))

**FPGA and feed handlers** (for TwinLine context)
- ✅ Morris, Thomas & Luk, *FPGA Accelerated Low-Latency Market Data Feed Processing*, HOTI 2009 ([pdf](https://www.doc.ic.ac.uk/~wl/papers/09/hoti09dt.pdf))
- ✅ Denholm et al., *Network-level FPGA Acceleration of Low Latency Market Data Feed Arbitration*, IEICE ([pdf](https://www.doc.ic.ac.uk/%7Ewl/papers/15/ieice14.pdf)). This is the exact problem TwinLine solves in software.
- ✅ *Low-Latency FPGA Based Financial Data Feed Handler*, FCCM 2011 (DOI 10.1109/FCCM.2011.50)
- ✅ Columbia CSEE 4840 student design, *Market Data Parser* (ITCH 5.0 on DE1-SoC) ([pdf](https://www.cs.columbia.edu/~sedwards/classes/2026/4840-spring/designs/Market-Data-Parser.pdf))

**Virtualization and unikernels** (for Microvisor)
- Agache et al., *Firecracker: Lightweight Virtualization for Serverless Applications*, NSDI 2020
- Kuenzer et al., *Unikraft: Fast, Specialized Unikernels the Easy Way*, EuroSys 2021 (best paper)
- Belay et al., *Dune: Safe User-level Access to Privileged CPU Features*, OSDI 2012
- Engler et al., *Exokernel*, SOSP 1995; Madhavapeddy et al., *Unikernels: Library Operating Systems for the Cloud*, ASPLOS 2013
- Kivity et al., *kvm: the Linux Virtual Machine Monitor*, OLS 2007 (✅ a KVM/QEMU reading is in [UCSD CSE291](https://cseweb.ucsd.edu/~yiying/cse291-spring24/reading/KVM-QEMU.pdf))
- Xu & Kjolstad, *Copy-and-Patch Compilation*, OOPSLA 2021

**Measurement methodology** (how every number in both projects is produced)
- ✅ Mytkowicz, Diwan, Hauswirth & Sweeney, *Producing Wrong Data Without Doing Anything Obviously Wrong!*, ASPLOS 2009 ([page](https://sape.inf.usi.ch/publications/asplos09))
- ✅ Kalibera & Jones, *Rigorous Benchmarking in Reasonable Time*, ISMM 2013 ([page](https://evaluate.inf.usi.ch/node/364))
- ✅ Hoefler & Belli, *Scientific Benchmarking of Parallel Computing Systems: Twelve Ways to Tell the Masses when Reporting Performance Results*, SC15 ([page](https://evaluate.inf.usi.ch/node/366))
- ✅ Gil Tene, *How NOT to Measure Latency*, QCon SF 2015 ([slides](https://videog.infoq.com/downloads/pdfdownloads/presentations/QConSF2015-GilTene-HowNOTtomeasureLatency.pdf)), on coordinated omission
- ✅ Akidau et al., *The Dataflow Model*, VLDB 2015 ([pdf](https://www.vldb.org/pvldb/vol8/p1792-Akidau.pdf)), on event time versus processing time
- ✅ Abadi, Madden & Hachem, *Column-Stores vs. Row-Stores*, SIGMOD 2008 ([pdf](https://users.cs.utah.edu/~pandey/courses/cs6530/fall22/papers/rowvcolumn/abadi-sigmod08.pdf))

**Concurrency theory and data structures**
- Michael & Scott, *Simple, Fast, and Practical Non-Blocking and Blocking Concurrent Queue Algorithms*, PODC 1996
- Morrison & Afek, *Fast Concurrent Queues for x86 Processors (LCRQ)*, PPoPP 2013
- Boehm, *Can Seqlocks Get Along With Programming Language Memory Models?*, MSPC 2012
- Thompson, Farley et al., *Disruptor: High performance alternative to bounded queues* (LMAX technical paper, ✅ [repo](https://github.com/LMAX-Exchange/disruptor))
- ✅ Martin Fowler, *The LMAX Architecture* ([article](https://www.martinfowler.com/articles/lmax.html)): single-writer business logic and event sourcing
- Lozi et al., *The Linux Scheduler: a Decade of Wasted Cores*, EuroSys 2016
- Langdale & Lemire, *Parsing Gigabytes of JSON per Second* (simdjson), VLDB Journal 2019. A SIMD parsing masterclass.

## Quant and market-microstructure papers (the "why" behind HFT)

- Budish, Cramton & Shim, *The High-Frequency Trading Arms Race: Frequent Batch Auctions as a Market Design Response*, QJE 2015
- Aquilina, Budish & O'Neill, *Quantifying the High-Frequency Trading Arms Race*, QJE 2022 (latency-arbitrage races measured on LSE message data)
- Hasbrouck & Saar, *Low-Latency Trading*, Journal of Financial Markets 2013
- Avellaneda & Stoikov, *High-Frequency Trading in a Limit Order Book*, Quantitative Finance 2008
- Cont, Kukanov & Stoikov, *The Price Impact of Order Book Events*, J. Financial Econometrics 2014
- Cartea, Jaimungal & Penalva, *Algorithmic and High-Frequency Trading* (book, Cambridge 2015)
- Bouchaud, Bonart, Donier & Gould, *Trades, Quotes and Prices* (book, Cambridge 2018)
- Larry Harris, *Trading and Exchanges: Market Microstructure for Practitioners* (book). The domain bible.
- Joel Hasbrouck, *Empirical Market Microstructure* (Oxford, 2007). How researchers actually work with trade and quote data.
- Marcos López de Prado, *Advances in Financial Machine Learning* (Wiley, 2018). Data structures, labelling and backtesting discipline for quant research.
- ✅ Holden & Jacobsen, *Liquidity Measurement Problems in Fast, Competitive Markets*, *Journal of Finance* 2014 ([SSRN](https://papers.ssrn.com/ab_id=2154000)). Why timestamp precision matters.
- ✅ Bailey, Borwein, López de Prado & Zhu, *The Probability of Backtest Overfitting*, *Journal of Computational Finance* ([SSRN](https://papers.ssrn.com/abstract=2326253))

## Regulation and incident reports (primary sources)

- ✅ EU Commission Delegated Regulation 2017/574 (MiFID II RTS 25), clock synchronisation: HFT within 100 µs of UTC, 1 µs granularity ([NPL fact sheet](https://www.npl.co.uk/getattachment/0234c718-8daf-40fc-b610-e0a7a8a025e4/NPLTime-Fact-sheet.pdf?lang=en-GB)); read the regulation's final text for exact figures.
- ✅ SEC, Knight Capital Americas LLC, Release No. 70694 (16 Oct 2013), the first enforcement under market access rule 15c3-5 ([press release](https://www.sec.gov/news/press-release/2013-222)). Required reading on why systems must fail loudly.
- ✅ NASDAQ TotalView-ITCH 5.0 specification ([pdf](https://nasdaqtrader.com/content/technicalsupport/specifications/dataproducts/NQTVITCHspecification.pdf)) and ITCH FAQ ([pdf](https://m.nasdaqtrader.com/Content/TechnicalSupport/FAQs/ITCH_FAQ.pdf)).

## Books and long-form references

- Ulrich Drepper, *What Every Programmer Should Know About Memory* (2007)
- Denis Bakhvalov, *Performance Analysis and Tuning on Modern CPUs* (free online)
- Agner Fog, *Optimization manuals* (instruction tables, microarchitecture guide)
- Paul McKenney, *Is Parallel Programming Hard, And, If So, What Can You Do About It?* (free)
- Herlihy & Shavit, *The Art of Multiprocessor Programming*
- Anthony Williams, *C++ Concurrency in Action* (2nd ed.)
- Brendan Gregg, *Systems Performance* (2nd ed.) and *BPF Performance Tools*
- Sourabh Ghosh, *Building Low Latency Applications with C++* (Packt 2023). A full trading stack and a useful baseline to outdo.
- Intel SDM Vol. 3 (system programming) and the OSDev wiki, for Microvisor
- Exchange specs: NASDAQ *TotalView-ITCH 5.0*, *MoldUDP64*, *SoupBinTCP*, *OUCH*, for TwinLine

## Open-source code worth reading

| Project | Read it for |
|---|---|
| LMAX Disruptor (Java) ✅, and C++ ports | Sequence barriers, broadcast ring |
| Erik Rigtorp: `SPSCQueue`, `MPMCQueue`, `Seqlock` (github.com/rigtorp) | Small, correct lock-free structures |
| Aeron and Simple Binary Encoding (real-logic) | Reliable UDP, NAK-based recovery, zero-copy codecs |
| Seastar (ScyllaDB) | Shard-per-core, user-space networking in C++ |
| ✅ BlazingMQ (Bloomberg) | A production C++ test harness: per-component test drivers, allocator-checking test guards, sanitizer images, pytest integration fixtures, protocol fuzzing, TLA+ |
| folly, Abseil | Production concurrency primitives, Swiss tables |
| DPDK, `xdp-tools`/`libxdp`, liburing | Kernel-bypass APIs |
| OpenOnload / `ef_vi` (AMD/Solarflare) | What trading firms actually deploy |
| ✅ roq-trading (github.com/roq-trading) | Open low-latency trading APIs and tools |
| Firecracker, Cloud Hypervisor (Rust), ✅ `lvmm` (C++ VMM on KVM) | VMM structure for Microvisor |
| IncludeOS, Unikraft, OSv | Unikernels in C/C++ |
| xv6 (MIT 6.S081) | Smallest readable kernel |
| HdrHistogram, Google Benchmark, nanobench | Measuring tails correctly |

## Trading competitions and hackathons

An honest note first: searches turned up **no verifiable award-winning hackathon project that is both C++ and low-latency**. Most winning trading-competition code is Python, because the competitions run strategies in Python sandboxes. What exists:

- ✅ **IMC Prosperity** ([site](https://prosperity.imc.com/)). It's the largest student trading competition: Prosperity 4 had 30,703 participants. ✅ The [Prosperity 1 winner announcement](https://prnewswire.com/news-releases/imc-announces-team-of-australian-students-as-winner-of-prosperity-global-trading-competition-301796807.html) names ANU team StartupVacuumBubble. Team write-ups: ✅ [Prosperity 3 blog](https://kinshu0.github.io/jekyll/update/2025/07/06/prosperity-3.html), ✅ [UT team report](https://bhavyakansal1.github.io/IMC-UT-Prosperity-Team-Report/).
- ✅ **Optiver Ready Trader Go.** Its framework offers C++ and Python templates (e.g., [this repo](https://www.github.com/RomanPilyushin/Optiver-Ready-Trader-Go)).
- ✅ **HTB VI.** This team won an Optiver challenge at a hackathon ([repo](https://github.com/nout-kleef/HTB-VI)).
- ✅ **QuantChallenge 2025.** It provides a C++ starter ([repo](https://github.com/QuentOne/quantchallenge-starter)).
- ✅ **Kraken Forge Hackathon.** Entries include C++ low-latency WebSocket and market-data SDKs ([Wirekrak](https://taikai.network/kraken/hackathons/kraken-forge/projects/cmjjw6tfj00k8mmhq5qpp8231/idea), [kraken-sdk](https://taikai.network/kraken/hackathons/kraken-forge/projects/cmj4l6nfl00c94yjfjn60p2ng/idea)). Placements weren't confirmed.
- ✅ **eBPF Summit 2025 Hackathon.** Winners include `SCX_MUS`, a `sched_ext` scheduler ([recap](https://isovalent.com/blog/post/ebpf-summit-2025-this-year-its-a-hackathon/)). This is the closest "award-winning low-level hackathon" result.
- **Jane Street ETC (Electronic Trading Challenge).** It's invite-only, and teams build bots against a simulated exchange over a TCP/JSON protocol. Participants often use C++ or OCaml for speed.
- ✅ **Research awards** as a stand-in for hackathon awards: *bpf_fault* (Columbia) won a best paper award at SOSP 2026 ([article](https://www.engineering.columbia.edu/about/news/columbia-researchers-win-best-paper-sosp-2026-work-linux-memory-management)). Unikraft and eRPC also won best paper awards, as listed above.

## Architecture and design paradigms (what to apply where)

| Paradigm | Where in TwinLine | Where in Microvisor |
|---|---|---|
| **Mechanical sympathy** (design for caches, prefetch, branch predictor) | Cache-line-aligned SPSC ring slots, a hot/cold split of message structs | Guest page-table layout, huge-page guest RAM |
| **Single-writer principle** | One arbiter thread owns sequence state; everyone else reads | One vCPU thread owns its `kvm_run` |
| **Shard-per-core / share-nothing** (Seastar) | One RX thread per line, nothing shared on the hot path | One I/O thread per virtqueue |
| **Staged event-driven pipeline** (Disruptor, SEDA) | RX → arbiter → sink, with recovery off the hot path | Exit dispatcher → device model → backend |
| **Policy-based design / static polymorphism** (CRTP, templates, concepts) | RX backend, clock source, slow-consumer policy | Device bus, net backend (TAP/AF_XDP) |
| **Data-oriented design** (SoA vs AoS) | Per-symbol column files from the full-day decoder | Virtqueue descriptor tables |
| **Deterministic replay / event sourcing** | Journal input packets; rebuild output byte-for-byte | Snapshot + dirty-page logs |
| **Control plane / data plane split** (IX, Snap) | Arbiter never makes a system call; recovery and logging run on other threads | VMM control vs vCPU run loop |
| **Fail-fast with bounded recovery** | Gap timeout → snapshot, never stall forever | Guest triple fault → dump state and exit cleanly |
| **Measure, don't guess** | HDR histograms per stage, `perf c2c` | Exits/sec, boot time, `perf kvm stat` |

---

## Other sources

These are mostly tier 2 and tier 3 (see the research standard at the top). Use the tier 3 items as leads, not as the basis for a decision.

- ✅ (tier 3, leads only) [Optiver HFT optimization breakdown (Substack)](https://lucisqr.substack.com/p/dissecting-optivers-hft-optimization)
- ✅ [HRT engineering blog](https://hudsonrivertrading.com/hrtbeat/engineering-and-interviewing-at-hrt/)
- ✅ [Jane Street performance engineering](https://www.janestreet.com/performance-engineering/)
- ✅ [Jump Trading at CppCon](https://cppcon.org/?p=9813)
- ✅ [Pragmatic Engineer on Optiver](https://newsletter.pragmaticengineer.com/p/optiver)
- ✅ (tier 3, leads only) [Kernel bypass playbook (blog, low reliability)](https://velobot-wiki.pages.dev/article/systems/kernel-bypass-dpdk-af-xdp-io-uring-low-latency-trading-playbook/)
- ✅ [Unikernels intro tutorial (iximiuz)](https://labs.iximiuz.com/tutorials/unikernels-intro-93976514)
- ✅ [*You Are the BIOS Now*: building a KVM hypervisor (Rust, but maps 1:1 to C++)](https://hn.jakechampion.name/reader/https://yeet.cx/blog/you-are-the-bios-now)

## Other HFT ideas that aren't an order book

- **A pre-trade risk gateway.** It sits between strategy and exchange and enforces fat-finger limits, position limits, message throttles and a kill switch inside a sub-microsecond budget. It is a hard concurrency problem: risk state is shared across strategies.
- **An order-entry session layer.** Implement OUCH/FIX session semantics: logon, heartbeats, sequence reset, resend requests and throttling, with a simulated exchange that misbehaves.
- **A real-time implied-volatility surface engine.** It recomputes an options surface on every tick, using SIMD (AVX2/AVX-512), branchless Newton solvers, and incremental updates.
