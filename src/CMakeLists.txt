# ---------------------------------------------------------------------------
# twl: TwinLine's components. Each component is a .h/.cpp/.t.cpp triple.
# ---------------------------------------------------------------------------
if(NOT TWL_CONTRACT_LEVEL MATCHES "^(SAFE|DEFAULT|OPT)$")
    message(FATAL_ERROR "TWL_CONTRACT_LEVEL must be SAFE, DEFAULT or OPT, got '${TWL_CONTRACT_LEVEL}'")
endif()

add_library(twl
    twl/twl_clock.cpp
    twl/twl_contract.cpp
    twl/twl_log.cpp
    twl/twl_moldparser.cpp)
target_include_directories(twl PUBLIC twl)
target_compile_definitions(twl PUBLIC TWL_CONTRACT_LEVEL_${TWL_CONTRACT_LEVEL})
target_link_libraries(twl PRIVATE twl_warnings)

if(NOT TWL_BUILD_TESTS)
    return()
endif()

# ---------------------------------------------------------------------------
# twltst: test support, the counterpart of BlazingMQ's bmqtst package.
# ---------------------------------------------------------------------------
twl_fetch_googletest()

add_library(twltst
    twltst/twltst_contract.cpp
    twltst/twltst_countingresource.cpp
    twltst/twltst_scopedlogobserver.cpp
    twltst/twltst_testguard.cpp)
target_include_directories(twltst PUBLIC twltst)
target_link_libraries(twltst PUBLIC twl GTest::gtest GTest::gtest_main PRIVATE twl_warnings)

# One test driver per component.
twl_add_test_driver(twl_clock       SOURCES twl/twl_clock.t.cpp)
twl_add_test_driver(twl_contract    SOURCES twl/twl_contract.t.cpp)
twl_add_test_driver(twl_log         SOURCES twl/twl_log.t.cpp)
twl_add_test_driver(twl_moldparser  SOURCES twl/twl_moldparser.t.cpp)
twl_add_test_driver(twltst_testguard SOURCES twltst/twltst_testguard.t.cpp)
