#pragma once

#include <jni.h>

namespace ls {

// Phase 1 JNI shim: owns the JavaVM/JNIEnv pair the loaded library received
// via its JNI_OnLoad entry point, and supplies the Phase 1 host stand-in JavaVM
// used until a real ART-backed VM exists (libjnivm integration or equivalent).
// UNVERIFIED: ART-free host has no real JavaVM backing; an ART substitute or
//   libjnivm integration is required before Phase 3 Luau execution.

class JniState {
public:
    static void set(JavaVM* vm, JNIEnv env);
    static JNIEnv env();
    static JavaVM* vm();
    static JavaVM* hostJavaVM();

private:
    static JavaVM* g_vm;
    static thread_local JNIEnv g_env;
};

// Phase 1.10 app-lifecycle driver support.

// A non-null opaque jobject token the shim hands out for every object-returning
// JNI call. The driver uses it as the receiver for the exported
// Java_com_roblox_*_nativeAppBridge* entry points.
jobject shim_shared_object();

// Path B discovery: returns the function pointer registered through
// JNIEnv::RegisterNatives for `name`, or nullptr if no such native was
// registered during JNI_OnLoad. Only used when Path A (exported Java_* symbols)
// does not cover an entry point.
void* shim_lookup_registered_native(const char* name);

}  // namespace ls
