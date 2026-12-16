# 0002. Build libc++ 19, not 18, for the MSan preset

Status: accepted (milestone 0)

## Context

MemorySanitizer needs an instrumented C++ standard library. The toolchain is
Clang 18, so libc++ 18 was the obvious choice. Under it, `TestGuard` reported
"2 deallocation(s) with the wrong size or alignment" in tests that only build
a `std::pmr::string`.

A standalone check confirmed this is in the library, not in TwinLine. For a
long `pmr::string`, the allocate and deallocate sizes it passes to its
memory resource were:

| standard library | allocate | deallocate |
|---|---|---|
| libstdc++ (GCC 13) | 24 | 24 |
| libc++ 18 | 25 | 24 |
| libc++ 19.1.7 | 26 | 26 |

libc++ 18's `basic_string` passes the wrong size to a sized deallocation.
This is a known bug that is fixed upstream (LLVM pull requests 90292 and
110210; FreeBSD bug 279560 hit the same issue).

## Decision

`docker/sanitizers/build_libcxx.sh` defaults to `LLVM_TAG=llvmorg-19.1.7`.
libc++ 19 still builds and runs with Clang 18. `twltst_testguard.t.cpp`
case 8 is a regression test: a `pmr::string` must free exactly what it
allocated.

## Consequences

The MSan preset passes with the size check on. Upgrading libc++ again means
re-running case 8 under the new build.
