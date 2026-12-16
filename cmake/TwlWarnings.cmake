# Warnings applied to TwinLine's own targets (not to third-party code).
add_library(twl_warnings INTERFACE)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(twl_warnings INTERFACE
        -Wall -Wextra -Wpedantic
        -Wconversion -Wsign-conversion -Wshadow
        -Wnon-virtual-dtor -Wold-style-cast -Wcast-align
        -Wnull-dereference -Wdouble-promotion -Wformat=2
        -Wimplicit-fallthrough -Wundef)
    if(TWL_WERROR)
        target_compile_options(twl_warnings INTERFACE -Werror)
    endif()
endif()
