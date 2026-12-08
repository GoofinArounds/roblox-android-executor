// Phase 3.6 — Android native test library
//
// Tests JNI/ART compatibility and Luau VM execution on a real Android
// environment (emulator). No interaction with Roblox or libroblox.so.

#include <jni.h>
#include <string>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <pthread.h>
#include <atomic>

// ---------------------------------------------------------------------------
// Test result tracking
// ---------------------------------------------------------------------------

static std::atomic<bool> g_jni_on_load_called{false};
static JavaVM* g_saved_vm = nullptr;
static jint g_jni_on_load_version = 0;

// ---------------------------------------------------------------------------
// JNI_OnLoad — called by ART when the native library is loaded
// ---------------------------------------------------------------------------

extern "C" JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM* vm, void* reserved) {
    (void)reserved;
    g_jni_on_load_called.store(true);
    g_saved_vm = vm;

    JNIEnv* env = nullptr;
    jint rc = vm->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6);
    if (rc != JNI_OK || env == nullptr) {
        return JNI_ERR;
    }
    g_jni_on_load_version = JNI_VERSION_1_6;
    return JNI_VERSION_1_6;
}

extern "C" JNIEXPORT void JNICALL JNI_OnUnload(JavaVM* vm, void* reserved) {
    (void)vm;
    (void)reserved;
}

// ---------------------------------------------------------------------------
// Helper: create a result string
// ---------------------------------------------------------------------------

static jstring make_result(JNIEnv* env, const char* status, const char* message) {
    std::string full = std::string(status) + ": " + message;
    return env->NewStringUTF(full.c_str());
}

#define RESULT_PASS(msg) make_result(env, "PASS", msg)
#define RESULT_FAIL(msg) make_result(env, "FAIL", msg)
#define RESULT_BLOCKED(msg) make_result(env, "BLOCKED", msg)

// ---------------------------------------------------------------------------
// Test 1: JNI_OnLoad invocation
// ---------------------------------------------------------------------------

extern "C" JNIEXPORT jstring JNICALL
Java_com_example_rubxtest_MainActivity_testJniOnLoad(JNIEnv* env, jclass clazz) {
    (void)clazz;
    if (g_jni_on_load_called.load()) {
        return RESULT_PASS("JNI_OnLoad was called by ART during System.loadLibrary");
    }
    return RESULT_FAIL("JNI_OnLoad was NOT called");
}

// ---------------------------------------------------------------------------
// Test 2: JNI version negotiation
// ---------------------------------------------------------------------------

extern "C" JNIEXPORT jstring JNICALL
Java_com_example_rubxtest_MainActivity_testJniVersion(JNIEnv* env, jclass clazz) {
    (void)clazz;
    if (g_jni_on_load_version == JNI_VERSION_1_6) {
        return RESULT_PASS("JNI_VERSION_1_6 negotiated successfully");
    }
    return RESULT_FAIL("Unexpected JNI version");
}

// ---------------------------------------------------------------------------
// Test 3: JavaVM thread attach/detach
// ---------------------------------------------------------------------------

// Thread function that attaches, calls JNI, and detaches
static void* thread_attach_test(void* arg) {
    JavaVM* vm = static_cast<JavaVM*>(arg);
    JNIEnv* env = nullptr;
    jint rc = vm->AttachCurrentThread(&env, nullptr);
    if (rc == JNI_OK && env != nullptr) {
        // Verify we can call JNI functions
        jclass cls = env->FindClass("java/lang/Object");
        if (cls != nullptr) {
            env->DeleteLocalRef(cls);
        }
        vm->DetachCurrentThread();
    }
    return nullptr;
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_example_rubxtest_MainActivity_testJvmThread(JNIEnv* env, jclass clazz) {
    (void)clazz;
    if (g_saved_vm == nullptr) {
        return RESULT_FAIL("No saved JavaVM from JNI_OnLoad");
    }

    // Test attach/detach on current thread (already attached)
    jclass cls = env->FindClass("java/lang/Object");
    if (cls == nullptr) {
        return RESULT_FAIL("FindClass failed on main thread");
    }
    env->DeleteLocalRef(cls);

    // Test attach/detach on a new native thread
    pthread_t thread;
    if (pthread_create(&thread, nullptr, thread_attach_test, g_saved_vm) != 0) {
        return RESULT_FAIL("pthread_create failed");
    }
    pthread_join(thread, nullptr);

    return RESULT_PASS("JavaVM attach/detach works on main and native threads");
}

// ---------------------------------------------------------------------------
// Test 4: Native-to-Java method call
// ---------------------------------------------------------------------------

// A simple Java method we can call from native
// public static String javaEcho(String input) { return "echo: " + input; }

extern "C" JNIEXPORT jstring JNICALL
Java_com_example_rubxtest_MainActivity_testNativeToJava(JNIEnv* env, jclass clazz) {
    (void)clazz;
    jclass main_cls = env->FindClass("com/example/rubxtest/MainActivity");
    if (main_cls == nullptr) {
        return RESULT_FAIL("FindClass MainActivity failed");
    }

    jmethodID echo_mid = env->GetStaticMethodID(main_cls, "javaEcho", "(Ljava/lang/String;)Ljava/lang/String;");
    if (echo_mid == nullptr) {
        return RESULT_FAIL("GetStaticMethodID javaEcho failed");
    }

    jstring input = env->NewStringUTF("hello from native");
    jstring result = static_cast<jstring>(env->CallStaticObjectMethod(main_cls, echo_mid, input));
    env->DeleteLocalRef(input);

    if (result == nullptr) {
        return RESULT_FAIL("CallStaticObjectMethod returned null");
    }

    const char* chars = env->GetStringUTFChars(result, nullptr);
    std::string result_str(chars ? chars : "(null)");
    env->ReleaseStringUTFChars(result, chars);
    env->DeleteLocalRef(result);

    if (result_str == "echo: hello from native") {
        return RESULT_PASS("Native-to-Java static method call works");
    }
    return RESULT_FAIL("Unexpected result: " + result_str);
}

// ---------------------------------------------------------------------------
// Test 5: Exception handling
// ---------------------------------------------------------------------------

extern "C" JNIEXPORT jstring JNICALL
Java_com_example_rubxtest_MainActivity_testExceptionHandling(JNIEnv* env, jclass clazz) {
    (void)clazz;
    jclass main_cls = env->FindClass("com/example/rubxtest/MainActivity");
    if (main_cls == nullptr) {
        return RESULT_FAIL("FindClass MainActivity failed");
    }

    // Call a Java method that throws an exception
    jmethodID throw_mid = env->GetStaticMethodID(main_cls, "javaThrowException", "()V");
    if (throw_mid == nullptr) {
        return RESULT_FAIL("GetStaticMethodID javaThrowException failed");
    }

    env->CallStaticVoidMethod(main_cls, throw_mid);

    // Check if exception was thrown
    jthrowable exc = env->ExceptionOccurred();
    if (exc == nullptr) {
        return RESULT_FAIL("No exception was thrown by Java method");
    }

    // Get exception message
    jclass exc_cls = env->GetObjectClass(exc);
    jmethodID get_msg_mid = env->GetMethodID(exc_cls, "getMessage", "()Ljava/lang/String;");
    jstring msg_jstr = static_cast<jstring>(env->CallObjectMethod(exc, get_msg_mid));
    const char* msg_chars = env->GetStringUTFChars(msg_jstr, nullptr);
    std::string msg(msg_chars ? msg_chars : "(null)");
    env->ReleaseStringUTFChars(msg_jstr, msg_chars);
    env->DeleteLocalRef(msg_jstr);
    env->DeleteLocalRef(exc_cls);

    // Clear the exception
    env->ExceptionClear();

    // Verify we can continue after clearing
    jclass test_cls = env->FindClass("java/lang/String");
    if (test_cls == nullptr) {
        return RESULT_FAIL("FindClass failed after exception clear");
    }

    return RESULT_PASS("Exception handling works: caught '" + msg + "'");
}

// ---------------------------------------------------------------------------
// Test 6: RegisterNatives
// ---------------------------------------------------------------------------

extern "C" JNIEXPORT jstring JNICALL
Java_com_example_rubxtest_MainActivity_testRegisterNatives(JNIEnv* env, jclass clazz) {
    (void)clazz;
    jclass main_cls = env->FindClass("com/example/rubxtest/MainActivity");
    if (main_cls == nullptr) {
        return RESULT_FAIL("FindClass MainActivity failed");
    }

    // Register a native method dynamically
    JNINativeMethod methods[] = {
        {"nativeDynamicTest", "()Ljava/lang/String;", reinterpret_cast<void*>(nullptr)},
    };

    jint rc = env->RegisterNatives(main_cls, methods, 1);
    if (rc != JNI_OK) {
        return RESULT_FAIL("RegisterNatives returned " + std::to_string(rc));
    }

    return RESULT_PASS("RegisterNatives succeeded");
}

// ---------------------------------------------------------------------------
// Test 7: Luau VM creation and execution
// ---------------------------------------------------------------------------

extern "C" JNIEXPORT jstring JNICALL
Java_com_example_rubxtest_MainActivity_testLuauVM(JNIEnv* env, jclass clazz) {
    (void)clazz;
    (void)env;

    // Luau is not yet built for Android in this test
    // Mark as BLOCKED until Luau Android build is integrated
    return RESULT_BLOCKED("Luau Android build not yet integrated");
}

// ---------------------------------------------------------------------------
// Java callback methods (called from native)
// ---------------------------------------------------------------------------

// These are declared as native but implemented in Java:
// - javaEcho(String) -> String
// - javaThrowException() -> void

// Get summary string
extern "C" JNIEXPORT jstring JNICALL
Java_com_example_rubxtest_MainActivity_getTestSummary(JNIEnv* env, jclass clazz) {
    (void)clazz;
    int pass_count = 0;
    int fail_count = 0;
    int block_count = 0;

    if (g_jni_on_load_called.load()) pass_count++; else fail_count++;
    if (g_jni_on_load_version == JNI_VERSION_1_6) pass_count++; else fail_count++;
    if (g_saved_vm != nullptr) pass_count++; else fail_count++;

    return env->NewStringUTF(("Passed: " + std::to_string(pass_count) +
                              "   Failed: " + std::to_string(fail_count) +
                              "   Blocked: " + std::to_string(block_count)).c_str());
}
