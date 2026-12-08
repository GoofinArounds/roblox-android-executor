cmake_minimum_required(VERSION 3.22.1)
project(native_test_runtime LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT ANDROID_NDK)
    message(FATAL_ERROR "ANDROID_NDK must be set")
endif()

set(LUAU_DIR /var/home/xvolfic/roblox-android-executor/src/third_party/luau)

# Build Luau as part of this project
set(LUAU_EXTERN_C ON)
set(LUAU_BUILD_CLI OFF)
set(LUAU_BUILD_TESTS OFF)
set(LUAU_BUILD_WEB OFF)
set(LUAU_WERROR OFF)

add_subdirectory(${LUAU_DIR} ${CMAKE_CURRENT_BINARY_DIR}/luau)

set(LUAU_LIBS
    Luau.VM
    Luau.Compiler
    Luau.Bytecode
    Luau.CodeGen
    Luau.Common
)

include_directories(${LUAU_DIR}/VM/include
                    ${LUAU_DIR}/Common/include
                    ${LUAU_DIR}/Compiler/include)

add_executable(native_test_runtime
    main.cpp
)

target_link_libraries(native_test_runtime
    ${LUAU_LIBS}
    android
    log
)

set_target_properties(native_test_runtime PROPERTIES
    PREFIX ""
)
