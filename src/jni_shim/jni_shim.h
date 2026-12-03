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
    static JNIEnv g_env;
};

}  // namespace ls
