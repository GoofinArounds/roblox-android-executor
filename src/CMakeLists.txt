# Phase 1 executor modules land here:
#   loader        - entry point that resolves and dlopens libroblox.so
#   linker_shim  - bionic-compatible linker path resolution + TLS
#   jni_shim      - JNI environment shim (libjnivm integration or equivalent)
#   binder_shim  - minimal Binder IPC shim

add_subdirectory(android_stubs)
add_subdirectory(linker_shim)
add_subdirectory(jni_shim)
add_subdirectory(binder_shim)

# Phase 2a: static offset dumper (file-only analysis, no runtime).
add_subdirectory(offsets)

include(CTest)

# Phase 3: Luau Runtime Research and Independent Lifecycle Validation.
add_subdirectory(phase3)

add_executable(rbx_launcher
    loader/main.cpp
)

target_link_libraries(rbx_launcher PRIVATE
    linker_shim
    jni_shim
    binder_shim
    ${CMAKE_DL_LIBS}
)

# Phase 1: export the launcher's dynamic symbols so a dlopened libroblox.so
#   can resolve host-provided gap shims such as __system_property_get.
target_link_options(rbx_launcher PRIVATE
    "-rdynamic"
)
