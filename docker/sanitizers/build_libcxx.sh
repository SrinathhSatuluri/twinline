#!/usr/bin/env bash
# Build LLVM's libc++ (and libc++abi) instrumented with one sanitizer.
#
# MemorySanitizer reports false positives unless every linked library,
# the C++ standard library included, is instrumented. This script builds
# libc++ from the LLVM sources with the given sanitizer so the msan preset
# can link against it. The same approach as BlazingMQ's
# docker/sanitizers/build_sanitizer.sh, reduced to what TwinLine needs.
#
# Usage: build_libcxx.sh <LLVM_USE_SANITIZER value> <install-prefix>
#   e.g. build_libcxx.sh MemoryWithOrigins /opt/libcxx-msan
#
# Runs natively or inside docker/sanitizers/Dockerfile. Needs clang,
# cmake, ninja and git.
set -euo pipefail

SANITIZER="${1:?usage: build_libcxx.sh <MemoryWithOrigins|Address|Thread|Undefined> <install-prefix>}"
PREFIX="${2:?usage: build_libcxx.sh <sanitizer> <install-prefix>}"
# libc++ 19, not 18: libc++ 18's basic_string passes the wrong size to a
# sized deallocation (allocates n+1, frees n), which TwinLine's test guard
# reports as a mismatch. Fixed in libc++ 19, which still supports Clang 18.
# See docs/decisions/0002-libcxx-19-for-msan.md.
LLVM_TAG="${LLVM_TAG:-llvmorg-19.1.7}"
WORK="${WORK:-$(mktemp -d)}"
JOBS="${JOBS:-$(nproc)}"

SRC="${WORK}/llvm-project"
if [[ ! -d "${SRC}" ]]; then
    git clone --depth 1 --branch "${LLVM_TAG}" --filter=blob:none --sparse \
        https://github.com/llvm/llvm-project.git "${SRC}"
    git -C "${SRC}" sparse-checkout set \
        runtimes libcxx libcxxabi libunwind cmake llvm/cmake llvm/utils third-party
fi

EXTRA=()
if [[ "${SANITIZER}" == Memory* ]]; then
    # As in BlazingMQ's sanitizers.json: libc++abi must not use LLVM's
    # unwinder in the MSan build.
    EXTRA+=(-DLIBCXXABI_USE_LLVM_UNWINDER=OFF)
fi

cmake -G Ninja -S "${SRC}/runtimes" -B "${WORK}/build" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_C_COMPILER=clang \
    -DCMAKE_CXX_COMPILER=clang++ \
    -DCMAKE_INSTALL_PREFIX="${PREFIX}" \
    -DLLVM_ENABLE_RUNTIMES="libcxx;libcxxabi" \
    -DLLVM_USE_SANITIZER="${SANITIZER}" \
    -DLLVM_INCLUDE_TESTS=OFF \
    -DLIBCXX_INCLUDE_TESTS=OFF \
    -DLIBCXX_INCLUDE_BENCHMARKS=OFF \
    -DLIBCXXABI_INCLUDE_TESTS=OFF \
    "${EXTRA[@]}"
cmake --build "${WORK}/build" -j "${JOBS}" --target install-cxx install-cxxabi
echo "Instrumented libc++ (${SANITIZER}) installed in ${PREFIX}"
