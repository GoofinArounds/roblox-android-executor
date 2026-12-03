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

int main(int argc, char** argv) {
    // Phase 1.8b: install signal handlers BEFORE dlopen
    install_signal_handlers();

    std::string lib_path = "/usr/lib/libroblox.so";
    std::string lib_dir = "/usr/lib";
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--lib" && i + 1 < argc) {
            lib_path = argv[++i];
        } else if (arg == "--lib-dir" && i + 1 < argc) {
            lib_dir = argv[++i];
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

    // Phase 1: entry point accepted; the library continues its own init flow.
    return 0;
}