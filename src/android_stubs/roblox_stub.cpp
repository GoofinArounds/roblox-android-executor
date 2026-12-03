// Phase 1 - stub: libroblox.so used by the launch smoke test.
// UNVERIFIED: this stub replaces the real libroblox.so; the real library
//   exports JNI_OnLoad@@LIBROBLOX and drives its own init from ART.

#include <jni.h>

#include <stdio.h>

extern "C" int __system_property_get(const char* name, char* value);
extern "C" int __android_log_print(int prio, const char* tag, const char* fmt, ...);
extern "C" int eglInitialize(void* display, int* major, int* minor);
extern "C" void* AAssetManager_create(const char* storagePath, const char* apkPath);

extern "C" jint JNI_OnLoad(JavaVM* vm, void* env) {
    // Phase 1 stub entry point: exercise the Android gap shims through the
    //   stub dependency chain before reporting the JNI version.
    // UNVERIFIED: stub behaviour; real JNI_OnLoad contract under Linux host is
    //   still pending Phase 1 live validation.
    fprintf(stderr, "[stub] libroblox: JNI_OnLoad called\n");
    char value[64];
    __system_property_get("ro.build.version.sdk", value);
    fprintf(stderr, "[stub] libroblox: __system_property_get -> %s\n", value);
    __android_log_print(3, "rbx_stub", "stub log call", nullptr);
    eglInitialize(nullptr, nullptr, nullptr);
    void* mgr = AAssetManager_create(nullptr, nullptr);
    fprintf(stderr, "[stub] libroblox: AAssetManager_create -> %p\n", mgr);
    fprintf(stderr, "[stub] libroblox: stub JNI_OnLoad init sequence done\n");
    return JNI_VERSION_1_6;
}
