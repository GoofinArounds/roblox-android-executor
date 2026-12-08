// Phase 3D — JNI interoperability tests.
//
// Independent tests that exercise JNI contracts using the project's JNI shim
// (src/jni_shim/) — no dependency on libroblox.so or a real Android ART
// runtime. Tests JNI_OnLoad behavior, JavaVM interactions, JNIEnv ownership,
// thread attachment/detachment, object lifetime, reference management, and
// exception handling.
//
// Build-hash / source identity:
//   JNI shim:      src/jni_shim/jni_shim.cpp
//   JNI header:    src/jni_shim/jni/jni.h (host stand-in)
//   Luau source:   src/third_party/luau (git 5d0e79e)
//   Compiler:      host gcc (see scripts/build.sh / CMake configuration)

#include "jni_shim.h"

#include "lua.h"
#include "lualib.h"

#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

using namespace ls;

// ---------------------------------------------------------------------------
// Simple allocator for test VMs.
// ---------------------------------------------------------------------------

static void* test_allocator(void* ud, void* ptr, size_t osize, size_t nsize) {
    (void)ud;
    if (nsize == 0) {
        if (ptr != nullptr) std::free(ptr);
        return nullptr;
    }
    return std::realloc(ptr, nsize);
}

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

static int failures = 0;

#define CHECK(cond)                                             \
    do {                                                        \
        if (!(cond)) {                                          \
            fprintf(stderr, "FAIL: %s line %d\n", #cond, __LINE__); \
            ++failures;                                         \
        }                                                       \
    } while (0)

#define CHECK_EQ(a, b)                                          \
    do {                                                        \
        auto _a = (a);                                          \
        auto _b = (b);                                          \
        if (_a != _b) {                                         \
            fprintf(stderr, "FAIL: %s == %s (%d vs %d) line %d\n", \
                    #a, #b, (int)_a, (int)_b, __LINE__);        \
            ++failures;                                         \
        }                                                       \
    } while (0)

// Slot indices from the JNI 1.6 table.
enum {
    kFindClass = 6,
    kGetObjectClass = 31,
    kGetMethodID = 33,
    kGetFieldID = 94,
    kCallVoidMethod = 61,
    kGetJavaVM = 219,
    kNewStringUTF = 167,
    kGetStringUTFChars = 169,
    kReleaseStringUTFChars = 170,
    kGetStringLength = 164,
    kExceptionCheck = 228,
    kThrow = 13,
    kExceptionClear = 17,
    kNewWeakGlobalRef = 226,
    kDeleteWeakGlobalRef = 227,
    kIsSameObject = 24,
    kRegisterNatives = 215,
    kGetVersion = 4,
};

// Helper typedefs for calling through generic slot pointers.
using FindClassFn = jclass (*)(JNIEnv, const char*);
using GetObjectClassFn = jclass (*)(JNIEnv, jobject);
using NewStringUTFFn = jstring (*)(JNIEnv, const char*);
using GetStringUTFCharsFn = const char* (*)(JNIEnv, jstring, jboolean*);
using ReleaseStringUTFCharsFn = void (*)(JNIEnv, jstring, const char*);
using GetStringLengthFn = jint (*)(JNIEnv, jstring);
using ExceptionCheckFn = jboolean (*)(JNIEnv);
using ThrowFn = jint (*)(JNIEnv, jthrowable);
using ExceptionClearFn = void (*)(JNIEnv);
using NewWeakGlobalRefFn = jweak (*)(JNIEnv, jobject);
using DeleteWeakGlobalRefFn = void (*)(JNIEnv, jweak);
using IsSameObjectFn = jboolean (*)(JNIEnv, jobject, jobject);
using GetMethodIDFn = jmethodID (*)(JNIEnv, jclass, const char*, const char*);
using GetFieldIDFn = jfieldID (*)(JNIEnv, jclass, const char*, const char*);
using CallVoidMethodFn = void (*)(JNIEnv, jobject, jmethodID);
using GetJavaVMFn = jint (*)(JNIEnv, JavaVM**);
using GetVersionFn = jint (*)(JNIEnv);

// ---------------------------------------------------------------------------
// Test 1: JNI_OnLoad behavior (synthetic native library simulation)
//
// We simulate a native library's JNI_OnLoad by calling through the shim's
// JavaVM interface table, verifying the contract works end to end.
// ---------------------------------------------------------------------------

static void test_jni_on_load_contract() {
    fprintf(stderr, "[test] JNI_OnLoad contract\n");

    JavaVM* vm = JniState::hostJavaVM();
    CHECK(vm != nullptr);

    // GetVersion via the JavaVM invoke interface is not directly available;
    // instead we go through JNIEnv->GetVersion.
    JNIEnv env = JniState::env();
    CHECK(env != nullptr);
    CHECK(env->functions != nullptr);

    // GetVersion should return JNI_VERSION_1_6.
    auto get_version = reinterpret_cast<GetVersionFn>(env->functions->slots[kGetVersion]);
    jint version = get_version(env);
    CHECK_EQ(version, JNI_VERSION_1_6);

    // GetJavaVM roundtrip.
    auto get_java_vm = reinterpret_cast<GetJavaVMFn>(env->functions->slots[kGetJavaVM]);
    JavaVM* out_vm = nullptr;
    get_java_vm(env, &out_vm);
    CHECK(out_vm == vm);

    fprintf(stderr, "[test]   PASS\n");
}

// ---------------------------------------------------------------------------
// Test 2: JavaVM thread attachment and detachment
// ---------------------------------------------------------------------------

static void test_thread_attachment() {
    fprintf(stderr, "[test] JavaVM thread attachment/detachment\n");

    JavaVM* vm = JniState::hostJavaVM();
    CHECK(vm != nullptr);

    // AttachCurrentThread should return JNI_OK and provide a JNIEnv.
    JNIEnv env1 = nullptr;
    jint rc = vm->functions->AttachCurrentThread(vm, reinterpret_cast<void**>(&env1), nullptr);
    CHECK_EQ(rc, JNI_OK);
    CHECK(env1 != nullptr);

    // GetEnv should return the same env.
    JNIEnv env2 = nullptr;
    rc = vm->functions->GetEnv(vm, reinterpret_cast<void**>(&env2), JNI_VERSION_1_6);
    CHECK_EQ(rc, JNI_OK);
    CHECK(env2 == env1);

    // DetachCurrentThread should return JNI_OK.
    rc = vm->functions->DetachCurrentThread(vm);
    CHECK_EQ(rc, JNI_OK);

    // Attach as daemon.
    rc = vm->functions->AttachCurrentThreadAsDaemon(vm, reinterpret_cast<void**>(&env1), nullptr);
    CHECK_EQ(rc, JNI_OK);
    CHECK(env1 != nullptr);

    rc = vm->functions->DetachCurrentThread(vm);
    CHECK_EQ(rc, JNI_OK);

    fprintf(stderr, "[test]   PASS\n");
}

// ---------------------------------------------------------------------------
// Test 3: JNIEnv ownership — thread-local JNIEnv
// ---------------------------------------------------------------------------

static void test_jni_env_ownership() {
    fprintf(stderr, "[test] JNIEnv thread-local ownership\n");

    // The shim stores JNIEnv per-thread. Each thread should get its own env.
    JNIEnv env_a = JniState::env();
    CHECK(env_a != nullptr);

    // Attach on the JavaVM and verify we get an env back.
    JavaVM* vm = JniState::hostJavaVM();
    JNIEnv env_b = nullptr;
    vm->functions->AttachCurrentThread(vm, (void**)&env_b, nullptr);
    CHECK(env_b != nullptr);

    // env_a and env_b may be the same or different wrapper instances, but both
    // should have the same function table pointer.
    CHECK(env_a->functions == env_b->functions);

    vm->functions->DetachCurrentThread(vm);

    fprintf(stderr, "[test]   PASS\n");
}

// ---------------------------------------------------------------------------
// Test 4: JNI object lifetime — class tokens, string interning
// ---------------------------------------------------------------------------

static void test_object_lifetime() {
    fprintf(stderr, "[test] JNI object lifetime\n");

    JNIEnv env = JniState::env();
    CHECK(env != nullptr);

    auto find_class = reinterpret_cast<FindClassFn>(env->functions->slots[kFindClass]);
    auto new_string_utf = reinterpret_cast<NewStringUTFFn>(env->functions->slots[kNewStringUTF]);
    auto get_string_utf_chars = reinterpret_cast<GetStringUTFCharsFn>(env->functions->slots[kGetStringUTFChars]);
    auto release_string_utf_chars = reinterpret_cast<ReleaseStringUTFCharsFn>(env->functions->slots[kReleaseStringUTFChars]);
    auto get_string_length = reinterpret_cast<GetStringLengthFn>(env->functions->slots[kGetStringLength]);

    // Class tokens are interned: same name -> same token.
    jclass cls1 = find_class(env, "java/lang/Object");
    jclass cls2 = find_class(env, "java/lang/Object");
    CHECK(cls1 != nullptr);
    CHECK(cls1 == cls2);

    // Different names -> different tokens.
    jclass cls3 = find_class(env, "java/lang/String");
    CHECK(cls3 != nullptr);
    CHECK(cls1 != cls3);

    // String interning roundtrip.
    jstring s = new_string_utf(env, "hello world");
    CHECK(s != nullptr);
    const char* chars = get_string_utf_chars(env, s, nullptr);
    CHECK(chars != nullptr);
    CHECK(std::strcmp(chars, "hello world") == 0);
    release_string_utf_chars(env, s, chars);

    // GetStringLength.
    jint len = get_string_length(env, s);
    CHECK_EQ(len, 11);

    fprintf(stderr, "[test]   PASS\n");
}

// ---------------------------------------------------------------------------
// Test 5: Reference management — weak global refs
// ---------------------------------------------------------------------------

static void test_reference_management() {
    fprintf(stderr, "[test] Reference management (weak global refs)\n");

    JNIEnv env = JniState::env();
    CHECK(env != nullptr);

    auto new_weak = reinterpret_cast<NewWeakGlobalRefFn>(env->functions->slots[kNewWeakGlobalRef]);
    auto delete_weak = reinterpret_cast<DeleteWeakGlobalRefFn>(env->functions->slots[kDeleteWeakGlobalRef]);
    jobject receiver = shim_shared_object();

    // Weak refs return distinct non-null tokens.
    jweak wk1 = new_weak(env, receiver);
    CHECK(wk1 != nullptr);
    jweak wk2 = new_weak(env, receiver);
    CHECK(wk2 != nullptr);
    CHECK(wk1 != wk2);

    // Delete is a no-op in the shim but must not crash.
    delete_weak(env, wk1);
    delete_weak(env, wk2);

    fprintf(stderr, "[test]   PASS\n");
}

// ---------------------------------------------------------------------------
// Test 6: Exception handling — Throw / ExceptionCheck / ExceptionClear
// ---------------------------------------------------------------------------

static void test_exception_handling() {
    fprintf(stderr, "[test] Exception handling\n");

    JNIEnv env = JniState::env();
    CHECK(env != nullptr);

    auto exception_check = reinterpret_cast<ExceptionCheckFn>(env->functions->slots[kExceptionCheck]);
    auto throw_fn = reinterpret_cast<ThrowFn>(env->functions->slots[kThrow]);
    auto exception_clear = reinterpret_cast<ExceptionClearFn>(env->functions->slots[kExceptionClear]);

    // Initially no exception.
    CHECK_EQ(exception_check(env), JNI_FALSE);

    // Throw sets the pending exception.
    throw_fn(env, reinterpret_cast<jthrowable>(0x73000001ull));
    CHECK_EQ(exception_check(env), JNI_TRUE);

    // Clear removes it.
    exception_clear(env);
    CHECK_EQ(exception_check(env), JNI_FALSE);

    fprintf(stderr, "[test]   PASS\n");
}

// ---------------------------------------------------------------------------
// Test 7: IsSameObject — object identity
// ---------------------------------------------------------------------------

static void test_object_identity() {
    fprintf(stderr, "[test] Object identity (IsSameObject)\n");

    JNIEnv env = JniState::env();
    CHECK(env != nullptr);

    auto is_same_object = reinterpret_cast<IsSameObjectFn>(env->functions->slots[kIsSameObject]);
    jobject receiver = shim_shared_object();

    CHECK_EQ(is_same_object(env, receiver, receiver), JNI_TRUE);
    CHECK_EQ(is_same_object(env, receiver, nullptr), JNI_FALSE);
    CHECK_EQ(is_same_object(env, nullptr, nullptr), JNI_TRUE);

    fprintf(stderr, "[test]   PASS\n");
}

// ---------------------------------------------------------------------------
// Test 8: GetMethodID / GetFieldID — member token interning
// ---------------------------------------------------------------------------

static void test_member_tokens() {
    fprintf(stderr, "[test] Member token interning (GetMethodID/GetFieldID)\n");

    JNIEnv env = JniState::env();
    CHECK(env != nullptr);

    auto find_class = reinterpret_cast<FindClassFn>(env->functions->slots[kFindClass]);
    auto get_method_id = reinterpret_cast<GetMethodIDFn>(env->functions->slots[kGetMethodID]);
    auto get_field_id = reinterpret_cast<GetFieldIDFn>(env->functions->slots[kGetFieldID]);

    jclass cls = find_class(env, "java/lang/Object");
    CHECK(cls != nullptr);

    // Same class/name/sig -> same token.
    jmethodID mid1 = get_method_id(env, cls, "toString", "()Ljava/lang/String;");
    jmethodID mid2 = get_method_id(env, cls, "toString", "()Ljava/lang/String;");
    CHECK(mid1 != nullptr);
    CHECK(mid1 == mid2);

    // Different name -> different token.
    jmethodID mid3 = get_method_id(env, cls, "hashCode", "()I");
    CHECK(mid3 != nullptr);
    CHECK(mid1 != mid3);

    // Field ID.
    jfieldID fid = get_field_id(env, cls, "serialVersionUID", "J");
    CHECK(fid != nullptr);

    fprintf(stderr, "[test]   PASS\n");
}

// ---------------------------------------------------------------------------
// Test 9: JNI function table completeness — all 229 slots populated
// ---------------------------------------------------------------------------

static void test_jni_table_completeness() {
    fprintf(stderr, "[test] JNI function table completeness\n");

    JNIEnv env = JniState::env();
    CHECK(env != nullptr);
    CHECK(env->functions != nullptr);

    int null_slots = 0;
    for (int i = 4; i < 233; ++i) {
        if (env->functions->slots[i] == nullptr) {
            ++null_slots;
            fprintf(stderr, "[test]   NULL slot at index %d\n", i);
        }
    }
    // Slots 0-3 are reserved (null by ABI). Slots 4-232 should all be populated.
    CHECK_EQ(null_slots, 0);

    fprintf(stderr, "[test]   PASS (all 229 slots populated)\n");
}

// ---------------------------------------------------------------------------
// Test 10: Luau + JNI coexistence — a VM and JNI env in the same process
// ---------------------------------------------------------------------------

static void test_luau_and_jni_coexistence() {
    fprintf(stderr, "[test] Luau + JNI coexistence\n");

    // Create a Luau VM alongside the JNI shim.
    lua_State* L = lua_newstate(test_allocator, nullptr);
    CHECK(L != nullptr);
    if (L == nullptr) return;

    // JNI shim is still operational.
    JNIEnv env = JniState::env();
    CHECK(env != nullptr);

    auto find_class = reinterpret_cast<FindClassFn>(env->functions->slots[kFindClass]);
    jclass cls = find_class(env, "java/lang/Object");
    CHECK(cls != nullptr);

    // Luau VM is operational.
    lua_pushnumber(L, 3.14);
    CHECK(lua_isnumber(L, -1));
    double v = lua_tonumber(L, -1);
    CHECK_EQ(static_cast<int>(v * 100), 314);

    lua_close(L);

    fprintf(stderr, "[test]   PASS\n");
}

// ---------------------------------------------------------------------------
// main
// ---------------------------------------------------------------------------

int main() {
    fprintf(stderr, "=== Phase 3D: JNI Interoperability Tests ===\n");

    test_jni_on_load_contract();
    test_thread_attachment();
    test_jni_env_ownership();
    test_object_lifetime();
    test_reference_management();
    test_exception_handling();
    test_object_identity();
    test_member_tokens();
    test_jni_table_completeness();
    test_luau_and_jni_coexistence();

    if (failures == 0) {
        fprintf(stderr, "PASS: Phase 3D JNI interoperability tests\n");
        printf("PASS: Phase 3D JNI interoperability tests\n");
        return 0;
    } else {
        fprintf(stderr, "FAIL: %d test(s) failed\n", failures);
        printf("FAIL: %d test(s) failed\n", failures);
        return 1;
    }
}
