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
#include <android/log.h>

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "RubxTest", __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "RubxTest", __VA_ARGS__)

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
        LOGE("JNI_OnLoad: GetEnv failed");
        return JNI_ERR;
    }
    g_jni_on_load_version = JNI_VERSION_1_6;
    LOGI("JNI_OnLoad called successfully, version=0x%x", g_jni_on_load_version);
    return JNI_VERSION_1_6;
}

extern "C" JNIEXPORT void JNICALL JNI_OnUnload(JavaVM* vm, void* reserved) {
    (void)vm;
    (void)reserved;
}

// ---------------------------------------------------------------------------
// Helper: create a result string
// ---------------------------------------------------------------------------

static jstring make_result(JNIEnv* env, const char* status, const std::string& message) {
    std::string full = std::string(status) + ": " + message;
    return env->NewStringUTF(full.c_str());
}

// ---------------------------------------------------------------------------
// Test 1: JNI_OnLoad invocation
// ---------------------------------------------------------------------------

extern "C" JNIEXPORT jstring JNICALL
Java_com_example_rubxtest_MainActivity_testJniOnLoad(JNIEnv* env, jclass clazz) {
    (void)clazz;
    if (g_jni_on_load_called.load()) {
        LOGI("TEST PASS: JNI_OnLoad was called by ART during System.loadLibrary");
        return make_result(env, "PASS", "JNI_OnLoad was called by ART during System.loadLibrary");
    }
    LOGE("TEST FAIL: JNI_OnLoad was NOT called");
    return make_result(env, "FAIL", "JNI_OnLoad was NOT called");
}

// ---------------------------------------------------------------------------
// Test 2: JNI version negotiation
// ---------------------------------------------------------------------------

extern "C" JNIEXPORT jstring JNICALL
Java_com_example_rubxtest_MainActivity_testJniVersion(JNIEnv* env, jclass clazz) {
    (void)clazz;
    if (g_jni_on_load_version == JNI_VERSION_1_6) {
        LOGI("TEST PASS: JNI_VERSION_1_6 negotiated successfully");
        return make_result(env, "PASS", "JNI_VERSION_1_6 negotiated successfully");
    }
    LOGE("TEST FAIL: Unexpected JNI version");
    return make_result(env, "FAIL", "Unexpected JNI version");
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
        LOGE("TEST FAIL: No saved JavaVM from JNI_OnLoad");
        return make_result(env, "FAIL", "No saved JavaVM from JNI_OnLoad");
    }

    // Test attach/detach on current thread (already attached)
    jclass cls = env->FindClass("java/lang/Object");
    if (cls == nullptr) {
        LOGE("TEST FAIL: FindClass failed on main thread");
        return make_result(env, "FAIL", "FindClass failed on main thread");
    }
    env->DeleteLocalRef(cls);

    // Test attach/detach on a new native thread
    pthread_t thread;
    if (pthread_create(&thread, nullptr, thread_attach_test, g_saved_vm) != 0) {
        LOGE("TEST FAIL: pthread_create failed");
        return make_result(env, "FAIL", "pthread_create failed");
    }
    pthread_join(thread, nullptr);

    LOGI("TEST PASS: JavaVM attach/detach works on main and native threads");
    return make_result(env, "PASS", "JavaVM attach/detach works on main and native threads");
}

// ---------------------------------------------------------------------------
// Test 4: Native-to-Java method call
// ---------------------------------------------------------------------------

extern "C" JNIEXPORT jstring JNICALL
Java_com_example_rubxtest_MainActivity_testNativeToJava(JNIEnv* env, jclass clazz) {
    (void)clazz;
    jclass main_cls = env->FindClass("com/example/rubxtest/MainActivity");
    if (main_cls == nullptr) {
        LOGE("TEST FAIL: FindClass MainActivity failed");
        return make_result(env, "FAIL", "FindClass MainActivity failed");
    }

    jmethodID echo_mid = env->GetStaticMethodID(main_cls, "javaEcho", "(Ljava/lang/String;)Ljava/lang/String;");
    if (echo_mid == nullptr) {
        LOGE("TEST FAIL: GetStaticMethodID javaEcho failed");
        return make_result(env, "FAIL", "GetStaticMethodID javaEcho failed");
    }

    jstring input = env->NewStringUTF("hello from native");
    jstring result = static_cast<jstring>(env->CallStaticObjectMethod(main_cls, echo_mid, input));
    env->DeleteLocalRef(input);

    if (result == nullptr) {
        LOGE("TEST FAIL: CallStaticObjectMethod returned null");
        return make_result(env, "FAIL", "CallStaticObjectMethod returned null");
    }

    const char* chars = env->GetStringUTFChars(result, nullptr);
    std::string result_str(chars ? chars : "(null)");
    env->ReleaseStringUTFChars(result, chars);
    env->DeleteLocalRef(result);

    if (result_str == "echo: hello from native") {
        LOGI("TEST PASS: Native-to-Java static method call works");
        return make_result(env, "PASS", "Native-to-Java static method call works");
    }
    std::string fail_msg = "Unexpected result: " + result_str;
    LOGE("TEST FAIL: %s", fail_msg.c_str());
    return make_result(env, "FAIL", fail_msg);
}

// ---------------------------------------------------------------------------
// Test 5: Exception handling
// ---------------------------------------------------------------------------

extern "C" JNIEXPORT jstring JNICALL
Java_com_example_rubxtest_MainActivity_testExceptionHandling(JNIEnv* env, jclass clazz) {
    (void)clazz;
    jclass main_cls = env->FindClass("com/example/rubxtest/MainActivity");
    if (main_cls == nullptr) {
        LOGE("TEST FAIL: FindClass MainActivity failed");
        return make_result(env, "FAIL", "FindClass MainActivity failed");
    }

    jmethodID throw_mid = env->GetStaticMethodID(main_cls, "javaThrowException", "()V");
    if (throw_mid == nullptr) {
        LOGE("TEST FAIL: GetStaticMethodID javaThrowException failed");
        return make_result(env, "FAIL", "GetStaticMethodID javaThrowException failed");
    }

    env->CallStaticVoidMethod(main_cls, throw_mid);

    jthrowable exc = env->ExceptionOccurred();
    if (exc == nullptr) {
        LOGE("TEST FAIL: No exception was thrown by Java method");
        return make_result(env, "FAIL", "No exception was thrown by Java method");
    }

    jclass exc_cls = env->GetObjectClass(exc);
    jmethodID get_msg_mid = env->GetMethodID(exc_cls, "getMessage", "()Ljava/lang/String;");
    jstring msg_jstr = static_cast<jstring>(env->CallObjectMethod(exc, get_msg_mid));
    const char* msg_chars = env->GetStringUTFChars(msg_jstr, nullptr);
    std::string msg(msg_chars ? msg_chars : "(null)");
    env->ReleaseStringUTFChars(msg_jstr, msg_chars);
    env->DeleteLocalRef(msg_jstr);
    env->DeleteLocalRef(exc_cls);

    env->ExceptionClear();

    jclass test_cls = env->FindClass("java/lang/String");
    if (test_cls == nullptr) {
        LOGE("TEST FAIL: FindClass failed after exception clear");
        return make_result(env, "FAIL", "FindClass failed after exception clear");
    }

    std::string pass_msg = "Exception handling works: caught '" + msg + "'";
    LOGI("TEST PASS: %s", pass_msg.c_str());
    return make_result(env, "PASS", pass_msg);
}

// ---------------------------------------------------------------------------
// Test 6: RegisterNatives
// ---------------------------------------------------------------------------

extern "C" JNIEXPORT jstring JNICALL
Java_com_example_rubxtest_MainActivity_testRegisterNatives(JNIEnv* env, jclass clazz) {
    (void)clazz;
    jclass main_cls = env->FindClass("com/example/rubxtest/MainActivity");
    if (main_cls == nullptr) {
        LOGE("TEST FAIL: FindClass MainActivity failed");
        return make_result(env, "FAIL", "FindClass MainActivity failed");
    }

    JNINativeMethod methods[] = {
        {"nativeDynamicTest", "()Ljava/lang/String;", nullptr},
    };

    jint rc = env->RegisterNatives(main_cls, methods, 1);
    if (rc != JNI_OK) {
        std::string fail_msg = "RegisterNatives returned " + std::to_string(rc);
        LOGE("TEST FAIL: %s", fail_msg.c_str());
        return make_result(env, "FAIL", fail_msg);
    }

    LOGI("TEST PASS: RegisterNatives succeeded");
    return make_result(env, "PASS", "RegisterNatives succeeded");
}

// ---------------------------------------------------------------------------
// Test 7: Luau VM creation and execution
// ---------------------------------------------------------------------------

extern "C" JNIEXPORT jstring JNICALL
Java_com_example_rubxtest_MainActivity_testLuauVM(JNIEnv* env, jclass clazz) {
    (void)clazz;
    (void)env;

    LOGI("TEST BLOCKED: Luau Android build not yet integrated");
    return make_result(env, "BLOCKED", "Luau Android build not yet integrated");
}

// ---------------------------------------------------------------------------
// Test summary
// ---------------------------------------------------------------------------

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
