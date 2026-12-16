# Sanitizer image for TwinLine: Clang 18 plus a libc++ built with
# MemorySanitizer, so the msan preset runs with an instrumented standard
# library. Modelled on BlazingMQ's docker/sanitizers image.
#
# Build from the repository root:
#   docker build -f docker/sanitizers/Dockerfile -t twinline-sanitizers .
# Run one sanitizer over the tree mounted at /src:
#   docker run --rm -v "$PWD:/src" twinline-sanitizers msan
FROM ubuntu:24.04

ARG LLVM_TAG=llvmorg-19.1.7
ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update \
 && apt-get install -y --no-install-recommends \
        ca-certificates git cmake ninja-build python3 python3-pytest \
        clang-18 libclang-rt-18-dev llvm-18 g++ \
 && rm -rf /var/lib/apt/lists/* \
 && ln -s /usr/bin/clang-18 /usr/local/bin/clang \
 && ln -s /usr/bin/clang++-18 /usr/local/bin/clang++

COPY docker/sanitizers/build_libcxx.sh /usr/local/bin/build_libcxx.sh
RUN CC=clang CXX=clang++ LLVM_TAG=${LLVM_TAG} WORK=/tmp/llvm \
        /usr/local/bin/build_libcxx.sh MemoryWithOrigins /opt/libcxx-msan \
 && rm -rf /tmp/llvm

ENV TWL_LIBCXX_ROOT=/opt/libcxx-msan
COPY docker/sanitizers/run_sanitizer.sh /usr/local/bin/run_sanitizer.sh
WORKDIR /src
ENTRYPOINT ["/usr/local/bin/run_sanitizer.sh"]
CMD ["msan"]
