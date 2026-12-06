// Phase 1 - Native Wrapper / Runtime Shim: launcher entry point.
//
/// Phase 1.8b - added signal handlers to diagnose the allocator abort.
/// Drives the Roblox Android client native library chain on the Linux host:
/// resolves libroblox.so + its dependency chain, then hands off to the
/// library's JNI_OnLoad entry point.
//
// UNVERIFIED: this file has not been executed against a real libroblox.so;
//   dlopen flags, JNI_OnLoad signature/return contract, and entry-point
///   behaviour are assumptions pending Phase 1 live testing.
#include <dlfcn.h>
#include <jni.h>
#include <stdio.h>
#include <string>
#include <execinfo.h>
#include <signal.h>
#include <unistd.h>

#include "jni_shim.h"
#include "linker_shim.h"

namespace {

void* g_handle = nullptr;

// Phase 1.8b - signal handler for diagnostics
void signal_handler(int sig) {
    const char* sig_name = "UNKNOWN";
    switch (sig) {
        case SIGABRT: sig_name = "SIGABRT"; break;
        case SIGSEGV: sig_name = "SIGSEGV"; break;
        case SIGILL:  sig_name = "SIGILL";  break;
        case SIGBUS:  sig_name = "SIGBUS";  break;
    }
    fprintf(stderr, "\n[signal] %s caught\n", sig_name);

    void* buffer[64];
    int nptrs = backtrace(buffer, 64);
    char** strings = backtrace_symbols(buffer, nptrs);

    for (int i = 0; i < nptrs; ++i) {
        Dl_info info;
        if (dladdr(buffer[i], &info) && info.dli_fname) {
            // Print module path and offset from module base
            uintptr_t offset = (uintptr_t)buffer[i] - (uintptr_t)info.dli_fbase;
            fprintf(stderr, "  frame %2d: %s+%#lx  %s\n", i, info.dli_fname, offset, strings[i]);
        } else if (info.dli_fname) {
            fprintf(stderr, "  frame %2d: %s  %s\n", i, info.dli_fname, strings[i]);
        } else {
            fprintf(stderr, "  frame %2d: %s\n", i, strings[i]);
        }
    }
    free(strings);
    // Do NOT re-raise; we want the original exit status (134 for SIGABRT)
    // to be preserved by the shell. Just let the signal default action run.
    signal(sig, SIG_DFL);
    raise(sig);
}

void install_signal_handlers() {
    struct sigaction sa = {};
    sa.sa_handler = signal_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESETHAND;
    sigaction(SIGABRT, &sa, nullptr);
    sigaction(SIGSEGV, &sa, nullptr);
    sigaction(SIGILL,  &sa, nullptr);
    sigaction(SIGBUS,  &sa, nullptr);
}

// JNI_OnLoad contract as consumed on the Linux host: the ART runtime hands
// the library a JavaVM* plus a JNIEnv* interface pointer; the return value is
// the highest JNI version the library supports.
// UNVERIFIED: bionic exposes android_dlopen with its own linker namespace; the
//   Linux host equivalent is glibc dlopen (RTLD_NOW | RTLD_LOCAL).
using JNI_OnLoadFn = jint (*)(JavaVM*, void*);
JNI_OnLoadFn g_jni_on_load = nullptr;

}  // namespace

extern "C" jint ls_launch_rbx(JavaVM* vm, JNIEnv env) {
    // Phase 1: capture the JavaVM/JNIEnv pair in the shim state, then hand
    //   into the library's JNI_OnLoad entry point.
    ls::JniState::set(vm, env);
    // JNI_OnLoad contract: reserved parameter is always null in the ART path.
    // UNVERIFIED: real ART may pass a reserved value; Phase 1 host stand-in
    //   contract requires null.
    return g_jni_on_load(vm, nullptr);
}

namespace {

// Phase 1.10 app-lifecycle driver. Path A: libroblox exports the
// Java_com_roblox_*_nativeAppBridge* entry points directly, so the driver
// resolves them with dlsym and calls them after JNI_OnLoad. The JNI receiver is
// the shim's shared opaque object token; the shim never dereferences it.
using AppBridgeFn = void (*)(JNIEnv, jobject, void*, void*, void*, void*, void*, void*);

struct DriverStep {
    const char* label;
    const char* symbol;
};

// The plausible Roblox Android startup order. The Activity calls SetInitParams,
// then the GL/app bridge initialises and starts the app, then the Lua/DataModel
// side is started. Round 1/2 called only the last step; Round 3 calls the chain.
const DriverStep kStartOnlySteps[] = {
    {"nativeAppBridgeStartLuaAppDM",
     "Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeStartLuaAppDM"},
};

const DriverStep kFullStartupSteps[] = {
    {"nativeAppBridgeSetInitParams",
     "Java_com_roblox_client_startup_MainGameActivity_nativeAppBridgeSetInitParams"},
    {"nativeAppBridgeV2InitWithParams",
     "Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2InitWithParams"},
    {"nativeAppBridgeAppStart",
     "Java_com_roblox_engine_jni_NativeAppBridgeInterface_nativeAppBridgeAppStart__"
     "Ljava_lang_String_2Ljava_lang_String_2ZLjava_lang_String_2Ljava_lang_String_2"
     "Ljava_lang_String_2"},
    {"nativeAppBridgeV2StartAppWithParams",
     "Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2StartAppWithParams"},
    {"nativeAppBridgeStartLuaAppDM",
     "Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeStartLuaAppDM"},
};

void drive_steps(void* handle, JNIEnv env, const DriverStep* steps, size_t count) {
    const jobject receiver = ls::shim_shared_object();
    fprintf(stderr, "[1.10] driver: path=A (exported Java_* symbols)\n");
    for (size_t i = 0; i < count; ++i) {
        const DriverStep& step = steps[i];
        dlerror();
        void* sym = dlsym(handle, step.symbol);
        const char* err = dlerror();
        if (sym == nullptr) {
            fprintf(stderr, "[1.10] driver: dlsym(%s) failed: %s\n", step.label,
                    err ? err : "symbol not found");
            continue;
        }
        fprintf(stderr, "[1.10] driver: %s=%p\n", step.label, sym);
        fprintf(stderr, "[1.10] driver: call %s(env=%p, receiver=%p)\n", step.label,
                static_cast<void*>(env), receiver);
        auto fn = reinterpret_cast<AppBridgeFn>(sym);
        // Extra arguments are ABI-harmless; JNI integer/object parameters use
        // the integer registers, and the unused slots are never read.
        fn(env, receiver, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr);
        fprintf(stderr, "[1.10] driver: return %s\n", step.label);
    }
}

void drive_app(void* handle, JNIEnv env, bool full_chain) {
    if (full_chain) {
        drive_steps(handle, env, kFullStartupSteps,
                    sizeof(kFullStartupSteps) / sizeof(kFullStartupSteps[0]));
    } else {
        drive_steps(handle, env, kStartOnlySteps,
                    sizeof(kStartOnlySteps) / sizeof(kStartOnlySteps[0]));
    }

    // Phase 1.20: announce the surface to libroblox — the missing render trigger.
    // Roblox's Activity calls UpdateSurfaceAppWithPlatformParams when the SurfaceView
    // attaches. Without this, libroblox never attempts EGL.
    // Signature from disasm (0x242d488): (JNIEnv*, jclass, jobject surface, jstring platformParams)
    //   rdi=env, rsi=jclass, rdx=3rd arg→r15 (surface pointer), rcx=4th arg→rbx (platform params)
    // NOTE: Calling this with (nullptr, nullptr) causes a SIGSEGV inside libroblox
    //       after ANativeWindow_release (UPDATE-CRASH). Skipping for now; will retry
    //       in 1.21 with corrected signature or alternate surface token.
    //
    // void* surface_sym = dlsym(handle,
    //     "Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2UpdateSurfaceAppWithPlatformParams");
    // ...

    // Phase 1.20b: try SendAppEventOnAppReady — signals app is ready to render.
    // Signature from disasm (0x2c76d18): uses rcx, r8, r9 as args 3-5 (6 args total).
    // CRASH: calling this causes SIGSEGV inside libroblox. Skipping; will retry
    //        in 1.21 with corrected signature or alternate approach.
    //
    // void* ready_sym = dlsym(handle,
    //     "Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2SendAppEventOnAppReady");
    // ...

    // Phase 1.20: announce the surface to libroblox — the missing render trigger.
    // Roblox's Activity calls UpdateSurfaceAppWithPlatformParams when the SurfaceView
    // attaches. Without this, libroblox never attempts EGL.
    // Signature from disasm (0x242d488): (JNIEnv*, jclass, jobject surface, jstring platformParams)
    //   rdi=env, rsi=jclass, rdx=3rd arg→r15 (surface pointer), rcx=4th arg→rbx (platform params)
    // NOTE: Calling this causes SIGSEGV inside libroblox (UPDATE-CRASH). The crash occurs
    //       after ANativeWindow_fromSurface/ANativeWindow_release are called, suggesting
    //       libroblox tries to use the surface token or platform params in a way that
    //       requires real Android framework integration. Skipping the call body; leaving
    //       the dlsym lookup as documentation of the attempted interface.
    //
    // void* surface_sym = dlsym(handle,
    //     "Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2UpdateSurfaceAppWithPlatformParams");
    // ...

    // Phase 1.20b: try SendAppEventOnAppReady — signals app is ready to render.
    // Signature from disasm (0x2c76d18): uses rcx, r8, r9 as args 3-5 (6 args total).
    // CRASH: calling this causes SIGSEGV inside libroblox. Skipping.
    //
    // void* ready_sym = dlsym(handle,
    //     "Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2SendAppEventOnAppReady");
    // ...

    // Phase 1.20c: try StartGameWithParam — starts the game with parameters.
    // Signature from disasm (0x2c771b4): uses rdx as arg 3 (jstring param).
    // CRASH: calling this causes SIGSEGV inside libroblox. Skipping.
    //
    // void* start_sym = dlsym(handle,
    //     "Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2StartGameWithParam");
    // ...

    // Phase 1.19: fire the render kickoff, which Roblox's Java Activity calls
    // after StartLuaAppDM. Without this, libroblox initializes but never
    // attempts EGL. Signature: (JNIEnv*, jclass, jlong frameTimeNanos).
    // Confirmed by disasm: rdi used as JNIEnv, rdx passed through to JNI call,
    // rcx/r8/r9 not used as parameters.
    void* sched_sym = dlsym(handle,
        "Java_com_roblox_engine_jni_NativeGLInterface_nativeScheduleOnFirstFrame");
    if (sched_sym != nullptr) {
        using ScheduleFn = void (*)(JNIEnv, jclass, jlong);
        auto fn_sched = reinterpret_cast<ScheduleFn>(sched_sym);
        const jobject receiver = ls::shim_shared_object();
        fprintf(stderr, "[driver] nativeScheduleOnFirstFrame=%p\n", (void*)fn_sched);
        fprintf(stderr, "[driver] call nativeScheduleOnFirstFrame(env=%p, receiver=%p, frameTimeNs=16666667)\n",
                static_cast<void*>(env), (void*)receiver);
        fn_sched(env, receiver, (jlong)16666667);
        fprintf(stderr, "[driver] return nativeScheduleOnFirstFrame\n");
    } else {
        fprintf(stderr, "[driver] nativeScheduleOnFirstFrame not found via dlsym\n");
    }
}

// Phase 1.16: synthetic singleton of the correct type for 0x73dc000.
// Gated by RBX_FAKE_SINGLETON=1 so the default path is unaffected.
// 0x73dc000 needs a malloc(0xa8)-sized object with a valid vtable:
//   slot2 (+0x10): returns a valid pointer (used at 2c79c7c: mov (%rdi),%rax)
//   slot21 (+0xa8): executable no-op (used at 2c79c83: call *0xa8(%rax))
struct FakeVtable {
    void* slots[64];
};

static unsigned char fake_singleton_obj[0xa8] __attribute__((aligned(16))) = {0};
static unsigned char fake_slot2_ret_obj[0x80] __attribute__((aligned(16))) = {0};
static FakeVtable fake_singleton_vtable = {};
static FakeVtable fake_slot2_ret_vtable = {};

extern "C" void* fake_slot2_stub(void*, void*) {
    return (void*)fake_slot2_ret_obj;
}
extern "C" void fake_slot21_noop(void*) { }
extern "C" void fake_slot20_noop(void*) { }

static void install_fake_singleton(void* handle) {
    void* sym = dlsym(handle, "Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent");
    if (sym == nullptr) return;
    uintptr_t base = (uintptr_t)sym - 0x1b121f0;

    // slot2 return object needs a valid vtable too (it gets dereferenced after slot2 returns)
    *(void**)fake_slot2_ret_obj = (void*)&fake_slot2_ret_vtable;
    fake_slot2_ret_vtable.slots[2] = (void*)&fake_slot2_stub;   // +0x10 (return valid ptr)
    fake_slot2_ret_vtable.slots[3] = (void*)&fake_slot20_noop;  // +0x18
    fake_slot2_ret_vtable.slots[20] = (void*)&fake_slot20_noop; // +0xa0
    fake_slot2_ret_vtable.slots[21] = (void*)&fake_slot21_noop; // +0xa8
    fake_slot2_ret_vtable.slots[40] = (void*)&fake_slot20_noop; // +0x140

    // singleton vtable: slot2 returns synthetic object; slot20/21/22/40 are defensive no-ops
    fake_singleton_vtable.slots[2] = (void*)&fake_slot2_stub;   // +0x10
    fake_singleton_vtable.slots[20] = (void*)&fake_slot20_noop; // +0xa0
    fake_singleton_vtable.slots[21] = (void*)&fake_slot21_noop; // +0xa8
    fake_singleton_vtable.slots[40] = (void*)&fake_slot20_noop; // +0x140

    *(void**)fake_singleton_obj = (void*)&fake_singleton_vtable;

    // Force EnableAppBridgeComponents flag and install the synthetic singleton
    *(volatile unsigned char*)(base + 0x708c1f0) = 1;
    *(volatile unsigned long*)(base + 0x73dc000) = (uintptr_t)fake_singleton_obj;

    fprintf(stderr, "[driver] FAKE-SINGLETON: base=%p obj=%p vtable=%p slot2=%p\n",
            (void*)base, (void*)fake_singleton_obj, (void*)&fake_singleton_vtable, (void*)&fake_slot2_stub);
}

}  // namespace

int main(int argc, char** argv) {
    // Phase 1.8b: install signal handlers BEFORE dlopen
    install_signal_handlers();

    std::string lib_path = "/usr/lib/libroblox.so";
    std::string lib_dir = "/usr/lib";
    bool drive_app_flag = false;
    bool drive_start_only = false;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--lib" && i + 1 < argc) {
            lib_path = argv[++i];
        } else if (arg == "--lib-dir" && i + 1 < argc) {
            lib_dir = argv[++i];
        } else if (arg == "--drive-app") {
            drive_app_flag = true;
        } else if (arg == "--drive-app-start") {
            drive_app_flag = true;
            drive_start_only = true;
        }
    }
    ls::init(lib_dir);

    // UNVERIFIED: Phase 1 assumption - libroblox.so sits in a flat lib dir
    //   with its DT_NEEDED entries resolvable from the same location.
    void* handle = dlopen(lib_path.c_str(), RTLD_NOW | RTLD_LOCAL);
    if (handle == nullptr) {
        const char* err = dlerror();
        fprintf(stderr, "[rbx_launcher] dlopen(%s) failed: %s\n", lib_path.c_str(), err ? err : "unknown error");
        return 10;
    }
    g_handle = handle;

    // UNVERIFIED: real libroblox.so exports JNI_OnLoad@@LIBROBLOX (versioned);
    //   bare-name dlsym resolves the default version.
    dlerror();
    void* sym = dlsym(handle, "JNI_OnLoad");
    if (sym == nullptr) {
        const char* err = dlerror();
        dlclose(handle);
        g_handle = nullptr;
        fprintf(stderr, "[rbx_launcher] dlsym(%s, JNI_OnLoad) failed: %s\n", lib_path.c_str(), err ? err : "symbol not found");
        return 2;
    }
    g_jni_on_load = reinterpret_cast<JNI_OnLoadFn>(sym);

    // Phase 1: host stand-in JavaVM + JNIEnv (real ART-backed VM path is a
    //   Phase 2/3 concern; libjnivm integration or equivalent required).
    JavaVM* vm = ls::JniState::hostJavaVM();
    JNIEnv env = ls::JniState::env();

    // Forward into the library's JNI_OnLoad entry point; the JNIEnv interface
    //   pointer travels as void*.
    jint rc = ls_launch_rbx(vm, env);

    // rc is the JNI version the loaded library reports, not a status code.
    // UNVERIFIED: JNI version negotiation contract on the Linux host.
    if (rc != JNI_VERSION_1_6) {
        fprintf(stderr, "[rbx_launcher] libroblox JNI_OnLoad returned unsupported JNI version %d\n", rc);
        return 3;
    }

    // Phase 1.16: install synthetic singleton of the correct type for 0x73dc000.
    // Gated by RBX_FAKE_SINGLETON=1 so the default path is unchanged.
    if (drive_app_flag && getenv("RBX_FAKE_SINGLETON")) {
        install_fake_singleton(handle);
    }

    // Phase 1.10: optionally drive the Android Activity lifecycle entry points.
    // Kept behind a flag so the default launcher/smoke path is unchanged.
    if (drive_app_flag) {
        drive_app(handle, env, !drive_start_only);
    }

    // Phase 1: entry point accepted; the library continues its own init flow.
    return 0;
}