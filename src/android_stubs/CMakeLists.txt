# Phase 1 - Android system gap-shim stub libraries.
#
# Each stub satisfies one of libroblox.so's DT_NEEDED entries with benign
# implementations that log invocations via fprintf(stderr, "[stub] ...").
# UNVERIFIED: stub signatures mirror the Android API surface only approximately;
#   live validation against the real libroblox.so is pending Phase 1.
#
# -Wunused-parameter is disabled for this directory only. These libraries exist to
#   satisfy an ABI: the parameter list must match the Android prototype byte for
#   byte, but the bodies deliberately consume nothing. Every other warning
#   (-Wall -Wextra -Wpedantic -Wbuiltin-declaration-mismatch) stays on, so a
#   prototype drift is still caught here; see docs/PHASE_1_6_GATE.md.
add_compile_options(
    $<$<OR:$<CXX_COMPILER_ID:GNU>,$<CXX_COMPILER_ID:Clang>>:-Wno-unused-parameter>
)

add_library(stub_android SHARED android_stub.cpp)
set_target_properties(stub_android PROPERTIES
    OUTPUT_NAME android
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/android_stubs
)

add_library(stub_log SHARED log_stub.cpp)
set_target_properties(stub_log PROPERTIES
    OUTPUT_NAME log
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/android_stubs
)

add_library(stub_openmaxal SHARED openmaxal_stub.cpp)
set_target_properties(stub_openmaxal PROPERTIES
    OUTPUT_NAME OpenMAXAL
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/android_stubs
)

add_library(stub_medialndk SHARED medialndk_stub.cpp)
set_target_properties(stub_medialndk PROPERTIES
    OUTPUT_NAME mediandk
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/android_stubs
)

add_library(stub_glesv2 SHARED gles2_provider.cpp)
set_target_properties(stub_glesv2 PROPERTIES
    OUTPUT_NAME GLESv2
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/android_stubs
)

add_library(stub_egl SHARED egl_provider.cpp)
set_target_properties(stub_egl PROPERTIES
    OUTPUT_NAME EGL
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/android_stubs
)

add_library(stub_opensles SHARED opensles_stub.cpp)
set_target_properties(stub_opensles PROPERTIES
    OUTPUT_NAME OpenSLES
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/android_stubs
)

add_library(provider_libc SHARED libc_provider.cpp libc_provider_extra.cpp)
set_target_properties(provider_libc PROPERTIES
    OUTPUT_NAME c
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/android_stubs
)
target_link_options(provider_libc PRIVATE
    "-Wl,--version-script=${CMAKE_SOURCE_DIR}/src/android_stubs/libc_provider.map"
)

add_library(provider_libm SHARED libm_provider.cpp)
set_target_properties(provider_libm PROPERTIES
    OUTPUT_NAME m
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/android_stubs
)
target_link_options(provider_libm PRIVATE
    "-Wl,--version-script=${CMAKE_SOURCE_DIR}/src/android_stubs/libm_provider.map"
)

add_library(provider_libdl SHARED libdl_provider.cpp)
set_target_properties(provider_libdl PROPERTIES
    OUTPUT_NAME dl
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/android_stubs
)
target_link_options(provider_libdl PRIVATE
    "-Wl,--version-script=${CMAKE_SOURCE_DIR}/src/android_stubs/libdl_provider.map"
)

add_library(stub_roblox SHARED roblox_stub.cpp)
set_target_properties(stub_roblox PROPERTIES
    OUTPUT_NAME roblox
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/android_stubs
)
set_target_properties(stub_roblox PROPERTIES BUILD_RPATH "\$ORIGIN")
target_include_directories(stub_roblox PRIVATE
    ${CMAKE_SOURCE_DIR}/src/jni_shim/jni
)
target_link_libraries(stub_roblox PRIVATE
    stub_android
    stub_log
    stub_openmaxal
    stub_medialndk
    stub_glesv2
    stub_egl
    stub_opensles
)
