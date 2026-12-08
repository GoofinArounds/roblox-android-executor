# Phase 3 — Luau Runtime Research and Independent Lifecycle Validation.
#
# Builds the official Luau runtime (src/third_party/luau) as static libraries
# and links independent test executables against them. Tests exercise the public
# Luau C API only — no interaction with libroblox.so or Roblox's private runtime.

# --- Luau source revision and build identity ---
set(LUAU_SOURCE_DIR "${CMAKE_SOURCE_DIR}/src/third_party/luau")
set(LUAU_REVISION "5d0e79e61d11ac01888802afabf2476d4e18a0f4" CACHE STRING "Luau git revision")
set(LUAU_REVISION_SUBJECT "Sync to upstream/release/749 (#3181)" CACHE STRING "Luau commit subject")

message(STATUS "Phase 3: Luau source revision ${LUAU_REVISION} (${LUAU_REVISION_SUBJECT})")

# --- Build Luau as static libraries ---
# LUAU_EXTERN_C=ON enables LUA_USE_LONGJMP=1 so lua_error uses longjmp rather
# than C++ exceptions, making lua_pcall work with setjmp/longjmp error handling.
set(LUAU_EXTERN_C ON CACHE BOOL "Build Luau with extern C API and longjmp errors")
set(LUAU_BUILD_CLI OFF CACHE BOOL "Do not build Luau CLI tools in project build")
set(LUAU_BUILD_TESTS OFF CACHE BOOL "Do not build Luau's own test suite")
set(LUAU_BUILD_WEB OFF CACHE BOOL "Do not build Luau Web module")
set(LUAU_WERROR OFF CACHE BOOL "Do not treat warnings as errors")

add_subdirectory(${LUAU_SOURCE_DIR} ${CMAKE_CURRENT_BINARY_DIR}/luau)

# Luau libraries needed for the public C API tests.
# Luau.VM: lua_newstate, lua_close, lua_pcall, lua_newthread, lua_resume, etc.
# Luau.Compiler: luau_load, luau_compile
# Luau.Bytecode: bytecode handling
# Luau.CodeGen: code generation
# Luau.Common: common infrastructure
set(LUAU_LIBS
    Luau.VM
    Luau.Compiler
    Luau.Bytecode
    Luau.CodeGen
    Luau.Common
)

# --- Phase 3B: VM lifecycle test ---
add_executable(test_luau_vm_lifecycle
    vm_lifecycle.cpp
)
target_link_libraries(test_luau_vm_lifecycle PRIVATE ${LUAU_LIBS} osthreads)
target_include_directories(test_luau_vm_lifecycle PRIVATE
    ${LUAU_SOURCE_DIR}/VM/include
    ${LUAU_SOURCE_DIR}/Common/include
)

# --- Phase 3C: Compilation and execution test ---
add_executable(test_luau_compile_exec
    compile_exec.cpp
)
target_link_libraries(test_luau_compile_exec PRIVATE ${LUAU_LIBS} osthreads)
target_include_directories(test_luau_compile_exec PRIVATE
    ${LUAU_SOURCE_DIR}/VM/include
    ${LUAU_SOURCE_DIR}/Common/include
    ${LUAU_SOURCE_DIR}/Compiler/include
)

# --- Phase 3D: JNI interoperability test ---
add_executable(test_jni_interop
    jni_interop.cpp
)
target_link_libraries(test_jni_interop PRIVATE jni_shim ${LUAU_LIBS} osthreads)
target_include_directories(test_jni_interop PRIVATE
    ${LUAU_SOURCE_DIR}/VM/include
    ${LUAU_SOURCE_DIR}/Common/include
    ${CMAKE_SOURCE_DIR}/src/jni_shim
    ${CMAKE_SOURCE_DIR}/src/jni_shim/jni
)

# --- Phase 3.5: Real-Environment Compatibility Verification ---
# Synthetic native library that exports JNI_OnLoad, used to verify that the
# project's JNI shim can correctly host a real shared library's JNI_OnLoad
# entry point.
add_library(synthetic_lib SHARED
    synthetic_lib.cpp
)
target_link_libraries(synthetic_lib PRIVATE jni_shim)
target_include_directories(synthetic_lib PRIVATE
    ${CMAKE_SOURCE_DIR}/src/jni_shim
    ${CMAKE_SOURCE_DIR}/src/jni_shim/jni
)

# Test that loads the synthetic library and calls JNI_OnLoad through the shim.
add_executable(test_synthetic_lib_jni
    synthetic_lib_test.cpp
)
target_link_libraries(test_synthetic_lib_jni PRIVATE jni_shim ${LUAU_LIBS} osthreads
                      dl)
target_include_directories(test_synthetic_lib_jni PRIVATE
    ${LUAU_SOURCE_DIR}/VM/include
    ${LUAU_SOURCE_DIR}/Common/include
    ${CMAKE_SOURCE_DIR}/src/jni_shim
    ${CMAKE_SOURCE_DIR}/src/jni_shim/jni
)

# --- CTest registration ---
include(CTest)

add_test(
    NAME phase3_luau_vm_lifecycle
    COMMAND ${CMAKE_SOURCE_DIR}/tests/test_luau_vm_lifecycle.sh
)

add_test(
    NAME phase3_luau_compile_exec
    COMMAND ${CMAKE_SOURCE_DIR}/tests/test_luau_compile_exec.sh
)

add_test(
    NAME phase3_jni_interop
    COMMAND ${CMAKE_SOURCE_DIR}/tests/test_jni_interop.sh
)

add_test(
    NAME phase35_synthetic_lib_jni
    COMMAND ${CMAKE_SOURCE_DIR}/tests/test_synthetic_lib_jni.sh
)
