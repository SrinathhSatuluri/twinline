# Fuzz targets. With TWL_LIBFUZZER each target links libFuzzer; otherwise it
# links replay_main.cpp and its seed corpus runs as a CTest regression test.
function(twl_add_fuzz_target name)
    set(target ${name}.fuzz)
    if(TWL_LIBFUZZER)
        add_executable(${target} ${name}.fuzz.cpp)
        target_compile_options(${target} PRIVATE -fsanitize=fuzzer)
        target_link_options(${target} PRIVATE -fsanitize=fuzzer)
    else()
        add_executable(${target} ${name}.fuzz.cpp replay_main.cpp)
    endif()
    target_link_libraries(${target} PRIVATE twl twl_warnings)

    set(corpus ${CMAKE_CURRENT_SOURCE_DIR}/corpus/${name})
    if(TWL_LIBFUZZER)
        # -runs=0 executes every corpus input once without mutating.
        add_test(NAME ${target}.corpus COMMAND ${target} -runs=0 ${corpus})
    else()
        add_test(NAME ${target}.corpus COMMAND ${target} ${corpus})
    endif()
    set_tests_properties(${target}.corpus PROPERTIES LABELS fuzz)
    if(COMMAND twl_set_test_environment)
        twl_set_test_environment(${target}.corpus)
    endif()
endfunction()

twl_add_fuzz_target(twl_moldparser)
