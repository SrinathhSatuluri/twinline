#!/usr/bin/env bash
# Configure, build and test TwinLine under one sanitizer preset.
# Usage: run_sanitizer.sh <asan|ubsan|tsan|msan> [source-dir]
set -euo pipefail

KIND="${1:?usage: run_sanitizer.sh <asan|ubsan|tsan|msan> [source-dir]}"
SRC="${2:-/src}"
case "${KIND}" in
    asan|ubsan) PRESET=asan-ubsan ;;
    tsan)       PRESET=tsan ;;
    msan)       PRESET=msan
                : "${TWL_LIBCXX_ROOT:?msan needs TWL_LIBCXX_ROOT (an MSan-built libc++)}" ;;
    *) echo "unknown sanitizer: ${KIND}" >&2; exit 2 ;;
esac

cd "${SRC}"
export CC="${CC:-clang}" CXX="${CXX:-clang++}"
cmake --preset "${PRESET}"
cmake --build --preset "${PRESET}"
ctest --preset "${PRESET}"
