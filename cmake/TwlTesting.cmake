# Test registration helpers.

include(FetchContent)

function(twl_fetch_googletest)
    # Pinned by commit (tag v1.15.2), built with the same instrumentation as
    # everything else so the sanitizers see a consistent program.
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG b514bdc898e2951020cbdca1304b75f5950d1f59 # v1.15.2
        GIT_SHALLOW FALSE
        SYSTEM)
    FetchContent_MakeAvailable(googletest)
endfunction()

# Apply the sanitizer runtime options from etc/sanitizers.json to a test.
function(twl_set_test_environment test_name)
    twl_sanitizer_environment(env)
    if(TWL_COVERAGE)
        list(APPEND env "LLVM_PROFILE_FILE=${CMAKE_BINARY_DIR}/coverage/%p-%m.profraw")
    endif()
    if(env)
        set_property(TEST ${test_name} APPEND PROPERTY ENVIRONMENT "${env}")
    endif()
endfunction()

# twl_add_test_driver(<component> SOURCES <files> LIBS <targets>)
#
# One test driver per component, as in BlazingMQ: <component>.t.cpp becomes
# the executable <component>.t, registered with CTest under the label "unit".
function(twl_add_test_driver component)
    cmake_parse_arguments(ARG "" "" "SOURCES;LIBS" ${ARGN})
    set(target ${component}.t)
    add_executable(${target} ${ARG_SOURCES})
    target_link_libraries(${target} PRIVATE twltst ${ARG_LIBS} twl_warnings)
    add_test(NAME ${target} COMMAND ${target})
    set_tests_properties(${target} PROPERTIES LABELS unit)
    twl_set_test_environment(${target})
endfunction()
