// Phase 1 - Host-side minimal JNI interface header (stand-in).
//
// The Linux x86-64 host has no Android NDK installed, so the subset of the
// Android JNI API (NDK r28c) required at Phase 1 is vendored here as a minimal
// stand-in. The real JNI ABI must be validated against the NDK r28c headers
// before Phase 3 Luau execution.
//
// UNVERIFIED: this header is a hand-written stand-in, not the real NDK jni.h.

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

typedef const struct JNINativeInterface_ *JNIEnv;

struct JavaVM_ {
    const struct JNIInvokeInterface_ *functions;
};
typedef struct JavaVM_ JavaVM;

struct JNIInvokeInterface_ {
    jint reserved0;
    jint reserved1;
    jint reserved2;
    jint (JNICALL *DestroyJavaVM)(JavaVM *vm);
    jint (JNICALL *AttachCurrentThread)(JavaVM *vm, void **penv, void *args);
    jint (JNICALL *DetachCurrentThread)(JavaVM *vm);
    jint (JNICALL *GetEnv)(JavaVM *vm, void **penv, jint version);
    jint (JNICALL *GetJavaVM)(JavaVM *vm, JavaVM **pvm);
    jint (JNICALL *AttachCurrentThreadAsDaemon)(JavaVM *vm, void **penv, void *args);
};

struct JNINativeInterface_ {
    jint reserved0;
    jint reserved1;
    jint reserved2;
    jint (JNICALL *GetVersion)(JNIEnv *env, jint *result);
    jint (JNICALL *GetEnv)(JavaVM *vm, void **penv, jint version);
    jint (JNICALL *GetJavaVM)(JavaVM *vm, JavaVM **pvm);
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
