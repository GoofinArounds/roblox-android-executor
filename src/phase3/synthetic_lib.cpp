// Phase 3.5 - Real-Environment Compatibility Verification
//
// Synthetic native library that exports JNI_OnLoad, used to verify that the
// project's JNI shim can correctly host a real shared library's JNI_OnLoad
// entry point. This simulates what libroblox.so would do on a real Android
// device, but uses code we fully control.
//
// No interaction with libroblox.so or Roblox's private runtime.
// No script injection, no protected-state extraction, no protection bypasses.

#include "jni.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <atomic>

// The project's jni.h stand-in does not define JNI_ERR or JNINativeMethod.
// Define them here for the synthetic library.
#ifndef JNI_ERR
#define JNI_ERR (-1)
#endif

typedef struct {
    const char* name;
    const char* signature;
    void* fnPtr;
} JNINativeMethod;

// Track JNI_OnLoad calls for verification.
static std::atomic<int> g_jni_on_load_calls{0};
static std::atomic<int> g_jni_on_load_success{0};
static JavaVM* g_saved_vm = nullptr;

// A simple native method implementation.
static jint native_add(JNIEnv env, jclass clazz, jint a, jint b) {
    (void)env;
    (void)clazz;
    return a + b;
}

static jstring native_echo(JNIEnv env, jclass clazz, jstring s) {
    if (s == nullptr) {
        typedef jstring (*NewStringUTFFn)(JNIEnv, const char*);
        auto new_utf = reinterpret_cast<NewStringUTFFn>(
            env->functions->slots[167]);
        return new_utf(env, "(null)");
    }
    // GetStringUTFChars is slot 169
    typedef const char* (*GetStringUTFCharsFn)(JNIEnv, jstring, jboolean*);
    auto get_utf_chars = reinterpret_cast<GetStringUTFCharsFn>(
        env->functions->slots[169]);
    const char* chars = get_utf_chars(env, s, nullptr);
    if (chars == nullptr) {
        return nullptr;
    }
    // Build an echoed string.
    size_t len = std::strlen(chars);
    char* buf = static_cast<char*>(std::malloc(len + 8));
    if (buf == nullptr) {
        typedef void (*ReleaseStringUTFCharsFn)(JNIEnv, jstring, const char*);
        auto release_utf_chars = reinterpret_cast<ReleaseStringUTFCharsFn>(
            env->functions->slots[170]);
        release_utf_chars(env, s, chars);
        return nullptr;
    }
    std::memcpy(buf, "echo: ", 6);
    std::memcpy(buf + 6, chars, len);
    buf[6 + len] = '\0';
    typedef jstring (*NewStringUTFFn)(JNIEnv, const char*);
    auto new_utf = reinterpret_cast<NewStringUTFFn>(
        env->functions->slots[167]);
    jstring result = new_utf(env, buf);
    std::free(buf);
    typedef void (*ReleaseStringUTFCharsFn2)(JNIEnv, jstring, const char*);
    auto release_utf_chars2 = reinterpret_cast<ReleaseStringUTFCharsFn2>(
        env->functions->slots[170]);
    release_utf_chars2(env, s, chars);
    return result;
}

// JNI native method registration table.
static const JNINativeMethod kMethods[] = {
    {"nativeAdd", "(II)I", reinterpret_cast<void*>(native_add)},
    {"nativeEcho", "(Ljava/lang/String;)Ljava/lang/String;",
     reinterpret_cast<void*>(native_echo)},
};

// JNI_OnLoad entry point - this is what a real Android native library exports.
// The project's JNI shim must be able to call this through its JavaVM/JNIEnv
// stand-in tables.
extern "C" JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM* vm, void* reserved) {
    (void)reserved;
    ++g_jni_on_load_calls;
    g_saved_vm = vm;

    // Verify the VM is non-null.
    if (vm == nullptr) {
        return JNI_ERR;
    }

    // Get the JNIEnv for the current thread through the shim's JavaVM
    // invoke interface table.
    JNIEnv env = nullptr;
    jint rc = vm->functions->GetEnv(vm, reinterpret_cast<void**>(&env),
                                    JNI_VERSION_1_6);
    if (rc != JNI_OK || env == nullptr) {
        // Try attaching the current thread.
        rc = vm->functions->AttachCurrentThread(vm,
                                                reinterpret_cast<void**>(&env),
                                                nullptr);
        if (rc != JNI_OK || env == nullptr) {
            return JNI_ERR;
        }
    }

    // Register native methods for a test class.
    typedef jclass (*FindClassFn)(JNIEnv, const char*);
    auto find_class = reinterpret_cast<FindClassFn>(
        env->functions->slots[6]); // FindClass
    jclass clazz = find_class(env, "com/example/test/NativeTest");
    if (clazz != nullptr) {
        typedef jint (*RegisterNativesFn)(JNIEnv, jclass,
                                          const JNINativeMethod*, jint);
        auto register_natives = reinterpret_cast<RegisterNativesFn>(
            env->functions->slots[215]); // RegisterNatives
        rc = register_natives(env, clazz, kMethods,
                              sizeof(kMethods) / sizeof(kMethods[0]));
        // Registration failure is not fatal - the library still loaded.
    }

    ++g_jni_on_load_success;
    return JNI_VERSION_1_6;
}

extern "C" JNIEXPORT void JNICALL JNI_OnUnload(JavaVM* vm, void* reserved) {
    (void)vm;
    (void)reserved;
}

// Accessor for test verification.
extern "C" int synthetic_lib_get_on_load_calls() {
    return static_cast<int>(g_jni_on_load_calls.load());
}

extern "C" int synthetic_lib_get_on_load_success() {
    return static_cast<int>(g_jni_on_load_success.load());
}

extern "C" void* synthetic_lib_get_saved_vm() {
    return reinterpret_cast<void*>(g_saved_vm);
}
