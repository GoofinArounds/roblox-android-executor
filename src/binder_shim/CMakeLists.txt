add_library(binder_shim STATIC
    binder_shim.cpp
)

target_include_directories(binder_shim PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)
