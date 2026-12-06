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
#include <cstring>
#include <cstdlib>
#include <execinfo.h>
#include <signal.h>
#include <unistd.h>
#include <fcntl.h>
#include <pthread.h>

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

// Phase 1.24b: diagnostic tracer. Installed AFTER the 1.8b handler so it is the
// active outermost handler: every crash is logged (address + backtrace) before
// signal_handler resets to SIG_DFL and re-raises. Without this we were blind to
// masked crashes.
struct sigaction g_prev_segv;
struct sigaction g_prev_abrt;
struct sigaction g_prev_bus;

void trace_signal(int sig, siginfo_t* info, void* ctx) {
    void* bt[16];
    int n = backtrace(bt, 16);
    fprintf(stderr, "[trace] SIG%d addr=%p\n", sig, info != nullptr ? info->si_addr : nullptr);
    for (int i = 0; i < n; ++i) {
        Dl_info dl;
        if (dladdr(bt[i], &dl) && dl.dli_fname != nullptr) {
            uintptr_t offset = (uintptr_t)bt[i] - (uintptr_t)dl.dli_fbase;
            fprintf(stderr, "[trace]   frame %2d: %s+%#lx\n", i, dl.dli_fname,
                    (unsigned long)offset);
        }
    }
    // Chain to the previous handler (the existing 1.8b one, or default).
    const struct sigaction* prev =
        (sig == SIGSEGV) ? &g_prev_segv :
        (sig == SIGABRT) ? &g_prev_abrt : &g_prev_bus;
    if ((prev->sa_flags & SA_SIGINFO) != 0 && prev->sa_sigaction != nullptr) {
        prev->sa_sigaction(sig, info, ctx);
    } else if (prev->sa_handler == SIG_DFL || prev->sa_handler == SIG_IGN ||
               prev->sa_handler == nullptr) {
        signal(sig, prev->sa_handler == nullptr ? SIG_DFL : prev->sa_handler);
        raise(sig);
    } else {
        prev->sa_handler(sig);
    }
}

void install_signal_tracer() {
    struct sigaction sa = {};
    sa.sa_sigaction = trace_signal;
    sa.sa_flags = SA_SIGINFO | SA_RESTART;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGSEGV, &sa, &g_prev_segv);
    sigaction(SIGABRT, &sa, &g_prev_abrt);
    sigaction(SIGBUS,  &sa, &g_prev_bus);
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

void drive_steps(void* handle, JNIEnv env, const DriverStep* steps, size_t count,
                 jobject v2_init_arg1 = nullptr, jobject v2_start_arg1 = nullptr) {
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
        // Phase 1.25 Step 2: substitute a non-null jobject for V2InitWithParams.
        // Its disasm (0x20ec0c0) passes arg1 (rdx) straight to GetObjectClass
        // (slot 0xf8 = 31); GetObjectClass(nullptr) returns nullptr in our shim.
        jobject arg1 = nullptr;
        if (v2_init_arg1 != nullptr &&
            std::strcmp(step.label, "nativeAppBridgeV2InitWithParams") == 0) {
            arg1 = v2_init_arg1;
        }
        // Phase 1.32 STEP 2: optionally pass a non-null params object to
        // StartAppWithParams. Its entry (0x23ce6be) moves arg1 (rdx) to r14 and
        // calls GetObjectClass(env, arg1) via slot 0xf8; with nullptr our shim
        // returns nullptr. Opt-in only (RBX_1_32_NONNULL); default unchanged.
        if (v2_start_arg1 != nullptr &&
            std::strcmp(step.label, "nativeAppBridgeV2StartAppWithParams") == 0) {
            arg1 = v2_start_arg1;
        }
        fprintf(stderr, "[1.10] driver: call %s(env=%p, receiver=%p, arg1=%p)\n", step.label,
                static_cast<void*>(env), receiver, (void*)arg1);
        auto fn = reinterpret_cast<AppBridgeFn>(sym);
        // Extra arguments are ABI-harmless; JNI integer/object parameters use
        // the integer registers, and the unused slots are never read.
        fn(env, receiver, arg1, nullptr, nullptr, nullptr, nullptr, nullptr);
        fprintf(stderr, "[1.10] driver: return %s\n", step.label);
    }
}

// Phase 1.26 STEP 3-B / STEP 4: real-ALooper bootstrap + pump.
//
// 3-A (calling GameActivity_initializeNativeCode) was rejected in the STEP 1
// audit. Evidence: the exported entry 0x2bfdd50 is a thunk that preserves six
// argument registers (rdi..r9) before tail-jumping to 0x2bfdda0, while the only
// matching native-method descriptor in .rodata is
//   "initializeNativeCode" / "(JLcom/google/androidgamesdk/gametextinput/State;)V"
// i.e. four C arguments. The body also requires ALooper_forThread() != NULL at
// 0x2bfde9b and passes a jobject to AAssetManager_fromJava (0x2bfe1ac). We do
// not have a defensible 6-arg contract, so we bootstrap a host looper directly
// (the prompt's 3-B path) instead of guessing.
namespace {

struct LooperApi {
    void* (*prepare)(int) = nullptr;
    void* (*for_thread)() = nullptr;
    int (*add_fd)(void*, int, int, int, void*, void*) = nullptr;
    int (*remove_fd)(void*, int) = nullptr;
    int (*poll_once)(int, int*, int*, void**) = nullptr;
    void (*wake)(void*) = nullptr;
};

LooperApi g_looper_api;
void* g_looper = nullptr;
int g_looper_read_fd = -1;
int g_looper_write_fd = -1;
pthread_t g_pump_tid;
bool g_pump_started = false;
volatile bool g_pump_running = false;
volatile int g_pump_iters = 0;
volatile int g_pump_events = 0;
volatile int g_pump_dispatches = 0;

void* resolve_looper_symbol(void* handle, const char* name) {
    void* sym = dlsym(handle, name);
    if (sym != nullptr) {
        return sym;
    }
    void* android = dlopen("libandroid.so", RTLD_NOW | RTLD_GLOBAL);
    if (android != nullptr) {
        sym = dlsym(android, name);
        if (sym != nullptr) {
            return sym;
        }
    }
    return dlsym(RTLD_DEFAULT, name);
}

bool resolve_looper_api(void* handle) {
    g_looper_api.prepare = reinterpret_cast<decltype(g_looper_api.prepare)>(
        resolve_looper_symbol(handle, "ALooper_prepare"));
    g_looper_api.for_thread = reinterpret_cast<decltype(g_looper_api.for_thread)>(
        resolve_looper_symbol(handle, "ALooper_forThread"));
    g_looper_api.add_fd = reinterpret_cast<decltype(g_looper_api.add_fd)>(
        resolve_looper_symbol(handle, "ALooper_addFd"));
    g_looper_api.remove_fd = reinterpret_cast<decltype(g_looper_api.remove_fd)>(
        resolve_looper_symbol(handle, "ALooper_removeFd"));
    g_looper_api.poll_once = reinterpret_cast<decltype(g_looper_api.poll_once)>(
        resolve_looper_symbol(handle, "ALooper_pollOnce"));
    g_looper_api.wake = reinterpret_cast<decltype(g_looper_api.wake)>(
        resolve_looper_symbol(handle, "ALooper_wake"));
    return g_looper_api.prepare != nullptr && g_looper_api.for_thread != nullptr &&
           g_looper_api.add_fd != nullptr && g_looper_api.poll_once != nullptr;
}

// Phase 1.26 STEP 3-B: create a real looper on the driver thread and register a
// wake pipe. The GameActivity bootstrap registers its own pipe with a callback
// at 0x2c021e0; that callback dereferences state+0x120 (fd), state+0xc8 (mutex)
// and state+0x20 (buffer), so fabricating a state struct for it would fault.
// We therefore register a callback-less fd (data=NULL), which is safe and still
// exercises prepare/forThread/addFd/pollOnce end to end.
void looper_bootstrap(void* handle) {
    if (!resolve_looper_api(handle)) {
        fprintf(stderr,
                "[driver] 1.26 STEP3-B looper API unavailable (prepare=%p addFd=%p pollOnce=%p)\n",
                (void*)g_looper_api.prepare, (void*)g_looper_api.add_fd,
                (void*)g_looper_api.poll_once);
        return;
    }
    g_looper = g_looper_api.prepare(1);
    if (g_looper == nullptr) {
        fprintf(stderr, "[driver] 1.26 STEP3-B ALooper_prepare(1) returned NULL\n");
        return;
    }
    int p[2] = {-1, -1};
    if (pipe(p) != 0) {
        fprintf(stderr, "[driver] 1.26 STEP3-B pipe() failed\n");
        return;
    }
    g_looper_read_fd = p[0];
    g_looper_write_fd = p[1];
    fcntl(g_looper_read_fd, F_SETFD, FD_CLOEXEC);
    fcntl(g_looper_write_fd, F_SETFD, FD_CLOEXEC);
    // ALOOPER_EVENT_INPUT == 1; ident==1; callback==NULL; data==NULL.
    int add = g_looper_api.add_fd(g_looper, g_looper_read_fd, 1, 1, nullptr, nullptr);
    void* ft = g_looper_api.for_thread();
    fprintf(stderr,
            "[driver] 1.26 STEP3-B looper=%p readfd=%d writefd=%d addFd=%d forThread=%p\n",
            g_looper, g_looper_read_fd, g_looper_write_fd, add, ft);
}

void* looper_pump_thread(void*) {
    fprintf(stderr, "[pump] started\n");
    int iters = 0;
    int events = 0;
    int dispatches = 0;
    while (g_pump_running) {
        int fd = 0;
        int ev = 0;
        void* data = nullptr;
        int r = g_looper_api.poll_once(100, &fd, &ev, &data);
        ++iters;
        if (r >= 0) {
            ++events;
            if (data != nullptr) {
                // Replicates the pump at 0x2ca2d9d: call *0x10(outData).
                void** words = static_cast<void**>(data);
                auto cb = reinterpret_cast<void (*)(void*)>(words[2]);
                if (cb != nullptr) {
                    fprintf(stderr, "[pump] dispatch cb=%p data=%p\n", (void*)cb, data);
                    cb(data);
                    ++dispatches;
                }
            }
        }
    }
    g_pump_iters = iters;
    g_pump_events = events;
    g_pump_dispatches = dispatches;
    fprintf(stderr, "[pump] exiting iters=%d events=%d dispatches=%d\n", iters,
            events, dispatches);
    return nullptr;
}

void looper_pump_start() {
    if (g_looper == nullptr || g_looper_api.poll_once == nullptr) {
        return;
    }
    g_pump_running = true;
    g_pump_started =
        (pthread_create(&g_pump_tid, nullptr, looper_pump_thread, nullptr) == 0);
    fprintf(stderr, "[driver] 1.26 STEP4 pump spawned=%d\n", (int)g_pump_started);
}

void looper_pump_stop() {
    if (!g_pump_started) {
        return;
    }
    g_pump_running = false;
    pthread_join(g_pump_tid, nullptr);
    g_pump_started = false;
    fprintf(stderr,
            "[driver] 1.26 STEP4 pump joined iters=%d events=%d dispatches=%d\n",
            g_pump_iters, g_pump_events, g_pump_dispatches);
}

}  // namespace

void drive_app(void* handle, JNIEnv env, bool full_chain) {
    // Phase 1.26 STEP 3-B: prepare a real looper before any lifecycle call so
    // that any libroblox ALooper_forThread() lookup during the chain finds one.
    looper_bootstrap(handle);

    // Phase 1.27 STEP 2: force the two globals that the 1.26 audit identified
    // as gating the nativeScheduleOnFirstFrame storage path. 1.27 recon shows
    // they are checked inside 0x6a558ae (a shared_ptr-style assign), not an
    // enqueue/condvar routine, but this experiment is still the prompt's Path A
    // control. Gated by RBX_1_27_FLAGS=1 so normal runs are unaffected.
    if (const char* flags = getenv("RBX_1_27_FLAGS")) {
        if (flags[0] == '1') {
            void* sym = dlsym(
                handle,
                "Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent");
            uintptr_t base = (sym != nullptr) ? (uintptr_t)sym - 0x1b121f0 : 0;
            if (base != 0) {
                *(volatile unsigned char*)(base + 0x7739e88) = 1;
                *(volatile unsigned char*)(base + 0x70aceb8) = 1;
                fprintf(stderr,
                        "[driver] 1.27 STEP2 forced flags: 0x7739e88=%u 0x70aceb8=%u\n",
                        (unsigned)*(volatile unsigned char*)(base + 0x7739e88),
                        (unsigned)*(volatile unsigned char*)(base + 0x70aceb8));
            }
        }
    }

    if (full_chain) {
        // Phase 1.25 Step 2: pass a real (non-null) jobject to
        // V2InitWithParams. The 1.17+ chain passed nullptr for every arg, so
        // GetObjectClass(nullptr) returned nullptr. Build string tokens through
        // our JNI table (slot 167 = NewStringUTF) and use one as arg1.
        // Disasm 0x20ec0c0: arg1 (rdx) is passed straight to GetObjectClass
        // (slot 0xf8 = 31); only arg1 is consumed, not separate string fields.
        using NewStringUTFN = jstring (*)(JNIEnv, const char*);
        auto new_utf = reinterpret_cast<NewStringUTFN>(env->functions->slots[167]);
        jstring device_model = new_utf ? new_utf(env, "Linux-Android-Emulator") : nullptr;
        jstring platform_name = new_utf ? new_utf(env, "Android") : nullptr;
        jstring app_version = new_utf ? new_utf(env, "2.748.1527") : nullptr;
        fprintf(stderr,
                "[driver] V2InitWithParams non-null arg1: deviceModel=%p platform=%p version=%p\n",
                (void*)device_model, (void*)platform_name, (void*)app_version);
        // Phase 1.32 STEP 2: opt-in non-null params object for
        // StartAppWithParams. Case A: a distinct non-null object token; the
        // shim's GetObjectClass returns a synthetic class for any non-null
        // object token, so no real Java class is required.
        jobject start_params = nullptr;
        if (std::getenv("RBX_1_32_NONNULL") != nullptr) {
            start_params = reinterpret_cast<jobject>(static_cast<uintptr_t>(0x73000010u));
            fprintf(stderr, "[driver] 1.32 StartAppWithParams non-null params=%p\n",
                    static_cast<void*>(start_params));
        }
        drive_steps(handle, env, kFullStartupSteps,
                    sizeof(kFullStartupSteps) / sizeof(kFullStartupSteps[0]),
                    device_model, start_params);
    } else {
        drive_steps(handle, env, kStartOnlySteps,
                    sizeof(kStartOnlySteps) / sizeof(kStartOnlySteps[0]));
    }

    // Phase 1.24 Step 1: natural Android lifecycle sequence.
    // Builder Q3 recommendation: try UpdateSurfaceApp BEFORE UpdateSurfaceGame.
    // All calls go through libroblox's Activity callback chain in real Android.
    // Sequence: UpdateSurfaceApp → UpdateSurfaceGame → StartGameWithParam
    // → ResumeGameWithPlatformParams → SendAppEventOnGameLoaded → SendAppEventOnAppReady → ScheduleOnFirstFrame.
    // Signatures confirmed by disasm:

    // Step 0: UpdateSurfaceAppWithPlatformParams (JNIEnv*, jclass, jobject surface, jstring platformParams)
    void* app_sym = dlsym(handle,
        "Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2UpdateSurfaceAppWithPlatformParams");
    if (app_sym != nullptr) {
        using UpdateAppFn = int (*)(JNIEnv, jclass, jobject, jstring);
        auto fn_app = reinterpret_cast<UpdateAppFn>(app_sym);
        const jobject receiver = ls::shim_shared_object();
        jobject fake_surface = (jobject)0x75000000ULL;
        jstring fake_params = nullptr;
        fprintf(stderr, "[driver] nativeAppBridgeV2UpdateSurfaceAppWithPlatformParams=%p\n",
                (void*)fn_app);
        fprintf(stderr, "[driver] call UpdateSurfaceApp(env=%p, receiver=%p, surface=%p, params=%p)\n",
                static_cast<void*>(env), (void*)receiver, (void*)fake_surface, (void*)fake_params);
        int rv = fn_app(env, (jclass)receiver, fake_surface, fake_params);
        fprintf(stderr, "[driver] return UpdateSurfaceApp rv=%d\n", rv);
    } else {
        fprintf(stderr, "[driver] nativeAppBridgeV2UpdateSurfaceAppWithPlatformParams not found via dlsym\n");
    }

    // Step 1: UpdateSurfaceGameWithPlatformParams (JNIEnv*, jclass, jobject surface, jobject platformParams, jobject extra)
    void* game_sym = dlsym(handle,
        "Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2UpdateSurfaceGameWithPlatformParams");
    if (game_sym != nullptr) {
        using UpdateGameFn = int (*)(JNIEnv, jclass, jobject, jobject, jobject);
        auto fn_game = reinterpret_cast<UpdateGameFn>(game_sym);
        const jobject receiver = ls::shim_shared_object();
        jobject fake_surface = (jobject)0x75000000ULL;
        jobject fake_params = (jobject)0x76010008ULL;
        jobject fake_extra = (jobject)0x76010000ULL;
        fprintf(stderr, "[driver] nativeAppBridgeV2UpdateSurfaceGameWithPlatformParams=%p\n",
                (void*)fn_game);
        fprintf(stderr, "[driver] call UpdateSurfaceGame(env=%p, receiver=%p, surface=%p, params=%p, extra=%p)\n",
                static_cast<void*>(env), (void*)receiver, (void*)fake_surface, (void*)fake_params, (void*)fake_extra);
        int rv = fn_game(env, (jclass)receiver, fake_surface, fake_params, fake_extra);
        fprintf(stderr, "[driver] return UpdateSurfaceGame rv=%d\n", rv);
    } else {
        fprintf(stderr, "[driver] nativeAppBridgeV2UpdateSurfaceGameWithPlatformParams not found via dlsym\n");
    }

    // Step 2: StartGameWithParam (JNIEnv*, jclass, jobject param)
    void* start_sym = dlsym(handle,
        "Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2StartGameWithParam");
    if (start_sym != nullptr) {
        using StartGameFn = int (*)(JNIEnv, jclass, jobject);
        auto fn_start = reinterpret_cast<StartGameFn>(start_sym);
        const jobject receiver = ls::shim_shared_object();
        jobject fake_param = nullptr;
        fprintf(stderr, "[driver] nativeAppBridgeV2StartGameWithParam=%p\n",
                (void*)fn_start);
        fprintf(stderr, "[driver] call StartGameWithParam(env=%p, receiver=%p, param=%p)\n",
                static_cast<void*>(env), (void*)receiver, (void*)fake_param);
        int rv = fn_start(env, (jclass)receiver, fake_param);
        fprintf(stderr, "[driver] return StartGameWithParam rv=%d\n", rv);
    } else {
        fprintf(stderr, "[driver] nativeAppBridgeV2StartGameWithParam not found via dlsym\n");
    }

    // Step 3: ResumeGameWithPlatformParams (JNIEnv*, jclass, jobject surface, jobject platformParams, jobject extra)
    void* resume_sym = dlsym(handle,
        "Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2ResumeGameWithPlatformParams");
    if (resume_sym != nullptr) {
        using ResumeGameFn = int (*)(JNIEnv, jclass, jobject, jobject, jobject);
        auto fn_resume = reinterpret_cast<ResumeGameFn>(resume_sym);
        const jobject receiver = ls::shim_shared_object();
        jobject fake_surface = (jobject)0x75000000ULL;
        jobject fake_params = (jobject)0x76010008ULL;
        jobject fake_extra = (jobject)0x76010000ULL;
        fprintf(stderr, "[driver] nativeAppBridgeV2ResumeGameWithPlatformParams=%p\n",
                (void*)fn_resume);
        fprintf(stderr, "[driver] call ResumeGameWithPlatformParams(env=%p, receiver=%p, surface=%p, params=%p, extra=%p)\n",
                static_cast<void*>(env), (void*)receiver, (void*)fake_surface, (void*)fake_params, (void*)fake_extra);
        int rv = fn_resume(env, (jclass)receiver, fake_surface, fake_params, fake_extra);
        fprintf(stderr, "[driver] return ResumeGameWithPlatformParams rv=%d\n", rv);
    } else {
        fprintf(stderr, "[driver] nativeAppBridgeV2ResumeGameWithPlatformParams not found via dlsym\n");
    }

    // Step 4: SendAppEventOnGameLoaded (JNIEnv*, jclass, jobject arg1, jobject arg2, jobject arg3)
    void* loaded_sym = dlsym(handle,
        "Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2SendAppEventOnGameLoaded");
    if (loaded_sym != nullptr) {
        using LoadedFn = int (*)(JNIEnv, jclass, jobject, jobject, jobject);
        auto fn_loaded = reinterpret_cast<LoadedFn>(loaded_sym);
        const jobject receiver = ls::shim_shared_object();
        jobject fake_arg1 = nullptr;
        jobject fake_arg2 = nullptr;
        jobject fake_arg3 = nullptr;
        fprintf(stderr, "[driver] nativeAppBridgeV2SendAppEventOnGameLoaded=%p\n",
                (void*)fn_loaded);
        fprintf(stderr, "[driver] call SendAppEventOnGameLoaded(env=%p, receiver=%p, arg1=%p, arg2=%p, arg3=%p)\n",
                static_cast<void*>(env), (void*)receiver, (void*)fake_arg1, (void*)fake_arg2, (void*)fake_arg3);
        int rv = fn_loaded(env, (jclass)receiver, fake_arg1, fake_arg2, fake_arg3);
        fprintf(stderr, "[driver] return SendAppEventOnGameLoaded rv=%d\n", rv);
    } else {
        fprintf(stderr, "[driver] nativeAppBridgeV2SendAppEventOnGameLoaded not found via dlsym\n");
    }

    // Step 5: SendAppEventOnAppReady (JNIEnv*, jclass, jobject arg1, jobject arg2, jobject arg3, jobject arg4)
    void* ready_sym = dlsym(handle,
        "Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2SendAppEventOnAppReady");
    if (ready_sym != nullptr) {
        using ReadyFn = int (*)(JNIEnv, jclass, jobject, jobject, jobject, jobject);
        auto fn_ready = reinterpret_cast<ReadyFn>(ready_sym);
        const jobject receiver = ls::shim_shared_object();
        jobject fake_arg1 = nullptr;
        jobject fake_arg2 = nullptr;
        jobject fake_arg3 = nullptr;
        jobject fake_arg4 = nullptr;
        fprintf(stderr, "[driver] nativeAppBridgeV2SendAppEventOnAppReady=%p\n",
                (void*)fn_ready);
        fprintf(stderr, "[driver] call SendAppEventOnAppReady(env=%p, receiver=%p, arg1=%p, arg2=%p, arg3=%p, arg4=%p)\n",
                static_cast<void*>(env), (void*)receiver, (void*)fake_arg1, (void*)fake_arg2, (void*)fake_arg3, (void*)fake_arg4);
        int rv = fn_ready(env, (jclass)receiver, fake_arg1, fake_arg2, fake_arg3, fake_arg4);
        fprintf(stderr, "[driver] return SendAppEventOnAppReady rv=%d\n", rv);
    } else {
        fprintf(stderr, "[driver] nativeAppBridgeV2SendAppEventOnAppReady not found via dlsym\n");
    }

    // Phase 1.25 Step 1: the two "ready to render" calls never tested before.
    // Both are argument-less thunks (JNI env/jclass are unused):
    //   SignalGameStreamingResolutionReady @0x2c82005:
    //     mov $0x4,%edi; call 20e7782; mov %rax,%rdi; jmp 5e116d0
    //   TriggerAppConfigurationChanged @0x2c8d3c8:
    //     lea 0x72449b8,%rdi; jmp 216ebdc
    void* signal_sym = dlsym(handle,
        "Java_com_roblox_engine_jni_NativeInputInterface_nativeSignalGameStreamingResolutionReady");
    if (signal_sym != nullptr) {
        using SignalFn = void (*)(JNIEnv, jclass);
        auto fn_signal = reinterpret_cast<SignalFn>(signal_sym);
        const jobject receiver = ls::shim_shared_object();
        fprintf(stderr, "[driver] call SignalGameStreamingResolutionReady(fn=%p)\n", signal_sym);
        fn_signal(env, (jclass)receiver);
        fprintf(stderr, "[driver] return SignalGameStreamingResolutionReady\n");
    } else {
        fprintf(stderr, "[driver] SignalGameStreamingResolutionReady not found via dlsym\n");
    }

    void* config_sym = dlsym(handle,
        "Java_com_roblox_engine_jni_dev_DevBranchAndCommitInterface_nativeTriggerAppConfigurationChanged");
    if (config_sym != nullptr) {
        using ConfigFn = void (*)(JNIEnv, jclass);
        auto fn_config = reinterpret_cast<ConfigFn>(config_sym);
        const jobject receiver = ls::shim_shared_object();
        fprintf(stderr, "[driver] call TriggerAppConfigurationChanged(fn=%p)\n", config_sym);
        fn_config(env, (jclass)receiver);
        fprintf(stderr, "[driver] return TriggerAppConfigurationChanged\n");
    } else {
        fprintf(stderr, "[driver] TriggerAppConfigurationChanged not found via dlsym\n");
    }

    // Step 6: ScheduleOnFirstFrame (JNIEnv*, jclass, jlong frameTimeNanos)
    void* sched_sym = dlsym(handle,
        "Java_com_roblox_engine_jni_NativeGLInterface_nativeScheduleOnFirstFrame");
    if (sched_sym != nullptr) {
        using ScheduleFn = void (*)(JNIEnv, jclass, jlong);
        auto fn_sched = reinterpret_cast<ScheduleFn>(sched_sym);
        const jobject receiver = ls::shim_shared_object();
        // Frame-loop hypothesis: real Android calls this every ~16ms via Choreographer.
        // Test 10 ticks to see if EGL setup happens on the Nth frame.
        fprintf(stderr, "[driver] starting 10-tick frame loop\n");
        for (int i = 0; i < 10; i++) {
            jlong frameTimeNs = (jlong)(16666667LL * (i + 1));
            fprintf(stderr, "[driver] tick %d frameTimeNs=%lld\n", i + 1, (long long)frameTimeNs);
            fn_sched(env, receiver, frameTimeNs);
            usleep(16000);  // ~16ms, simulates Choreographer interval
        }
        fprintf(stderr, "[driver] frame loop complete\n");
    } else {
        fprintf(stderr, "[driver] nativeScheduleOnFirstFrame not found via dlsym\n");
    }

    // Phase 1.27 STEP 3: direct invocation of the scheduler task's run wrapper.
    // Recon shows 0x2c7ce04 is NOT a render entry; it is a JNI bridge:
    //   1fa907a(&scope)            -> acquire JNIEnv (GetEnv/AttachCurrentThread)
    //   env->NewLocalRef(+0x28)    -> materialise the weak-global frame object
    //   env->GetObjectClass(obj)
    //   env->GetMethodID(clazz, "run", "()V")
    //   CallVoidMethod(env, obj, mid)
    // There is no scheduler context to construct: 1fa907a returns a JNIEnv
    // scope, and the JavaVM slot is 0x7739f60. Gated by RBX_1_27_DIRECT=1.
    if (const char* direct = getenv("RBX_1_27_DIRECT")) {
        if (direct[0] == '1') {
            void* sym = dlsym(
                handle,
                "Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent");
            uintptr_t base = (sym != nullptr) ? (uintptr_t)sym - 0x1b121f0 : 0;
            fprintf(stderr, "[driver] 1.27 STEP3 base=0x%lx\n",
                    (unsigned long)base);
            if (base != 0) {
                void** vm_slot = reinterpret_cast<void**>(base + 0x7739f60);
                fprintf(stderr,
                        "[driver] 1.27 STEP3 JavaVM slot @0x7739f60 = %p\n",
                        *vm_slot);
                if (*vm_slot == nullptr) {
                    *vm_slot = ls::JniState::hostJavaVM();
                    fprintf(stderr,
                            "[driver] 1.27 STEP3 installed hostJavaVM=%p\n",
                            *vm_slot);
                }
                using NewWeakFn = jweak (*)(JNIEnv, jobject);
                auto new_weak =
                    reinterpret_cast<NewWeakFn>(env->functions->slots[226]);
                jweak tok =
                    new_weak ? new_weak(env, ls::shim_shared_object()) : nullptr;
                fprintf(stderr, "[driver] 1.27 STEP3 weak token=%p\n",
                        (void*)tok);
                // Layout from 1.26 audit: header +0x0, run +0x8, zeros +0x10,
                // flags +0x18, refcount +0x20, payload/weak +0x28.
                struct FakeTask {
                    uint64_t header;
                    void* run;
                    uint64_t z10;
                    uint64_t flags18;
                    uint64_t refcount20;
                    uint64_t payload28;
                } task = {};
                task.header = 0x00000000100000000ULL;
                task.run = (void*)(base + 0x2c7ce04);
                task.refcount20 = 1;
                task.payload28 = (uint64_t)(uintptr_t)tok;
                fprintf(stderr,
                        "[driver] 1.27 STEP3 built fake task=%p run=%p payload=%p\n",
                        (void*)&task, task.run, (void*)(uintptr_t)task.payload28);
                using RunFn = void (*)(void*);
                auto run_fn = reinterpret_cast<RunFn>(task.run);
                fprintf(stderr, "[driver] 1.27 STEP3 calling run directly\n");
                run_fn(&task);
                fprintf(stderr, "[driver] 1.27 STEP3 run returned\n");
            }
        }
    }

    // Phase 1.28 STEP 2: invoke the internal EGL render-device constructor
    // directly, bypassing the Java chain. Recon finds every EGL call (104
    // sites, 16 imports) inside the internal render module:
    //   0x338ca54(window, arg2) -> operator new(0x50)
    //                            -> 0x338caa8(this, window, arg2)
    //   0x338caa8: eglGetDisplay -> eglInitialize -> eglChooseConfig ->
    //              eglCreateContext -> eglMakeCurrent -> eglGetProcAddress x68
    // No enclosing function is dlsym-able (all are internal) and no pthread
    // start routine reaches them, so this is the prompt's Path B: invoke by
    // vaddr. arg2 == 0 selects the windowed path, which only needs an
    // ANativeWindow* that the libandroid stubs accept opaquely. Gated by
    // RBX_1_28_DIRECT=1 so the default path is unchanged.
    if (const char* direct28 = getenv("RBX_1_28_DIRECT")) {
        if (direct28[0] == '1') {
            void* sym = dlsym(
                handle,
                "Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent");
            uintptr_t base = (sym != nullptr) ? (uintptr_t)sym - 0x1b121f0 : 0;
            fprintf(stderr, "[driver] 1.28 STEP2 base=0x%lx\n",
                    (unsigned long)base);
            if (base != 0) {
                // Opaque, writable stand-in for ANativeWindow. The libandroid
                // stubs only log/return; getWidth/getHeight write through the
                // second (ABI-mismatched) argument, which is this buffer.
                static unsigned char fake_window[0x100] = {};
                using EglDeviceCtor = void* (*)(void*, void*);
                auto ctor = reinterpret_cast<EglDeviceCtor>(base + 0x338ca54);
                fprintf(stderr,
                        "[driver] 1.28 STEP2 invoking EGL device ctor=%p window=%p arg2=0\n",
                        (void*)ctor, (void*)fake_window);
                void* device = ctor(fake_window, (void*)0);
                fprintf(stderr,
                        "[driver] 1.28 STEP2 EGL device ctor returned %p\n",
                        device);

                // Phase 1.29 STEP 4: drive the device. Its vtable is a surface
                // manager (slot +0x18 = eglSwapBuffers(display, surface)); the
                // scene renderer itself lives elsewhere. So: confirm the real
                // context is current, issue a real GL clear on the live pbuffer,
                // then call the device's own present/swap entry. Gated by
                // RBX_1_29_DRIVE=1.
                if (const char* drive29 = getenv("RBX_1_29_DRIVE")) {
                    if (drive29[0] == '1' && device != nullptr) {
                        using EglGetCurrentContextFn = void* (*)(void);
                        using GlClearColorFn = void (*)(float, float, float, float);
                        using GlClearFn = void (*)(unsigned int);
                        using GlGetErrorFn = unsigned int (*)(void);
                        using EglSwapBuffersFn = unsigned int (*)(void*);

                        void* eglsys = dlopen("libEGL.so.1", RTLD_LAZY | RTLD_LOCAL);
                        void* glsys = dlopen("libGLESv2.so.2", RTLD_LAZY | RTLD_LOCAL);
                        auto eglGetCurrentContext =
                            eglsys ? (EglGetCurrentContextFn)dlsym(
                                         eglsys, "eglGetCurrentContext")
                                   : nullptr;
                        auto glClearColor =
                            glsys ? (GlClearColorFn)dlsym(glsys, "glClearColor")
                                  : nullptr;
                        auto glClear =
                            glsys ? (GlClearFn)dlsym(glsys, "glClear") : nullptr;
                        auto glGetError =
                            glsys ? (GlGetErrorFn)dlsym(glsys, "glGetError")
                                  : nullptr;

                        void* cur = eglGetCurrentContext ? eglGetCurrentContext()
                                                         : nullptr;
                        void** vt = *reinterpret_cast<void***>(device);
                        auto present = (vt != nullptr)
                                           ? reinterpret_cast<EglSwapBuffersFn>(vt[3])
                                           : nullptr;
                        fprintf(stderr,
                                "[driver] 1.29 STEP4 device=%p vptr=%p cur_ctx=%p present=%p\n",
                                device, (void*)vt, cur, (void*)present);
                        if (glClearColor && glClear) {
                            // Phase 1.30: with the Wayland window the same clear
                            // lands in a visible toplevel, so use an obvious
                            // colour for eyeball confirmation.
                            const char* wl30 = getenv("RBX_1_30_WAYLAND");
                            const bool visible30 =
                                wl30 && wl30[0] == '1';
                            if (visible30)
                                glClearColor(0.05f, 0.85f, 0.35f, 1.0f);
                            else
                                glClearColor(0.10f, 0.20f, 0.30f, 1.0f);
                            glClear(0x00004000u);  // GL_COLOR_BUFFER_BIT
                            fprintf(stderr,
                                    "[driver] 1.30 STEP4 glClear visible=%d ok glerr=0x%x\n",
                                    visible30 ? 1 : 0,
                                    glGetError ? glGetError() : 0u);
                        }
                        if (present) {
                            // Present the display/surface pair the ctor stored
                            // on the device, three frames.
                            for (int frame = 0; frame < 3; ++frame) {
                                unsigned int r = present(device);
                                fprintf(stderr,
                                        "[driver] 1.29 STEP4 present frame=%d -> %u glerr=0x%x\n",
                                        frame, r,
                                        glGetError ? glGetError() : 0u);
                            }
                        }
                    }
                }
            }
        }
    }

    // Phase 1.26 STEP 4: run the looper pump for 5s after the frame loop and
    // count dispatched fds. A dispatch requires libroblox to write to a fd it
    // registered on this looper; with 3-B nothing is registered by libroblox,
    // so this number is the direct measurement of that gap.
    looper_pump_start();
    if (g_pump_started) {
        for (int i = 0; i < 50; ++i) {
            usleep(100000);
        }
        looper_pump_stop();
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
    // Fill ALL 64 slots to prevent NULL dereference when libroblox calls any slot
    for (int i = 0; i < 64; ++i) {
        fake_slot2_ret_vtable.slots[i] = (void*)&fake_slot20_noop;
    }
    fake_slot2_ret_vtable.slots[2] = (void*)&fake_slot2_stub;   // +0x10 (return valid ptr)

    // singleton vtable: fill ALL slots with no-ops, then override specific ones
    for (int i = 0; i < 64; ++i) {
        fake_singleton_vtable.slots[i] = (void*)&fake_slot20_noop;
    }
    fake_singleton_vtable.slots[2] = (void*)&fake_slot2_stub;   // +0x10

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
    // Phase 1.24b: install the tracer after the 1.8b handler so it becomes the
    // active outermost handler and chains into the 1.8b handler. (Installing it
    // first would let install_signal_handlers overwrite it, so no trace would
    // ever be emitted.)
    install_signal_tracer();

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