#include "jni_shim.h"

#include <cstddef>
#include <mutex>

namespace ls {

namespace {

JavaVM g_host_vm;
JNIInvokeInterface_ g_host_invoke;
JNINativeInterface_ g_host_native;
JNIEnv_ g_host_env;

// JNINativeInterface_ slot indices from the JNI 1.6 specification. Slots 0-3
// are reserved; the 229 function slots start at index 4.
enum NativeSlot : int {
    kGetVersion = 4,
    kFindClass = 6,
    kExceptionOccurred = 15,
    kExceptionDescribe = 16,
    kExceptionClear = 17,
    kNewGlobalRef = 21,
    kDeleteGlobalRef = 22,
    kDeleteLocalRef = 23,
    kIsSameObject = 24,
    kNewLocalRef = 25,
    kEnsureLocalCapacity = 26,
    kGetMethodID = 33,
    kGetStaticMethodID = 113,
    kGetJavaVM = 219,
    kExceptionCheck = 228,
    kNewDirectByteBuffer = 229,
    kGetDirectBufferAddress = 230,
    kGetDirectBufferCapacity = 231,
    kGetObjectRefType = 232,
};

static_assert(sizeof(JNIInvokeInterface_) == 8 * sizeof(void *),
              "JNIInvokeInterface_ must be exactly 8 pointer-sized slots");
static_assert(offsetof(JNIInvokeInterface_, GetEnv) == 0x30,
              "JNIInvokeInterface_::GetEnv must be at byte offset 0x30");
static_assert(offsetof(JNIInvokeInterface_, AttachCurrentThreadAsDaemon) == 0x38,
              "JNIInvokeInterface_::AttachCurrentThreadAsDaemon must be at 0x38");
static_assert(sizeof(JNINativeInterface_) == 233 * sizeof(void *),
              "JNINativeInterface_ must be exactly 233 pointer-sized slots");
static_assert(offsetof(JNINativeInterface_, slots[228]) == 0x720,
              "JNINativeInterface_ slot 228 (ExceptionCheck) must be at 0x720");
static_assert(offsetof(JNIEnv_, functions) == 0,
              "JNIEnv_::functions must be the first member");

// ---------------------------------------------------------------------------
// JavaVM (JNIInvokeInterface_) stand-ins.
// ---------------------------------------------------------------------------

jint host_invoke_DestroyJavaVM(JavaVM*) {
    // UNVERIFIED: benign stand-in return value for the Phase 1 host stand-in.
    return JNI_OK;
}

jint host_invoke_AttachCurrentThread(JavaVM*, void** penv, void* args) {
    // Phase 1: bind the host JNIEnv wrapper into the attach context.
    // UNVERIFIED: benign stand-in behaviour.
    // JavaVMAttachArgs are accepted for contract fidelity but not interpreted.
    (void)args;
    if (penv != nullptr) {
        *penv = static_cast<void*>(&g_host_env);
    }
    return JNI_OK;
}

jint host_invoke_DetachCurrentThread(JavaVM*) {
    // UNVERIFIED: benign stand-in return value for the Phase 1 host stand-in.
    return JNI_OK;
}

jint host_invoke_GetEnv(JavaVM*, void** penv, jint) {
    // Phase 1: bind the host JNIEnv wrapper into the caller context.
    // UNVERIFIED: benign stand-in behaviour; real ART would validate the version.
    if (penv != nullptr) {
        *penv = static_cast<void*>(&g_host_env);
    }
    return JNI_OK;
}

jint host_invoke_AttachCurrentThreadAsDaemon(JavaVM*, void** penv, void* args) {
    // Phase 1: bind the host JNIEnv wrapper into the daemon context.
    // UNVERIFIED: benign stand-in behaviour.
    // JavaVMAttachArgs are accepted for contract fidelity but not interpreted.
    (void)args;
    if (penv != nullptr) {
        *penv = static_cast<void*>(&g_host_env);
    }
    return JNI_OK;
}

// ---------------------------------------------------------------------------
// JNIEnv (JNINativeInterface_) stand-ins.
//
// Every slot is populated so a library that indexes the table can never reach
// a NULL function pointer. Slots without a meaningful host implementation point
// at host_native_Unimplemented, which returns 0 (null/false/JNI_OK).
// ---------------------------------------------------------------------------

jint host_native_Unimplemented() {
    return 0;
}

jint host_native_GetVersion(JNIEnv, jint* result) {
    if (result != nullptr) {
        *result = JNI_VERSION_1_6;
    }
    return JNI_VERSION_1_6;
}

jclass host_native_FindClass(JNIEnv, const char*) {
    // UNVERIFIED: no host class loader exists in the Phase 1 stand-in.
    return nullptr;
}

jthrowable host_native_ExceptionOccurred(JNIEnv) {
    return nullptr;
}

void host_native_ExceptionDescribe(JNIEnv) {}

void host_native_ExceptionClear(JNIEnv) {}

jobject host_native_NewGlobalRef(JNIEnv, jobject obj) {
    // Phase 1: the host stand-in has no global-reference table; pass through.
    return obj;
}

void host_native_DeleteGlobalRef(JNIEnv, jobject) {}

void host_native_DeleteLocalRef(JNIEnv, jobject) {}

jboolean host_native_IsSameObject(JNIEnv, jobject a, jobject b) {
    return (a == b) ? JNI_TRUE : JNI_FALSE;
}

jobject host_native_NewLocalRef(JNIEnv, jobject obj) {
    return obj;
}

jint host_native_EnsureLocalCapacity(JNIEnv, jint) {
    return JNI_OK;
}

jmethodID host_native_GetMethodID(JNIEnv, jclass, const char*, const char*) {
    return nullptr;
}

jmethodID host_native_GetStaticMethodID(JNIEnv, jclass, const char*, const char*) {
    return nullptr;
}

jint host_native_GetJavaVM(JNIEnv, JavaVM** pvm) {
    if (pvm != nullptr) {
        *pvm = &g_host_vm;
    }
    return JNI_OK;
}

jboolean host_native_ExceptionCheck(JNIEnv) {
    // Phase 1: the stand-in never raises a pending Java exception.
    return JNI_FALSE;
}

jobject host_native_NewDirectByteBuffer(JNIEnv, void*, jlong) {
    return nullptr;
}

void* host_native_GetDirectBufferAddress(JNIEnv, jobject) {
    return nullptr;
}

jlong host_native_GetDirectBufferCapacity(JNIEnv, jobject) {
    return -1;
}

jint host_native_GetObjectRefType(JNIEnv, jobject) {
    return 0;  // JNIInvalidRefType
}

}  // namespace

JavaVM* JniState::g_vm = nullptr;
JNIEnv JniState::g_env = nullptr;

void JniState::set(JavaVM* vm, JNIEnv env) {
    // Phase 1: single-slot shared state. UNVERIFIED: JNIEnv is thread-local
    //   in ART; single-slot storage is a Phase 1 stand-in.
    g_vm = vm;
    g_env = env;
}

JNIEnv JniState::env() {
    return g_env;
}

JavaVM* JniState::vm() {
    return g_vm;
}

JavaVM* JniState::hostJavaVM() {
    // Phase 1 host stand-in: minimal JavaVM wrapping benign no-op interface
    //   tables. Used when no ART-backed VM is available on the Linux host.
    // UNVERIFIED: this is a Phase 1 stand-in, not a real ART runtime; the real
    //   libjnivm integration or ART substitute is a Phase 2/3 concern.
    //
    // Phase 1.8n: the tables use the real JNI ABI layout. GetEnv is reached at
    //   JNIInvokeInterface_ offset 0x30 and returns a C++ _JNIEnv wrapper whose
    //   functions table has all 233 slots populated (slot 228 is ExceptionCheck
    //   at offset 0x720).

    g_host_invoke.reserved0 = nullptr;
    g_host_invoke.reserved1 = nullptr;
    g_host_invoke.reserved2 = nullptr;
    g_host_invoke.DestroyJavaVM = &host_invoke_DestroyJavaVM;
    g_host_invoke.AttachCurrentThread = &host_invoke_AttachCurrentThread;
    g_host_invoke.DetachCurrentThread = &host_invoke_DetachCurrentThread;
    g_host_invoke.GetEnv = &host_invoke_GetEnv;
    g_host_invoke.AttachCurrentThreadAsDaemon = &host_invoke_AttachCurrentThreadAsDaemon;
    g_host_vm.functions = &g_host_invoke;

    for (auto& slot : g_host_native.slots) {
        slot = nullptr;
    }
    for (int i = 4; i < 233; ++i) {
        g_host_native.slots[i] =
            reinterpret_cast<JNIGenericFn>(&host_native_Unimplemented);
    }
    g_host_native.slots[kGetVersion] =
        reinterpret_cast<JNIGenericFn>(&host_native_GetVersion);
    g_host_native.slots[kFindClass] =
        reinterpret_cast<JNIGenericFn>(&host_native_FindClass);
    g_host_native.slots[kExceptionOccurred] =
        reinterpret_cast<JNIGenericFn>(&host_native_ExceptionOccurred);
    g_host_native.slots[kExceptionDescribe] =
        reinterpret_cast<JNIGenericFn>(&host_native_ExceptionDescribe);
    g_host_native.slots[kExceptionClear] =
        reinterpret_cast<JNIGenericFn>(&host_native_ExceptionClear);
    g_host_native.slots[kNewGlobalRef] =
        reinterpret_cast<JNIGenericFn>(&host_native_NewGlobalRef);
    g_host_native.slots[kDeleteGlobalRef] =
        reinterpret_cast<JNIGenericFn>(&host_native_DeleteGlobalRef);
    g_host_native.slots[kDeleteLocalRef] =
        reinterpret_cast<JNIGenericFn>(&host_native_DeleteLocalRef);
    g_host_native.slots[kIsSameObject] =
        reinterpret_cast<JNIGenericFn>(&host_native_IsSameObject);
    g_host_native.slots[kNewLocalRef] =
        reinterpret_cast<JNIGenericFn>(&host_native_NewLocalRef);
    g_host_native.slots[kEnsureLocalCapacity] =
        reinterpret_cast<JNIGenericFn>(&host_native_EnsureLocalCapacity);
    g_host_native.slots[kGetMethodID] =
        reinterpret_cast<JNIGenericFn>(&host_native_GetMethodID);
    g_host_native.slots[kGetStaticMethodID] =
        reinterpret_cast<JNIGenericFn>(&host_native_GetStaticMethodID);
    g_host_native.slots[kGetJavaVM] =
        reinterpret_cast<JNIGenericFn>(&host_native_GetJavaVM);
    g_host_native.slots[kExceptionCheck] =
        reinterpret_cast<JNIGenericFn>(&host_native_ExceptionCheck);
    g_host_native.slots[kNewDirectByteBuffer] =
        reinterpret_cast<JNIGenericFn>(&host_native_NewDirectByteBuffer);
    g_host_native.slots[kGetDirectBufferAddress] =
        reinterpret_cast<JNIGenericFn>(&host_native_GetDirectBufferAddress);
    g_host_native.slots[kGetDirectBufferCapacity] =
        reinterpret_cast<JNIGenericFn>(&host_native_GetDirectBufferCapacity);
    g_host_native.slots[kGetObjectRefType] =
        reinterpret_cast<JNIGenericFn>(&host_native_GetObjectRefType);

    g_host_env.functions = &g_host_native;

    g_vm = &g_host_vm;
    g_env = &g_host_env;
    return g_vm;
}

}  // namespace ls
