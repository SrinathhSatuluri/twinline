cmake_minimum_required(VERSION 3.25)
project(twinline VERSION 0.0.0 LANGUAGES CXX)

# ---------------------------------------------------------------------------
# Options. Every preset in CMakePresets.json is a combination of these.
# ---------------------------------------------------------------------------
if(NOT DEFINED CMAKE_CXX_STANDARD)
    set(CMAKE_CXX_STANDARD 20)
endif()
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(TWL_BUILD_TESTS "Build unit tests and register integration tests" ON)
option(TWL_BUILD_FUZZERS "Build fuzz targets" ON)
option(TWL_LIBFUZZER "Link fuzz targets with libFuzzer (Clang only); otherwise build corpus replayers" OFF)
option(TWL_COVERAGE "Instrument for source-based coverage (Clang only)" OFF)
option(TWL_WERROR "Treat warnings as errors" ON)
set(TWL_SANITIZER "" CACHE STRING "Comma-separated -fsanitize= list: address,undefined | thread | memory | empty")
set(TWL_CONTRACT_LEVEL "SAFE" CACHE STRING "Contract checks compiled in: SAFE, DEFAULT or OPT")
set_property(CACHE TWL_CONTRACT_LEVEL PROPERTY STRINGS SAFE DEFAULT OPT)
set(TWL_LIBCXX_ROOT "" CACHE PATH "Instrumented libc++ install prefix (required for the memory sanitizer)")

enable_testing()

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(TwlWarnings)
include(TwlSanitizers)
include(TwlTesting)

add_subdirectory(src)
add_subdirectory(apps)
if(TWL_BUILD_FUZZERS)
    add_subdirectory(fuzz)
endif()
if(TWL_BUILD_TESTS)
    add_subdirectory(tests)
endif()
