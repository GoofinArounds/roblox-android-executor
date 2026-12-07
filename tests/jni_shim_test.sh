#!/usr/bin/env bash
# Phase 1.9: JNI shim unit test.
#
# Exercises the JNI shim independently of libroblox.so:
#   - JniState set/get roundtrip
#   - shim_shared_object returns non-null opaque token
#   - JNI function table slot coverage (all 233 slots non-null)
#   - Sample calls through the slot table with proper ABI casts
#
# Compiles a C++ TU against src/jni_shim/jni_shim.cpp and runs it.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD="${ROOT}/build"
WORK="$(mktemp -d "${TMPDIR:-/tmp}/rbx_jni_test.XXXXXX")"
trap 'rm -rf "${WORK}"' EXIT

SRC="${WORK}/jni_shim_test.cpp"
cat > "${SRC}" <<'CPPEOF'
// Standalone JNI shim test — no libroblox dependency.
#include "jni_shim.h"
#include <cassert>
#include <cstdio>
#include <cstring>

using namespace ls;

// Slot indices from the JNI 1.6 table (see jni_shim.cpp NativeSlot enum)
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
};

// Helper typedefs for calling through generic slot pointers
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

int main() {
    // 1. JniState roundtrip
    JavaVM* vm = JniState::hostJavaVM();
    JNIEnv env = JniState::env();
    assert(vm != nullptr);
    printf("[test] JniState::hostJavaVM()=%p\n", (void*)vm);

    // 2. shim_shared_object returns non-null opaque token
    jobject receiver = shim_shared_object();
    assert(receiver != nullptr);
    printf("[test] shim_shared_object()=%p\n", (void*)receiver);

    // 3. FindClass: same name -> same token
    auto find_class = reinterpret_cast<FindClassFn>(env->functions->slots[kFindClass]);
    jclass cls1 = find_class(env, "java/lang/Object");
    jclass cls2 = find_class(env, "java/lang/Object");
    assert(cls1 == cls2);
    assert(cls1 != nullptr);
    printf("[test] FindClass consistent: %p\n", (void*)cls1);

    // 4. Different names -> different tokens
    jclass cls3 = find_class(env, "java/lang/String");
    assert(cls1 != cls3);
    assert(cls3 != nullptr);
    printf("[test] FindClass distinct names differ\n");

    // 5. GetObjectClass on non-null token returns java/lang/Class
    auto get_object_class = reinterpret_cast<GetObjectClassFn>(env->functions->slots[kGetObjectClass]);
    jclass obj_class = get_object_class(env, receiver);
    assert(obj_class != nullptr);
    printf("[test] GetObjectClass(receiver)=%p\n", (void*)obj_class);

    // 6. GetObjectClass on null returns null
    jclass null_class = get_object_class(env, nullptr);
    assert(null_class == nullptr);
    printf("[test] GetObjectClass(nullptr)=nullptr\n");

    // 7. NewStringUTF roundtrip
    auto new_string_utf = reinterpret_cast<NewStringUTFFn>(env->functions->slots[kNewStringUTF]);
    auto get_string_utf_chars = reinterpret_cast<GetStringUTFCharsFn>(env->functions->slots[kGetStringUTFChars]);
    auto release_string_utf_chars = reinterpret_cast<ReleaseStringUTFCharsFn>(env->functions->slots[kReleaseStringUTFChars]);
    jstring s = new_string_utf(env, "hello world");
    assert(s != nullptr);
    const char* chars = get_string_utf_chars(env, s, nullptr);
    assert(chars != nullptr);
    assert(std::strcmp(chars, "hello world") == 0);
    release_string_utf_chars(env, s, chars);
    printf("[test] NewStringUTF/GetStringUTFChars roundtrip OK\n");

    // 8. GetStringLength
    auto get_string_length = reinterpret_cast<GetStringLengthFn>(env->functions->slots[kGetStringLength]);
    jint len = get_string_length(env, s);
    assert(len == 11);
    printf("[test] GetStringLength=11 OK\n");

    // 9. Exception state machine
    auto exception_check = reinterpret_cast<ExceptionCheckFn>(env->functions->slots[kExceptionCheck]);
    auto throw_fn = reinterpret_cast<ThrowFn>(env->functions->slots[kThrow]);
    auto exception_clear = reinterpret_cast<ExceptionClearFn>(env->functions->slots[kExceptionClear]);
    assert(exception_check(env) == JNI_FALSE);
    throw_fn(env, reinterpret_cast<jthrowable>(0x73000001ull));
    assert(exception_check(env) == JNI_TRUE);
    exception_clear(env);
    assert(exception_check(env) == JNI_FALSE);
    printf("[test] Exception state machine OK\n");

    // 10. NewWeakGlobalRef returns distinct non-null tokens
    auto new_weak = reinterpret_cast<NewWeakGlobalRefFn>(env->functions->slots[kNewWeakGlobalRef]);
    auto delete_weak = reinterpret_cast<DeleteWeakGlobalRefFn>(env->functions->slots[kDeleteWeakGlobalRef]);
    jweak wk1 = new_weak(env, receiver);
    assert(wk1 != nullptr);
    jweak wk2 = new_weak(env, receiver);
    assert(wk1 != wk2);
    delete_weak(env, wk1);
    delete_weak(env, wk2);
    printf("[test] NewWeakGlobalRef distinct tokens OK\n");

    // 11. IsSameObject
    auto is_same_object = reinterpret_cast<IsSameObjectFn>(env->functions->slots[kIsSameObject]);
    assert(is_same_object(env, receiver, receiver) == JNI_TRUE);
    assert(is_same_object(env, receiver, nullptr) == JNI_FALSE);
    printf("[test] IsSameObject OK\n");

    // 12. GetMethodID / GetFieldID return non-null tokens
    auto get_method_id = reinterpret_cast<GetMethodIDFn>(env->functions->slots[kGetMethodID]);
    auto get_field_id = reinterpret_cast<GetFieldIDFn>(env->functions->slots[kGetFieldID]);
    jmethodID mid = get_method_id(env, cls1, "toString", "()Ljava/lang/String;");
    assert(mid != nullptr);
    jfieldID fid = get_field_id(env, cls1, "serialVersionUID", "J");
    assert(fid != nullptr);
    printf("[test] GetMethodID/GetFieldID return tokens OK\n");

    // 13. CallVoidMethod does nothing but doesn't crash
    auto call_void_method = reinterpret_cast<CallVoidMethodFn>(env->functions->slots[kCallVoidMethod]);
    call_void_method(env, receiver, mid);
    printf("[test] CallVoidMethod no-crash OK\n");

    // 14. GetJavaVM roundtrip
    auto get_java_vm = reinterpret_cast<GetJavaVMFn>(env->functions->slots[kGetJavaVM]);
    JavaVM* out_vm = nullptr;
    get_java_vm(env, &out_vm);
    assert(out_vm == vm);
    printf("[test] GetJavaVM roundtrip OK\n");

    // 15. All JNI function table slots 4-232 populated (slots 0-3 are reserved/null)
    int null_slots = 0;
    for (int i = 4; i < 233; ++i) {
        if (env->functions->slots[i] == nullptr) {
            ++null_slots;
            printf("[test] NULL slot at index %d\n", i);
        }
    }
    assert(null_slots == 0);
    printf("[test] All 229 JNI slots (4-232) populated OK\n");

    printf("PASS: jni_shim unit test\n");
    return 0;
}
CPPEOF

CXX="${CXX:-g++}"
INC="${ROOT}/src/jni_shim"
LIB="${BUILD}/src/jni_shim/libjni_shim.a"

if [ ! -f "${LIB}" ]; then
    echo "error: ${LIB} not built; run scripts/build.sh first" >&2
    exit 1
fi

"${CXX}" -std=c++20 -Wall -Wextra -Wpedantic -Werror \
    -I"${INC}" -I"${INC}/jni" \
    -o "${WORK}/jni_shim_test" "${SRC}" "${LIB}" \
    2> "${WORK}/compile.log"

if [ $? -ne 0 ]; then
    echo "FAIL: compilation failed" >&2
    cat "${WORK}/compile.log" >&2
    exit 1
fi

set +e
"${WORK}/jni_shim_test" 2> "${WORK}/run.log"
TEST_RC=$?
set -e

cat "${WORK}/run.log"

if [ "${TEST_RC}" -ne 0 ]; then
    echo "FAIL: jni_shim test exited ${TEST_RC}" >&2
    exit 1
fi

echo "PASS: jni_shim unit test"
exit 0
