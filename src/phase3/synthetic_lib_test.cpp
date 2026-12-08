// Phase 3.5 — Synthetic native library JNI_OnLoad test.
//
// Loads a synthetic shared library (src/phase3/synthetic_lib.so) that exports
// JNI_OnLoad, through the project's JNI shim. Verifies that the shim's
// JavaVM/JNIEnv stand-in tables can correctly host a real shared library's
// JNI_OnLoad entry point.
//
// This simulates what libroblox.so would do on a real Android device, but uses
// code we fully control. No interaction with libroblox.so or Roblox's private
// runtime.
//
// Build-hash / source identity:
//   Synthetic library: src/phase3/synthetic_lib.cpp
//   JNI shim:          src/jni_shim/jni_shim.cpp
//   Luau source:       src/third_party/luau (git 5d0e79e)
//   Compiler:          host gcc

#include "jni_shim.h"

#include <dlfcn.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>

using namespace ls;

// Function pointer type for JNI_OnLoad.
typedef jint (*JNI_OnLoadFn)(JavaVM*, void*);

// Helpers with per-test failure tracking.
static int g_test_failures = 0;

#define TEST_CHECK(cond)                                        \
    do {                                                        \
        if (!(cond)) {                                          \
            fprintf(stderr, "FAIL: %s line %d\n", #cond, __LINE__); \
            ++g_test_failures;                                  \
        }                                                       \
    } while (0)

#define TEST_CHECK_EQ(a, b)                                     \
    do {                                                        \
        auto _a = (a);                                          \
        auto _b = (b);                                          \
        if (_a != _b) {                                         \
            fprintf(stderr, "FAIL: %s == %s (%d vs %d) line %d\n", \
                    #a, #b, (int)_a, (int)_b, __LINE__);        \
            ++g_test_failures;                                  \
        }                                                       \
    } while (0)

#define TEST_BEGIN(name)                                        \
    do {                                                        \
        g_test_failures = 0;                                    \
        fprintf(stderr, "[test] %s\n", name);                   \
    } while (0)

#define TEST_END(name)                                          \
    do {                                                        \
        if (g_test_failures == 0) {                             \
            fprintf(stderr, "[test]   PASS\n");                 \
        } else {                                                \
            fprintf(stderr, "[test]   FAIL (%d checks)\n",      \
                    g_test_failures);                           \
        }                                                       \
    } while (0)

int main() {
    fprintf(stderr, "=== Phase 3.5: Synthetic Native Library JNI_OnLoad Test ===\n");

    // ------------------------------------------------------------------
    // Test 1: Initialize the JNI shim (simulates the host creating a VM)
    // ------------------------------------------------------------------
    TEST_BEGIN("JNI shim initialization");

    JavaVM* vm = JniState::hostJavaVM();
    TEST_CHECK(vm != nullptr);

    JNIEnv env = JniState::env();
    TEST_CHECK(env != nullptr);
    TEST_CHECK(env->functions != nullptr);

    // GetVersion should return JNI_VERSION_1_6.
    auto get_version = reinterpret_cast<jint (*)(JNIEnv)>(env->functions->slots[4]);
    jint version = get_version(env);
    TEST_CHECK_EQ(version, 0x00010006); // JNI_VERSION_1_6

    TEST_END("JNI shim initialization");

    // ------------------------------------------------------------------
    // Test 2: Load the synthetic native library and call JNI_OnLoad
    // ------------------------------------------------------------------
    TEST_BEGIN("Synthetic library JNI_OnLoad");

    // Build path to the synthetic library. It will be in the build directory.
    const char* lib_path = "src/phase3/libsynthetic_lib.so";

    void* handle = dlopen(lib_path, RTLD_NOW | RTLD_LOCAL);
    TEST_CHECK(handle != nullptr);
    if (handle == nullptr) {
        fprintf(stderr, "   dlopen failed: %s\n", dlerror());
        TEST_END("Synthetic library JNI_OnLoad");
        // Can't continue without the library.
        return g_test_failures == 0 ? 0 : 1;
    }

    // Resolve JNI_OnLoad symbol.
    dlerror(); // clear
    void* sym = dlsym(handle, "JNI_OnLoad");
    const char* err = dlerror();
    TEST_CHECK(sym != nullptr);
    TEST_CHECK(err == nullptr);

    if (sym != nullptr) {
        // Call JNI_OnLoad through the shim's JavaVM stand-in.
        // The shim's JavaVM pointer is passed as the first argument.
        JNI_OnLoadFn jni_on_load = reinterpret_cast<JNI_OnLoadFn>(sym);
        jint rc = jni_on_load(vm, nullptr);
        TEST_CHECK_EQ(rc, JNI_VERSION_1_6);

        // Verify JNI_OnLoad was called exactly once and succeeded.
        // These symbols are exported from the synthetic library.
        dlerror();
        void* get_calls = dlsym(handle, "synthetic_lib_get_on_load_calls");
        void* get_success = dlsym(handle, "synthetic_lib_get_on_load_success");
        TEST_CHECK(get_calls != nullptr);
        TEST_CHECK(get_success != nullptr);

        if (get_calls != nullptr && get_success != nullptr) {
            int (*calls_fn)() = reinterpret_cast<int (*)()>(get_calls);
            int (*success_fn)() = reinterpret_cast<int (*)()>(get_success);
            int calls = calls_fn();
            int success = success_fn();
            TEST_CHECK_EQ(calls, 1);
            TEST_CHECK_EQ(success, 1);
        }
    }

    dlclose(handle);
    TEST_END("Synthetic library JNI_OnLoad");

    // ------------------------------------------------------------------
    // Test 3: JNI_OnLoad idempotency (loading twice should work)
    // ------------------------------------------------------------------
    TEST_BEGIN("JNI_OnLoad repeated load");

    handle = dlopen(lib_path, RTLD_NOW | RTLD_LOCAL);
    TEST_CHECK(handle != nullptr);
    if (handle != nullptr) {
        sym = dlsym(handle, "JNI_OnLoad");
        TEST_CHECK(sym != nullptr);

        if (sym != nullptr) {
            JNI_OnLoadFn jni_on_load = reinterpret_cast<JNI_OnLoadFn>(sym);
            jint rc = jni_on_load(vm, nullptr);
            TEST_CHECK_EQ(rc, JNI_VERSION_1_6);
        }

        dlclose(handle);
    }

    TEST_END("JNI_OnLoad repeated load");

    // ------------------------------------------------------------------
    // Test 4: JNIEnv thread attachment through the shim
    // ------------------------------------------------------------------
    TEST_BEGIN("JNIEnv thread attachment");

    JNIEnv env2 = nullptr;
    jint rc = vm->functions->AttachCurrentThread(vm, reinterpret_cast<void**>(&env2), nullptr);
    TEST_CHECK_EQ(rc, 0); // JNI_OK
    TEST_CHECK(env2 != nullptr);

    // Detach.
    rc = vm->functions->DetachCurrentThread(vm);
    TEST_CHECK_EQ(rc, 0);

    TEST_END("JNIEnv thread attachment");

    if (g_test_failures == 0) {
        fprintf(stderr, "PASS: Phase 3.5 synthetic native library JNI_OnLoad test\n");
        printf("PASS: Phase 3.5 synthetic native library JNI_OnLoad test\n");
        return 0;
    } else {
        fprintf(stderr, "FAIL: %d test check(s) failed\n", g_test_failures);
        printf("FAIL: %d test check(s) failed\n", g_test_failures);
        return 1;
    }
}
