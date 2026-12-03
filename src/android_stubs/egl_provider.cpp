// Phase 1.6 - headless libEGL.so provider.
//
// Fallback EGL implementation: no real driver beneath it, so no RTLD_NEXT.
// Prototypes come from the real Khronos header <EGL/egl.h>, so the compiler
// enforces every definition. The exported set is exactly the 17 egl* UND
// symbols requested by libroblox.so (see recon/egl_und.txt).
//
// The headless contract is "a display that exists, initializes, yields one
// config, and swaps successfully". That is the least surprising path for a
// renderer probing capabilities; returning NULL/EGL_FALSE sends it down failure
// branches that are not the boundary we want to measure.
//
// Logging: one line per symbol, first call only, "[stub] libEGL: NAME called".
#include <stdio.h>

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
    (void)display_id;
    EGL_STUB("eglGetDisplay");
    return display_sentinel();
}

EGLBoolean eglInitialize(EGLDisplay dpy, EGLint* major, EGLint* minor) {
    (void)dpy;
    EGL_STUB("eglInitialize");
    if (major) *major = 1;
    if (minor) *minor = 4;
    return EGL_TRUE;
}

EGLBoolean eglChooseConfig(EGLDisplay dpy, const EGLint* attrib_list,
                           EGLConfig* configs, EGLint config_size,
                           EGLint* num_config) {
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

EGLBoolean eglGetConfigAttrib(EGLDisplay dpy, EGLConfig config, EGLint attribute,
                              EGLint* value) {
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

EGLContext eglCreateContext(EGLDisplay dpy, EGLConfig config,
                            EGLContext share_context,
                            const EGLint* attrib_list) {
    (void)dpy;
    (void)config;
    (void)share_context;
    (void)attrib_list;
    EGL_STUB("eglCreateContext");
    return context_sentinel();
}

EGLSurface eglCreateWindowSurface(EGLDisplay dpy, EGLConfig config,
                                  EGLNativeWindowType win,
                                  const EGLint* attrib_list) {
    (void)dpy;
    (void)config;
    (void)win;
    (void)attrib_list;
    EGL_STUB("eglCreateWindowSurface");
    return surface_sentinel();
}

EGLSurface eglCreatePbufferSurface(EGLDisplay dpy, EGLConfig config,
                                   const EGLint* attrib_list) {
    (void)dpy;
    (void)config;
    (void)attrib_list;
    EGL_STUB("eglCreatePbufferSurface");
    return surface_sentinel();
}

EGLBoolean eglDestroyContext(EGLDisplay dpy, EGLContext ctx) {
    (void)dpy;
    (void)ctx;
    EGL_STUB("eglDestroyContext");
    return EGL_TRUE;
}

EGLBoolean eglDestroySurface(EGLDisplay dpy, EGLSurface surface) {
    (void)dpy;
    (void)surface;
    EGL_STUB("eglDestroySurface");
    return EGL_TRUE;
}

EGLBoolean eglMakeCurrent(EGLDisplay dpy, EGLSurface draw, EGLSurface read,
                          EGLContext ctx) {
    (void)dpy;
    (void)draw;
    (void)read;
    (void)ctx;
    EGL_STUB("eglMakeCurrent");
    return EGL_TRUE;
}

EGLBoolean eglQuerySurface(EGLDisplay dpy, EGLSurface surface, EGLint attribute,
                           EGLint* value) {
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

EGLBoolean eglSwapBuffers(EGLDisplay dpy, EGLSurface surface) {
    (void)dpy;
    (void)surface;
    EGL_STUB("eglSwapBuffers");
    return EGL_TRUE;
}

EGLBoolean eglSwapInterval(EGLDisplay dpy, EGLint interval) {
    (void)dpy;
    (void)interval;
    EGL_STUB("eglSwapInterval");
    return EGL_TRUE;
}

EGLBoolean eglTerminate(EGLDisplay dpy) {
    (void)dpy;
    EGL_STUB("eglTerminate");
    return EGL_TRUE;
}

EGLint eglGetError(void) {
    EGL_STUB("eglGetError");
    return EGL_SUCCESS;
}

EGLContext eglGetCurrentContext(void) {
    EGL_STUB("eglGetCurrentContext");
    return context_sentinel();
}

__eglMustCastToProperFunctionPointerType eglGetProcAddress(const char* procname) {
    (void)procname;
    EGL_STUB("eglGetProcAddress");
    // Never fabricate a function pointer for an unknown name.
    return nullptr;
}

} // extern "C"
