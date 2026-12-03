#include "jni_shim.h"

#include <mutex>

namespace ls {

namespace {

JavaVM g_host_vm;
JNIInvokeInterface_ g_host_invoke;
JNINativeInterface_ g_host_native;

jint host_invoke_DestroyJavaVM(JavaVM*) {
    // UNVERIFIED: benign stand-in return value for the Phase 1 host stand-in.
    return JNI_VERSION_1_6;
}

jint host_invoke_AttachCurrentThread(JavaVM*, void** penv, void* args) {
    // Phase 1: bind the host JNIEnv table into the attach context.
    // UNVERIFIED: benign stand-in behaviour.
    // JavaVMAttachArgs are accepted for contract fidelity but not interpreted.
    (void)args;
    if (penv != nullptr) {
        *penv = reinterpret_cast<void*>(&g_host_native);
    }
    return JNI_VERSION_1_6;
}

jint host_invoke_DetachCurrentThread(JavaVM*) {
    // UNVERIFIED: benign stand-in return value for the Phase 1 host stand-in.
    return JNI_VERSION_1_6;
}

jint host_invoke_GetEnv(JavaVM*, void** penv, jint) {
    // Phase 1: bind the host JNIEnv table into the caller context.
    // UNVERIFIED: benign stand-in behaviour; real ART would validate the version.
    if (penv != nullptr) {
        *penv = reinterpret_cast<void*>(&g_host_native);
    }
    return JNI_VERSION_1_6;
}

jint host_invoke_GetJavaVM(JavaVM*, JavaVM** pvm) {
    // UNVERIFIED: benign stand-in behaviour for the Phase 1 host stand-in.
    if (pvm != nullptr) {
        *pvm = &g_host_vm;
    }
    return JNI_VERSION_1_6;
}

jint host_invoke_AttachCurrentThreadAsDaemon(JavaVM*, void** penv, void* args) {
    // Phase 1: bind the host JNIEnv table into the daemon context.
    // UNVERIFIED: benign stand-in behaviour.
    // JavaVMAttachArgs are accepted for contract fidelity but not interpreted.
    (void)args;
    if (penv != nullptr) {
        *penv = reinterpret_cast<void*>(&g_host_native);
    }
    return JNI_VERSION_1_6;
}

jint host_native_GetVersion(JNIEnv*, jint* result) {
    // UNVERIFIED: benign stand-in behaviour for the Phase 1 host stand-in.
    if (result != nullptr) {
        *result = JNI_VERSION_1_6;
    }
    return JNI_VERSION_1_6;
}

jint host_native_GetEnv(JavaVM*, void** penv, jint) {
    // UNVERIFIED: benign stand-in behaviour for the Phase 1 host stand-in.
    if (penv != nullptr) {
        *penv = reinterpret_cast<void*>(&g_host_native);
    }
    return JNI_VERSION_1_6;
}

jint host_native_GetJavaVM(JavaVM*, JavaVM** pvm) {
    // UNVERIFIED: benign stand-in behaviour for the Phase 1 host stand-in.
    if (pvm != nullptr) {
        *pvm = &g_host_vm;
    }
    return JNI_VERSION_1_6;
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

    g_host_invoke.DestroyJavaVM = &host_invoke_DestroyJavaVM;
    g_host_invoke.AttachCurrentThread = &host_invoke_AttachCurrentThread;
    g_host_invoke.DetachCurrentThread = &host_invoke_DetachCurrentThread;
    g_host_invoke.GetEnv = &host_invoke_GetEnv;
    g_host_invoke.GetJavaVM = &host_invoke_GetJavaVM;
    g_host_invoke.AttachCurrentThreadAsDaemon = &host_invoke_AttachCurrentThreadAsDaemon;
    g_host_vm.functions = &g_host_invoke;

    g_host_native.GetVersion = &host_native_GetVersion;
    g_host_native.GetEnv = &host_native_GetEnv;
    g_host_native.GetJavaVM = &host_native_GetJavaVM;

    g_vm = &g_host_vm;
    g_env = &g_host_native;
    return g_vm;
}

}  // namespace ls
