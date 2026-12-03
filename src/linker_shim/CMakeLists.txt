add_library(linker_shim STATIC
    linker_shim.cpp
)

target_include_directories(linker_shim PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)
