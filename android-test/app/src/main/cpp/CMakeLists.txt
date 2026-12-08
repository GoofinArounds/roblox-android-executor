cmake_minimum_required(VERSION 3.22.1)

project(native_test LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find Android NDK
if(NOT ANDROID_NDK)
    message(FATAL_ERROR "ANDROID_NDK must be set")
endif()

# Include directories
include_directories(${ANDROID_NDK}/sources/android/native_app_glue)

# Create shared library
add_library(native_test SHARED
    native_test.cpp
)

target_link_libraries(native_test
    android
    log
)

# Set output name
set_target_properties(native_test PROPERTIES
    PREFIX ""
    OUTPUT_NAME "native_test"
)
