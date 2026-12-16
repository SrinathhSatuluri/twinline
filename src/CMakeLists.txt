# ---------------------------------------------------------------------------
# twl: TwinLine's components. Each component is a .h/.cpp/.t.cpp triple.
# ---------------------------------------------------------------------------
if(NOT TWL_CONTRACT_LEVEL MATCHES "^(SAFE|DEFAULT|OPT)$")
    message(FATAL_ERROR "TWL_CONTRACT_LEVEL must be SAFE, DEFAULT or OPT, got '${TWL_CONTRACT_LEVEL}'")
endif()

add_library(twl
    twl/twl_contract.cpp)
target_include_directories(twl PUBLIC twl)
target_compile_definitions(twl PUBLIC TWL_CONTRACT_LEVEL_${TWL_CONTRACT_LEVEL})
target_link_libraries(twl PRIVATE twl_warnings)
