# 0003. Global operator new counting is off under Clang TSan and MSan

Status: accepted (milestone 0)

## Context

`TestGuard` replaces the global `operator new`/`delete` to count allocations
per thread, so a test fails when code on the hot path allocates behind the
test allocator's back. Clang's TSan and MSan runtimes define `operator new`
themselves and are linked statically, so a second definition fails to link.

## Decision

`TWLTST_GLOBAL_ALLOCATION_COUNTING` is 0 when Clang builds with
`thread_sanitizer` or `memory_sanitizer`, and 1 otherwise. Tests that depend
on it (`twltst_testguard.t.cpp` case 4) skip with a message instead of
passing silently.

## Consequences

The no-hidden-allocation check still runs in debug, asan-ubsan, release,
coverage and fuzz, and in GCC's TSan build, so every component is checked in
at least one preset per CI run.
