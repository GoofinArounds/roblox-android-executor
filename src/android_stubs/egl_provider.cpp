// Phase 1.6 - headless libEGL.so provider.
// Phase 1.29 - optional forwarder to the real system EGL/GLES.
//
// Default behaviour (no RBX_1_29_FORWARD_EGL=1) is byte-for-byte the headless
// stub that the 1.6 tests assert: a sentinel display, EGL 1.4, one config, and
// EGL_TRUE for the setup calls. That keeps `ctest` and the default launcher on
// the same path as 1.28.
//
// With RBX_1_29_FORWARD_EGL=1 every export forwards to the system
// libEGL.so.1 / libGLESv2.so.2. Window-surface requests carrying a fake
// ANativeWindow (or RBX_1_29_PBUFFER=1) are served as pbuffer surfaces, because
// libroblox's render-device ctor passes a synthetic window pointer. The config
// request is rewritten to include EGL_PBUFFER_BIT so the chosen config can back
// that pbuffer.
//
// The exported set stays exactly the 17 egl* UND symbols requested by
// libroblox.so (see recon/egl_und.txt); the DSO filename stays libEGL.so.
#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include <EGL/egl.h>

namespace {

// Distinct sentinel objects so different handles never alias by accident.
char g_display_sentinel;
char g_config_sentinel;
char g_context_sentinel;
char g_surface_sentinel;

EGLDisplay display_sentinel() { return static_cast<EGLDisplay>(&g_display_sentinel); }
EGLConfig config_sentinel() { return static_cast<EGLConfig>(&g_config_sentinel); }
EGLContext context_sentinel() { return static_cast<EGLContext>(&g_context_sentinel); }
EGLSurface surface_sentinel() { return static_cast<EGLSurface>(&g_surface_sentinel); }

void egl_log(const char* name) {
    fprintf(stderr, "[stub] libEGL: %s called\n", name);
}

// ---------------------------------------------------------------------------
// Phase 1.29 system-forwarding backend.
// ---------------------------------------------------------------------------

bool forwarding_enabled() {
    static int cached = -1;
    if (cached < 0) {
        const char* v = getenv("RBX_1_29_FORWARD_EGL");
        cached = (v && v[0] == '1') ? 1 : 0;
    }
    return cached == 1;
}

void*& system_egl_handle() {
    static void* handle = nullptr;
    return handle;
}

void backend_init() {
    static bool done = false;
    if (done) return;
    done = true;
    system_egl_handle() = dlopen("libEGL.so.1", RTLD_LAZY | RTLD_LOCAL);
    if (system_egl_handle()) {
        fprintf(stderr, "[egl_fwd] system libEGL.so.1 = %p\n", system_egl_handle());
    } else {
        fprintf(stderr, "[egl_fwd] FAILED libEGL.so.1: %s\n", dlerror());
    }
    void* gles = dlopen("libGLESv2.so.2", RTLD_LAZY | RTLD_LOCAL);
    if (gles) {
        fprintf(stderr, "[egl_fwd] system libGLESv2.so.2 = %p\n", gles);
    } else {
        fprintf(stderr, "[egl_fwd] FAILED libGLESv2.so.2: %s\n", dlerror());
    }
}

template <typename Fn>
Fn load_egl(const char* name) {
    backend_init();
    if (!system_egl_handle()) return nullptr;
    return reinterpret_cast<Fn>(dlsym(system_egl_handle(), name));
}

bool want_pbuffer(EGLNativeWindowType win) {
    const char* force = getenv("RBX_1_29_PBUFFER");
    if (force && force[0] == '1') return true;
    return (uintptr_t)win < 0x10000000u;
}

// Rewrite an EGL config attribute list so the selected config supports a
// pbuffer (the surface we substitute for the fake window).
const EGLint* pbuffer_config_attribs(const EGLint* in, EGLint* out, int cap) {
    int n = 0;
    bool saw_surface_type = false;
    if (in) {
        while (in[n] != EGL_NONE && n + 1 < cap - 2) {
            out[n] = in[n];
            out[n + 1] = in[n + 1];
            if (in[n] == EGL_SURFACE_TYPE) {
                out[n + 1] = EGL_PBUFFER_BIT | EGL_WINDOW_BIT;
                saw_surface_type = true;
            }
            n += 2;
        }
    }
    if (!saw_surface_type && n + 2 < cap) {
        out[n++] = EGL_SURFACE_TYPE;
        out[n++] = EGL_PBUFFER_BIT | EGL_WINDOW_BIT;
    }
    out[n++] = EGL_NONE;
    return out;
}

} // namespace

#define EGL_STUB(name)                                                           \
    do {                                                                         \
        static bool once_ = false;                                               \
        if (!once_) {                                                            \
            once_ = true;                                                        \
            egl_log(name);                                                       \
        }                                                                        \
    } while (0)

extern "C" {

EGLDisplay eglGetDisplay(EGLNativeDisplayType display_id) {
    if (!forwarding_enabled()) {
        (void)display_id;
        EGL_STUB("eglGetDisplay");
        return display_sentinel();
    }
    using Fn = EGLDisplay (*)(EGLNativeDisplayType);
    static Fn fn = load_egl<Fn>("eglGetDisplay");
    if (!fn) {
        fprintf(stderr, "[egl_fwd] missing eglGetDisplay\n");
        return EGL_NO_DISPLAY;
    }
    EGLDisplay d = fn(display_id);
    fprintf(stderr, "[egl_fwd] eglGetDisplay(0x%lx) -> %p\n",
            (unsigned long)display_id, (void*)d);
    return d;
}

EGLBoolean eglInitialize(EGLDisplay dpy, EGLint* major, EGLint* minor) {
    if (!forwarding_enabled()) {
        (void)dpy;
        EGL_STUB("eglInitialize");
        if (major) *major = 1;
        if (minor) *minor = 4;
        return EGL_TRUE;
    }
    using Fn = EGLBoolean (*)(EGLDisplay, EGLint*, EGLint*);
    static Fn fn = load_egl<Fn>("eglInitialize");
    if (!fn) return EGL_FALSE;
    EGLBoolean r = fn(dpy, major, minor);
    fprintf(stderr, "[egl_fwd] eglInitialize(%p) -> %u (maj=%d min=%d)\n",
            (void*)dpy, (unsigned)r, major ? *major : -1,
            minor ? *minor : -1);
    return r;
}

EGLBoolean eglChooseConfig(EGLDisplay dpy, const EGLint* attrib_list,
                           EGLConfig* configs, EGLint config_size,
                           EGLint* num_config) {
    if (!forwarding_enabled()) {
        (void)dpy;
        (void)attrib_list;
        EGL_STUB("eglChooseConfig");
        // Always report at least one available config so the caller does not take
        // an "unsupported" branch. When an output buffer is supplied, write one and
        // report exactly what was written.
        const EGLint total_available = 1;
        if (configs && config_size > 0) {
            configs[0] = config_sentinel();
            if (num_config) *num_config = (config_size >= 1) ? 1 : 0;
        } else {
            if (num_config) *num_config = total_available;
        }
        return EGL_TRUE;
    }
    using Fn = EGLBoolean (*)(EGLDisplay, const EGLint*, EGLConfig*, EGLint,
                              EGLint*);
    static Fn fn = load_egl<Fn>("eglChooseConfig");
    if (!fn) return EGL_FALSE;
    EGLint rewritten[64];
    const EGLint* use = pbuffer_config_attribs(attrib_list, rewritten, 64);
    fprintf(stderr,
            "[egl_fwd] eglChooseConfig: forwarding with EGL_PBUFFER_BIT request\n");
    EGLBoolean r = fn(dpy, use, configs, config_size, num_config);
    fprintf(stderr, "[egl_fwd] eglChooseConfig -> %u (num=%d cfg0=%p)\n",
            (unsigned)r, num_config ? *num_config : -1,
            (configs && num_config && *num_config > 0) ? (void*)configs[0]
                                                       : nullptr);
    return r;
}

EGLBoolean eglGetConfigAttrib(EGLDisplay dpy, EGLConfig config, EGLint attribute,
                              EGLint* value) {
    if (!forwarding_enabled()) {
        (void)dpy;
        (void)config;
        EGL_STUB("eglGetConfigAttrib");
        if (!value) return EGL_TRUE;
        switch (attribute) {
        case EGL_CONFIG_ID: *value = 1; break;
        case EGL_RED_SIZE:
        case EGL_GREEN_SIZE:
        case EGL_BLUE_SIZE:
        case EGL_ALPHA_SIZE:
        case EGL_DEPTH_SIZE:
        case EGL_STENCIL_SIZE: *value = 8; break;
        case EGL_SURFACE_TYPE: *value = EGL_WINDOW_BIT | EGL_PBUFFER_BIT; break;
        case EGL_RENDERABLE_TYPE: *value = EGL_OPENGL_ES2_BIT; break;
        case EGL_CONFIG_CAVEAT: *value = EGL_NONE; break;
        default: *value = 0; break;
        }
        return EGL_TRUE;
    }
    using Fn = EGLBoolean (*)(EGLDisplay, EGLConfig, EGLint, EGLint*);
    static Fn fn = load_egl<Fn>("eglGetConfigAttrib");
    return fn ? fn(dpy, config, attribute, value) : EGL_FALSE;
}

EGLContext eglCreateContext(EGLDisplay dpy, EGLConfig config,
                            EGLContext share_context,
                            const EGLint* attrib_list) {
    if (!forwarding_enabled()) {
        (void)dpy;
        (void)config;
        (void)share_context;
        (void)attrib_list;
        EGL_STUB("eglCreateContext");
        return context_sentinel();
    }
    using Fn = EGLContext (*)(EGLDisplay, EGLConfig, EGLContext, const EGLint*);
    static Fn fn = load_egl<Fn>("eglCreateContext");
    if (!fn) return EGL_NO_CONTEXT;
    EGLContext ctx = fn(dpy, config, share_context, attrib_list);
    fprintf(stderr, "[egl_fwd] eglCreateContext(%p,%p) -> %p\n", (void*)dpy,
            (void*)config, (void*)ctx);
    return ctx;
}

EGLSurface eglCreateWindowSurface(EGLDisplay dpy, EGLConfig config,
                                  EGLNativeWindowType win,
                                  const EGLint* attrib_list) {
    if (!forwarding_enabled()) {
        (void)dpy;
        (void)config;
        (void)win;
        (void)attrib_list;
        EGL_STUB("eglCreateWindowSurface");
        return surface_sentinel();
    }
    if (want_pbuffer(win)) {
        using PbFn = EGLSurface (*)(EGLDisplay, EGLConfig, const EGLint*);
        static PbFn pbfn = load_egl<PbFn>("eglCreatePbufferSurface");
        if (!pbfn) {
            fprintf(stderr, "[egl_fwd] missing eglCreatePbufferSurface\n");
            return EGL_NO_SURFACE;
        }
        const EGLint pbattrs[] = {EGL_WIDTH, 1920, EGL_HEIGHT, 1080,
                                  EGL_NONE};
        EGLSurface s = pbfn(dpy, config, pbattrs);
        fprintf(stderr,
                "[egl_fwd] eglCreateWindowSurface(fake win=%p) -> pbuffer %p\n",
                (void*)win, (void*)s);
        return s;
    }
    using Fn = EGLSurface (*)(EGLDisplay, EGLConfig, EGLNativeWindowType,
                              const EGLint*);
    static Fn fn = load_egl<Fn>("eglCreateWindowSurface");
    if (!fn) return EGL_NO_SURFACE;
    EGLSurface s = fn(dpy, config, win, attrib_list);
    fprintf(stderr, "[egl_fwd] eglCreateWindowSurface(%p,%p,%p) -> %p\n",
            (void*)dpy, (void*)config, (void*)win, (void*)s);
    return s;
}

EGLSurface eglCreatePbufferSurface(EGLDisplay dpy, EGLConfig config,
                                   const EGLint* attrib_list) {
    if (!forwarding_enabled()) {
        (void)dpy;
        (void)config;
        (void)attrib_list;
        EGL_STUB("eglCreatePbufferSurface");
        return surface_sentinel();
    }
    using Fn = EGLSurface (*)(EGLDisplay, EGLConfig, const EGLint*);
    static Fn fn = load_egl<Fn>("eglCreatePbufferSurface");
    if (!fn) return EGL_NO_SURFACE;
    EGLSurface s = fn(dpy, config, attrib_list);
    fprintf(stderr, "[egl_fwd] eglCreatePbufferSurface -> %p\n", (void*)s);
    return s;
}

EGLBoolean eglDestroyContext(EGLDisplay dpy, EGLContext ctx) {
    if (!forwarding_enabled()) {
        (void)dpy;
        (void)ctx;
        EGL_STUB("eglDestroyContext");
        return EGL_TRUE;
    }
    using Fn = EGLBoolean (*)(EGLDisplay, EGLContext);
    static Fn fn = load_egl<Fn>("eglDestroyContext");
    return fn ? fn(dpy, ctx) : EGL_FALSE;
}

EGLBoolean eglDestroySurface(EGLDisplay dpy, EGLSurface surface) {
    if (!forwarding_enabled()) {
        (void)dpy;
        (void)surface;
        EGL_STUB("eglDestroySurface");
        return EGL_TRUE;
    }
    using Fn = EGLBoolean (*)(EGLDisplay, EGLSurface);
    static Fn fn = load_egl<Fn>("eglDestroySurface");
    return fn ? fn(dpy, surface) : EGL_FALSE;
}

EGLBoolean eglMakeCurrent(EGLDisplay dpy, EGLSurface draw, EGLSurface read,
                          EGLContext ctx) {
    if (!forwarding_enabled()) {
        (void)dpy;
        (void)draw;
        (void)read;
        (void)ctx;
        EGL_STUB("eglMakeCurrent");
        return EGL_TRUE;
    }
    using Fn = EGLBoolean (*)(EGLDisplay, EGLSurface, EGLSurface, EGLContext);
    static Fn fn = load_egl<Fn>("eglMakeCurrent");
    if (!fn) return EGL_FALSE;
    EGLBoolean r = fn(dpy, draw, read, ctx);
    fprintf(stderr, "[egl_fwd] eglMakeCurrent(%p,%p,%p,%p) -> %u\n",
            (void*)dpy, (void*)draw, (void*)read, (void*)ctx, (unsigned)r);
    return r;
}

EGLBoolean eglQuerySurface(EGLDisplay dpy, EGLSurface surface, EGLint attribute,
                           EGLint* value) {
    if (!forwarding_enabled()) {
        (void)dpy;
        (void)surface;
        EGL_STUB("eglQuerySurface");
        if (!value) return EGL_TRUE;
        switch (attribute) {
        case EGL_WIDTH: *value = 1280; break;
        case EGL_HEIGHT: *value = 720; break;
        case EGL_CONFIG_ID: *value = 1; break;
        default: *value = 0; break;
        }
        return EGL_TRUE;
    }
    using Fn = EGLBoolean (*)(EGLDisplay, EGLSurface, EGLint, EGLint*);
    static Fn fn = load_egl<Fn>("eglQuerySurface");
    if (!fn) return EGL_FALSE;
    EGLBoolean r = fn(dpy, surface, attribute, value);
    if ((attribute == EGL_WIDTH || attribute == EGL_HEIGHT) && value) {
        fprintf(stderr, "[egl_fwd] eglQuerySurface(%p, 0x%x) -> %u val=%d\n",
                (void*)surface, (unsigned)attribute, (unsigned)r, *value);
    }
    return r;
}

EGLBoolean eglSwapBuffers(EGLDisplay dpy, EGLSurface surface) {
    if (!forwarding_enabled()) {
        (void)dpy;
        (void)surface;
        EGL_STUB("eglSwapBuffers");
        return EGL_TRUE;
    }
    using Fn = EGLBoolean (*)(EGLDisplay, EGLSurface);
    static Fn fn = load_egl<Fn>("eglSwapBuffers");
    if (!fn) return EGL_FALSE;
    EGLBoolean r = fn(dpy, surface);
    fprintf(stderr, "[egl_fwd] eglSwapBuffers(%p,%p) -> %u\n", (void*)dpy,
            (void*)surface, (unsigned)r);
    return r;
}

EGLBoolean eglSwapInterval(EGLDisplay dpy, EGLint interval) {
    if (!forwarding_enabled()) {
        (void)dpy;
        (void)interval;
        EGL_STUB("eglSwapInterval");
        return EGL_TRUE;
    }
    using Fn = EGLBoolean (*)(EGLDisplay, EGLint);
    static Fn fn = load_egl<Fn>("eglSwapInterval");
    if (!fn) return EGL_FALSE;
    EGLBoolean r = fn(dpy, interval);
    fprintf(stderr, "[egl_fwd] eglSwapInterval(%p,%d) -> %u\n", (void*)dpy,
            (int)interval, (unsigned)r);
    return r;
}

EGLBoolean eglTerminate(EGLDisplay dpy) {
    if (!forwarding_enabled()) {
        (void)dpy;
        EGL_STUB("eglTerminate");
        return EGL_TRUE;
    }
    using Fn = EGLBoolean (*)(EGLDisplay);
    static Fn fn = load_egl<Fn>("eglTerminate");
    return fn ? fn(dpy) : EGL_FALSE;
}

EGLint eglGetError(void) {
    if (!forwarding_enabled()) {
        EGL_STUB("eglGetError");
        return EGL_SUCCESS;
    }
    using Fn = EGLint (*)(void);
    static Fn fn = load_egl<Fn>("eglGetError");
    return fn ? fn() : static_cast<EGLint>(EGL_SUCCESS);
}

EGLContext eglGetCurrentContext(void) {
    if (!forwarding_enabled()) {
        EGL_STUB("eglGetCurrentContext");
        return context_sentinel();
    }
    using Fn = EGLContext (*)(void);
    static Fn fn = load_egl<Fn>("eglGetCurrentContext");
    return fn ? fn() : EGL_NO_CONTEXT;
}

__eglMustCastToProperFunctionPointerType eglGetProcAddress(const char* procname) {
    if (!forwarding_enabled()) {
        (void)procname;
        EGL_STUB("eglGetProcAddress");
        // Never fabricate a function pointer for an unknown name.
        return nullptr;
    }
    using Fn = __eglMustCastToProperFunctionPointerType (*)(const char*);
    static Fn fn = load_egl<Fn>("eglGetProcAddress");
    if (!fn) return nullptr;
    auto p = fn(procname);
    static int logged = 0;
    if (logged < 25) {
        fprintf(stderr, "[egl_fwd] eglGetProcAddress('%s') -> %p\n",
                procname ? procname : "(null)", (void*)p);
        logged++;
    } else if (logged == 25) {
        fprintf(stderr, "[egl_fwd] eglGetProcAddress: further calls suppressed\n");
        logged++;
    }
    return p;
}

} // extern "C"
