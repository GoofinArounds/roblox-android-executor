cmake_minimum_required(VERSION 3.22)

project(roblox_android_executor
    VERSION 0.1.0
    DESCRIPTION "Linux-native executor for the Android build of Roblox"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

include(cmake/StandardSettings.cmake)

# Stub headers for systems without Khronos/curl dev packages.
# Provides minimal GLES2/gl2.h, EGL/egl.h, wayland-*.h, curl/curl.h
# so the Android stub providers and offset client compile.
set(STUB_HEADERS_DIR "${CMAKE_SOURCE_DIR}/stub_headers")
include_directories(${STUB_HEADERS_DIR})

add_subdirectory(src)

find_package(Python3 REQUIRED COMPONENTS Interpreter)

include(CTest)

add_test(
    NAME extract_recon_selftest
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/recon/extract_recon.py --self-test
)

add_test(
    NAME launcher_smoke_test
    COMMAND ${CMAKE_SOURCE_DIR}/tests/launcher_smoke_test.sh
)

add_test(
    NAME offset_dumper_smoke_test
    COMMAND ${CMAKE_SOURCE_DIR}/tests/offset_dumper_smoke_test.sh
)

add_test(
    NAME gles_stub_test
    COMMAND ${CMAKE_SOURCE_DIR}/tests/gles_stub_test.sh
)

add_test(
    NAME unpack_relocs_test
    COMMAND ${CMAKE_SOURCE_DIR}/tests/unpack_relocs_test.sh
)

add_test(
    NAME flags_check
    COMMAND ${CMAKE_SOURCE_DIR}/tests/flags_check.sh
)

add_test(
    NAME jni_shim_test
    COMMAND ${CMAKE_SOURCE_DIR}/tests/jni_shim_test.sh
)

add_test(
    NAME sysconf_translation_test
    COMMAND ${CMAKE_SOURCE_DIR}/tests/test_sysconf_translation.sh
)

add_test(
    NAME apx_malformed_test
    COMMAND ${CMAKE_SOURCE_DIR}/tests/test_apx_malformed.sh
)
