// Phase 1 - Host-side minimal JNI interface header (stand-in).
//
// The Linux x86-64 host has no Android NDK installed, so the subset of the
// Android JNI API (NDK r28c) required at Phase 1 is vendored here as a minimal
// stand-in. The real JNI ABI must be validated against the NDK r28c headers
// before Phase 3 Luau execution.
//
// UNVERIFIED: this header is a hand-written stand-in, not the real NDK jni.h.
//
// Phase 1.8n: the interface layouts below now match the real JNI ABI:
//   * JNIInvokeInterface_: 3 reserved void* slots then 5 functions
//     (DestroyJavaVM, AttachCurrentThread, DetachCurrentThread, GetEnv,
//     AttachCurrentThreadAsDaemon). GetEnv is at byte offset 0x30.
//   * JNINativeInterface_: 4 reserved void* slots then 229 functions.
//     ExceptionCheck is slot 228, at byte offset 0x720.
//   * JNIEnv uses the C++ _JNIEnv layout: a pointer to a wrapper whose first
//     field is the JNINativeInterface_ table pointer. libroblox consumes this
//     form (it reads env->functions before indexing the table).

#ifndef JNI_H_HOST_STANDIN
#define JNI_H_HOST_STANDIN

#include <stdint.h>

#define JNIEXPORT
#define JNIIMPORT
#define JNICALL

#ifdef __cplusplus
extern "C" {
#endif

typedef int8_t jbyte;
typedef uint16_t jchar;
typedef int16_t jshort;
typedef int32_t jint;
typedef int64_t jlong;
typedef float jfloat;
typedef double jdouble;
typedef uint8_t jboolean;
typedef void *jobject;
typedef jobject jclass;
typedef jobject jstring;
typedef jobject jarray;
typedef jobject jthrowable;
typedef jobject jweak;
typedef void *jmethodID;
typedef void *jfieldID;

struct JNINativeInterface_;

// C++ JNIEnv layout: JNIEnv is a pointer to a wrapper whose first member is the
// function table. (In the C ABI JNIEnv is the table pointer itself; the Android
// C++ headers use the wrapper form, which is what libroblox consumes.)
struct JNIEnv_;
typedef struct JNIEnv_ *JNIEnv;

struct JavaVM_ {
    const struct JNIInvokeInterface_ *functions;
};
typedef struct JavaVM_ JavaVM;

// Real JNIInvokeInterface_ layout: three reserved void* slots, then the five
// JavaVM functions. GetEnv is at byte offset 0x30 (slot 6).
struct JNIInvokeInterface_ {
    void *reserved0;
    void *reserved1;
    void *reserved2;
    jint (JNICALL *DestroyJavaVM)(JavaVM *vm);
    jint (JNICALL *AttachCurrentThread)(JavaVM *vm, void **penv, void *args);
    jint (JNICALL *DetachCurrentThread)(JavaVM *vm);
    jint (JNICALL *GetEnv)(JavaVM *vm, void **penv, jint version);
    jint (JNICALL *AttachCurrentThreadAsDaemon)(JavaVM *vm, void **penv, void *args);
};

struct JNIEnv_ {
    const struct JNINativeInterface_ *functions;
};

// Real JNINativeInterface_ shape: 4 reserved void* slots followed by 229
// function slots. Kept as a raw slot array so the byte offsets match the ABI
// exactly (slot N is at byte offset N * sizeof(void*)).
typedef void (JNICALL *JNIGenericFn)(void);
struct JNINativeInterface_ {
    JNIGenericFn slots[233];
};

#define JNI_VERSION_1_6 0x00010006
#define JNI_VERSION_1_8 0x00010008
#define JNI_VERSION_2_0 0x00020000
#define JNI_OK 0
#define JNI_TRUE 1
#define JNI_FALSE 0

// UNVERIFIED: JNI_OnLoad entry point shape on the Linux host; the real NDK
//   jni.h declares this with the same (JavaVM*, void*) contract used by ART.
jint JNI_OnLoad(JavaVM *vm, void *env);

#ifdef __cplusplus
}
#endif

#endif  // JNI_H_HOST_STANDIN
