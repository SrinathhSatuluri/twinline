# Integration tests: pytest drives the real binaries (see tests/integration).
find_package(Python3 COMPONENTS Interpreter)
if(NOT Python3_FOUND)
    message(WARNING "Python 3 not found: integration tests are not registered")
    return()
endif()
execute_process(COMMAND ${Python3_EXECUTABLE} -c "import pytest"
                RESULT_VARIABLE pytest_missing OUTPUT_QUIET ERROR_QUIET)
if(pytest_missing)
    message(WARNING "pytest not importable: integration tests are not registered")
    return()
endif()

# One CTest entry per preset marker. 'quick' runs in every build, including
# the sanitized ones; 'pr' and 'nightly' are selected by CTest label.
foreach(marker quick pr nightly)
    set(name integration.${marker})
    add_test(NAME ${name}
             COMMAND ${Python3_EXECUTABLE} -m pytest
                     ${CMAKE_CURRENT_SOURCE_DIR}/integration
                     -m ${marker} -p no:cacheprovider -q
                     --twl-build-dir ${CMAKE_BINARY_DIR})
    set_tests_properties(${name} PROPERTIES LABELS "integration;${marker}")
    twl_set_test_environment(${name})
endforeach()
