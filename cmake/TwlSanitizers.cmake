# Sanitizer, coverage and libFuzzer instrumentation.
#
# Instrumentation is applied to every target, third-party code included:
# ThreadSanitizer and MemorySanitizer give false positives on code that
# wasn't compiled with them. For MemorySanitizer that includes the C++
# standard library, so the memory preset links an instrumented libc++
# (see docker/sanitizers/build_libcxx.sh).

if(TWL_SANITIZER)
    if(NOT CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        message(FATAL_ERROR "TWL_SANITIZER needs GCC or Clang")
    endif()
    add_compile_options(-fsanitize=${TWL_SANITIZER} -fno-omit-frame-pointer -g)
    add_link_options(-fsanitize=${TWL_SANITIZER})
    if(TWL_SANITIZER MATCHES "undefined")
        add_compile_options(-fno-sanitize-recover=all)
    endif()
    if(TWL_SANITIZER MATCHES "memory")
        if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
            message(FATAL_ERROR "The memory sanitizer is Clang only")
        endif()
        if(NOT TWL_LIBCXX_ROOT OR NOT EXISTS "${TWL_LIBCXX_ROOT}/include/c++/v1")
            message(FATAL_ERROR
                "The memory sanitizer needs an MSan-instrumented libc++. "
                "Build one with docker/sanitizers/build_libcxx.sh and set "
                "TWL_LIBCXX_ROOT (or the TWL_LIBCXX_ROOT environment variable "
                "for the msan preset). Got: '${TWL_LIBCXX_ROOT}'")
        endif()
        # Compile against the instrumented headers only; -stdlib=libc++ is
        # a link-time choice here (at compile time -nostdinc++ makes it unused).
        add_compile_options(-fsanitize-memory-track-origins=2
                            -nostdinc++
                            -isystem "${TWL_LIBCXX_ROOT}/include/c++/v1"
                            -D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_DEBUG)
        add_link_options(-stdlib=libc++
                         -L "${TWL_LIBCXX_ROOT}/lib"
                         "-Wl,-rpath,${TWL_LIBCXX_ROOT}/lib"
                         -lc++abi)
    endif()
endif()

if(TWL_COVERAGE)
    if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        message(FATAL_ERROR "TWL_COVERAGE uses Clang source-based coverage")
    endif()
    add_compile_options(-fprofile-instr-generate -fcoverage-mapping)
    add_link_options(-fprofile-instr-generate)
endif()

if(TWL_LIBFUZZER)
    if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        message(FATAL_ERROR "TWL_LIBFUZZER needs Clang")
    endif()
    # Coverage instrumentation for all code, so libFuzzer is guided by the
    # library under test and not only by the fuzz target's own file. Only
    # the fuzz executables link the libFuzzer driver (-fsanitize=fuzzer).
    add_compile_options(-fsanitize=fuzzer-no-link)
endif()

# ---------------------------------------------------------------------------
# Sanitizer runtime options come from one file, etc/sanitizers.json, as in
# BlazingMQ. twl_sanitizer_environment() turns the entries for the active
# sanitizers into "ASAN_OPTIONS=a=1:b=2" strings for test ENVIRONMENT.
# ---------------------------------------------------------------------------
function(twl_sanitizer_environment out_var)
    set(result "")
    if(TWL_SANITIZER)
        file(READ "${PROJECT_SOURCE_DIR}/etc/sanitizers.json" json)
        set(names "")
        if(TWL_SANITIZER MATCHES "address")
            list(APPEND names asan)
        endif()
        if(TWL_SANITIZER MATCHES "undefined")
            list(APPEND names ubsan)
        endif()
        if(TWL_SANITIZER MATCHES "thread")
            list(APPEND names tsan)
        endif()
        if(TWL_SANITIZER MATCHES "memory")
            list(APPEND names msan)
        endif()
        foreach(name IN LISTS names)
            string(JSON env_obj GET "${json}" "${name}" "environment")
            string(JSON n_vars LENGTH "${env_obj}")
            math(EXPR last "${n_vars} - 1")
            foreach(i RANGE ${last})
                string(JSON var MEMBER "${env_obj}" ${i})
                string(JSON opts GET "${env_obj}" "${var}")
                string(JSON n_opts LENGTH "${opts}")
                math(EXPR last_opt "${n_opts} - 1")
                set(pairs "")
                foreach(j RANGE ${last_opt})
                    string(JSON key MEMBER "${opts}" ${j})
                    string(JSON value GET "${opts}" "${key}")
                    string(REPLACE "%SRC%" "${PROJECT_SOURCE_DIR}" value "${value}")
                    list(APPEND pairs "${key}=${value}")
                endforeach()
                list(JOIN pairs ":" joined)
                list(APPEND result "${var}=${joined}")
            endforeach()
        endforeach()
    endif()
    set(${out_var} "${result}" PARENT_SCOPE)
endfunction()
