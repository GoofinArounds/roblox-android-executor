#ifndef EGL_EGL_H_STUB
#define EGL_EGL_H_STUB

// Stub header for EGL/egl.h — provides minimal types and declarations
// so the headless EGL provider compiles without the real Khronos SDK.

typedef int             EGLint;
typedef unsigned int    EGLBoolean;
typedef unsigned int    EGLenum;
typedef void*           EGLDisplay;
typedef void*           EGLConfig;
typedef void*           EGLContext;
typedef void*           EGLSurface;
typedef void*           EGLClientBuffer;
typedef void*           EGLNativeDisplayType;
typedef void*           EGLNativeWindowType;
typedef void*           EGLNativePixmapType;
typedef int             EGLAttrib;

#define EGL_FALSE           0
#define EGL_TRUE            1
#define EGL_NONE            0x3038
#define EGL_DEFAULT_DISPLAY 0
#define EGL_SUCCESS         0x3000

#define EGL_BUFFER_SIZE             0x3020
#define EGL_ALPHA_SIZE              0x3021
#define EGL_BLUE_SIZE               0x3022
#define EGL_GREEN_SIZE              0x3023
#define EGL_RED_SIZE                0x3024
#define EGL_DEPTH_SIZE              0x3025
#define EGL_STENCIL_SIZE            0x3026
#define EGL_CONFIG_CAVEAT           0x3027
#define EGL_CONFIG_ID               0x3028
#define EGL_LEVEL                   0x3029
#define EGL_MAX_PBUFFER_HEIGHT      0x302A
#define EGL_MAX_PBUFFER_WIDTH       0x302B
#define EGL_MAX_PBUFFER_PIXELS      0x302C
#define EGL_NATIVE_RENDERABLE       0x302D
#define EGL_NATIVE_VISUAL_TYPE      0x302E
#define EGL_SAMPLES                 0x3031
#define EGL_SAMPLE_BUFFERS          0x3032
#define EGL_TRANSPARENT_TYPE        0x3033
#define EGL_TRANSPARENT_RGB         0x3035
#define EGL_TRANSPARENT_BLUE_VALUE  0x3036
#define EGL_TRANSPARENT_GREEN_VALUE 0x3037
#define EGL_TRANSPARENT_RED_VALUE   0x3038
#define EGL_BIND_TO_TEXTURE_RGB     0x3039
#define EGL_BIND_TO_TEXTURE_RGBA    0x303A
#define EGL_MIN_SWAP_INTERVAL       0x303B
#define EGL_MAX_SWAP_INTERVAL       0x303C
#define EGL_LUMINANCE_SIZE          0x303D
#define EGL_ALPHA_MASK_SIZE         0x303F
#define EGL_COLOR_BUFFER_TYPE       0x303F
#define EGL_RENDERABLE_TYPE         0x3040
#define EGL_MATCH_NATIVE_PIXMAP     0x3041
#define EGL_CONFORMANT              0x3042
#define EGL_SCREEN_SIZE             0x3044
#define EGL_SURFACE_TYPE            0x3033
#define EGL_WIDTH                   0x3057
#define EGL_HEIGHT                  0x3058
#define EGL_PBUFFER_BIT             0x0001
#define EGL_WINDOW_BIT              0x0004
#define EGL_PIXMAP_BIT              0x0002
#define EGL_OPENGL_ES_BIT           0x0001
#define EGL_OPENGL_ES2_BIT          0x0004
#define EGL_DRAW                    0x3059
#define EGL_READ                    0x305A
#define EGL_CORE_NATIVE_ENGINE      0x305B
#define EGL_NO_DISPLAY              0
#define EGL_NO_CONTEXT              0
#define EGL_NO_SURFACE              0
#define EGL_CONTEXT_CLIENT_VERSION  0x3098
#define EGL_VENDOR                  0x3053
#define EGL_VERSION                 0x3054
#define EGL_EXTENSIONS              0x3055
#define EGL_CLIENT_APIS             0x308D
#define EGL_RENDER_BUFFER           0x3086
#define EGL_SINGLE_BUFFER           0x308C
#define EGL_BACK_BUFFER             0x308D
#define EGL_RGB_BUFFER              0x308E
#define EGL_PLATFORM_WAYLAND_KHR    0x31D8
#define EGL_PLATFORM_X11_KHR        0x31D5
#define EGL_PLATFORM_DEVICE_EXT     0x3137
#define EGL_CONTEXT_MAJOR_VERSION   0x3098
#define EGL_CONTEXT_MINOR_VERSION   0x3099

typedef void (*__eglMustCastToProperFunctionPointerType)(void);

#ifdef __cplusplus
extern "C" {
#endif

EGLDisplay eglGetDisplay(EGLNativeDisplayType display_id);
EGLBoolean eglInitialize(EGLDisplay dpy, EGLint* major, EGLint* minor);
EGLBoolean eglTerminate(EGLDisplay dpy);
EGLBoolean eglChooseConfig(EGLDisplay dpy, const EGLint* attrib_list, EGLConfig* configs, EGLint config_size, EGLint* num_config);
EGLBoolean eglGetConfigAttrib(EGLDisplay dpy, EGLConfig config, EGLint attribute, EGLint* value);
EGLContext eglGetCurrentContext(void);
EGLContext eglCreateContext(EGLDisplay dpy, EGLConfig config, EGLContext share_context, const EGLint* attrib_list);
EGLBoolean eglDestroyContext(EGLDisplay dpy, EGLContext ctx);
EGLSurface eglCreateWindowSurface(EGLDisplay dpy, EGLConfig config, EGLNativeWindowType win, const EGLint* attrib_list);
EGLSurface eglCreatePbufferSurface(EGLDisplay dpy, EGLConfig config, const EGLint* attrib_list);
EGLBoolean eglDestroySurface(EGLDisplay dpy, EGLSurface surface);
EGLBoolean eglMakeCurrent(EGLDisplay dpy, EGLSurface draw, EGLSurface read, EGLContext ctx);
EGLBoolean eglSwapBuffers(EGLDisplay dpy, EGLSurface surface);
EGLBoolean eglSwapInterval(EGLDisplay dpy, EGLint interval);
EGLBoolean eglQuerySurface(EGLDisplay dpy, EGLSurface surface, EGLint attribute, EGLint* value);
EGLint eglGetError(void);
__eglMustCastToProperFunctionPointerType eglGetProcAddress(const char* procname);
const char* eglQueryString(EGLDisplay dpy, EGLint name);
EGLDisplay eglGetPlatformDisplay(EGLenum platform, void* native_display, const EGLint* attrib_list);
EGLBoolean eglWaitGL(void);
EGLBoolean eglWaitNative(EGLint engine);

#ifdef __cplusplus
}
#endif

#endif // EGL_EGL_H_STUB
