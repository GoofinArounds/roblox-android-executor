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
#include <string.h>

#include <EGL/egl.h>
#include <wayland-client.h>
#include <wayland-egl.h>

#ifndef EGL_PLATFORM_WAYLAND_KHR
#define EGL_PLATFORM_WAYLAND_KHR 0x31D8
#endif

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

// Phase 1.30: same rewrite, but only EGL_WINDOW_BIT, so the chosen config can
// back a real Wayland window surface.
const EGLint* window_config_attribs(const EGLint* in, EGLint* out, int cap) {
    int n = 0;
    bool saw_surface_type = false;
    if (in) {
        while (in[n] != EGL_NONE && n + 1 < cap - 2) {
            out[n] = in[n];
            out[n + 1] = in[n + 1];
            if (in[n] == EGL_SURFACE_TYPE) {
                out[n + 1] = EGL_WINDOW_BIT;
                saw_surface_type = true;
            }
            n += 2;
        }
    }
    if (!saw_surface_type && n + 2 < cap) {
        out[n++] = EGL_SURFACE_TYPE;
        out[n++] = EGL_WINDOW_BIT;
    }
    out[n++] = EGL_NONE;
    return out;
}

// ---------------------------------------------------------------------------
// Phase 1.30 Wayland window backend (opt-in: RBX_1_30_WAYLAND=1).
//
// The 1.28 render-device ctor hands eglCreateWindowSurface a synthetic
// ANativeWindow. Phase 1.29 serves that as a pbuffer. With RBX_1_30_WAYLAND=1
// we instead build a real xdg-shell toplevel on the session compositor and pass
// system EGL a real wl_egl_window, so eglSwapBuffers presents to a visible
// window. The xdg-shell descriptors are hand-written here so the stub keeps its
// exact 17-symbol export set and needs no extra build rules or generated files.
// ---------------------------------------------------------------------------

// Real libwayland-client interfaces, resolved with dlsym at first use.
const struct wl_interface* g_wl_compositor_iface = nullptr;
const struct wl_interface* g_wl_surface_iface = nullptr;
const struct wl_interface* g_wl_output_iface = nullptr;
const struct wl_interface* g_wl_seat_iface = nullptr;
const struct wl_interface* g_wl_registry_iface = nullptr;

// Argument-interface table for the xdg-shell messages below. Entries are filled
// at runtime (see wayland_init) from the interfaces above and the xdg ones.
const struct wl_interface* g_xdg_types[26];

static const struct wl_message g_xdg_wm_base_requests[] = {
    {"destroy", "", g_xdg_types + 0},
    {"create_positioner", "n", g_xdg_types + 4},
    {"get_xdg_surface", "no", g_xdg_types + 5},
    {"pong", "u", g_xdg_types + 0},
};
static const struct wl_message g_xdg_wm_base_events[] = {
    {"ping", "u", g_xdg_types + 0},
};
static const struct wl_interface g_xdg_wm_base_iface = {
    "xdg_wm_base", 7, 4, g_xdg_wm_base_requests, 1, g_xdg_wm_base_events};

static const struct wl_message g_xdg_positioner_requests[] = {
    {"destroy", "", g_xdg_types + 0},
    {"set_size", "ii", g_xdg_types + 0},
    {"set_anchor_rect", "iiii", g_xdg_types + 0},
    {"set_anchor", "u", g_xdg_types + 0},
    {"set_gravity", "u", g_xdg_types + 0},
    {"set_constraint_adjustment", "u", g_xdg_types + 0},
    {"set_offset", "ii", g_xdg_types + 0},
    {"set_reactive", "3", g_xdg_types + 0},
    {"set_parent_size", "3ii", g_xdg_types + 0},
    {"set_parent_configure", "3u", g_xdg_types + 0},
};
static const struct wl_interface g_xdg_positioner_iface = {
    "xdg_positioner", 7, 10, g_xdg_positioner_requests, 0, nullptr};

static const struct wl_message g_xdg_surface_requests[] = {
    {"destroy", "", g_xdg_types + 0},
    {"get_toplevel", "n", g_xdg_types + 7},
    {"get_popup", "n?oo", g_xdg_types + 8},
    {"set_window_geometry", "iiii", g_xdg_types + 0},
    {"ack_configure", "u", g_xdg_types + 0},
};
static const struct wl_message g_xdg_surface_events[] = {
    {"configure", "u", g_xdg_types + 0},
};
static const struct wl_interface g_xdg_surface_iface = {
    "xdg_surface", 7, 5, g_xdg_surface_requests, 1, g_xdg_surface_events};

static const struct wl_message g_xdg_toplevel_requests[] = {
    {"destroy", "", g_xdg_types + 0},
    {"set_parent", "?o", g_xdg_types + 11},
    {"set_title", "s", g_xdg_types + 0},
    {"set_app_id", "s", g_xdg_types + 0},
    {"show_window_menu", "ouii", g_xdg_types + 12},
    {"move", "ou", g_xdg_types + 16},
    {"resize", "ouu", g_xdg_types + 18},
    {"set_max_size", "ii", g_xdg_types + 0},
    {"set_min_size", "ii", g_xdg_types + 0},
    {"set_maximized", "", g_xdg_types + 0},
    {"unset_maximized", "", g_xdg_types + 0},
    {"set_fullscreen", "?o", g_xdg_types + 21},
    {"unset_fullscreen", "", g_xdg_types + 0},
    {"set_minimized", "", g_xdg_types + 0},
};
static const struct wl_message g_xdg_toplevel_events[] = {
    {"configure", "iia", g_xdg_types + 0},
    {"close", "", g_xdg_types + 0},
    {"configure_bounds", "4ii", g_xdg_types + 0},
    {"wm_capabilities", "5a", g_xdg_types + 0},
};
static const struct wl_interface g_xdg_toplevel_iface = {
    "xdg_toplevel", 7, 14, g_xdg_toplevel_requests, 4, g_xdg_toplevel_events};

static const struct wl_message g_xdg_popup_requests[] = {
    {"destroy", "", g_xdg_types + 0},
    {"grab", "ou", g_xdg_types + 22},
    {"reposition", "3ou", g_xdg_types + 24},
};
static const struct wl_message g_xdg_popup_events[] = {
    {"configure", "iiii", g_xdg_types + 0},
    {"popup_done", "", g_xdg_types + 0},
    {"repositioned", "3u", g_xdg_types + 0},
};
static const struct wl_interface g_xdg_popup_iface = {
    "xdg_popup", 7, 3, g_xdg_popup_requests, 3, g_xdg_popup_events};

// libwayland-client / libwayland-egl entry points, resolved with dlsym.
using WlDisplayConnectFn = wl_display* (*)(const char*);
using WlProxyAddListenerFn = int (*)(void*, void (**)(void), void*);
using WlProxyMarshalFlagsFn = void* (*)(void*, uint32_t,
                                        const struct wl_interface*, uint32_t,
                                        uint32_t, ...);
using WlProxyGetVersionFn = uint32_t (*)(void*);
using WlDisplayRoundtripFn = int (*)(wl_display*);
using WlDisplayFlushFn = int (*)(wl_display*);
using WlEglWindowCreateFn = wl_egl_window* (*)(wl_surface*, int, int);

WlDisplayConnectFn g_wl_connect = nullptr;
WlProxyAddListenerFn g_wl_add_listener = nullptr;
WlProxyMarshalFlagsFn g_wl_marshal = nullptr;
WlProxyGetVersionFn g_wl_get_version = nullptr;
WlDisplayRoundtripFn g_wl_roundtrip = nullptr;
WlDisplayFlushFn g_wl_flush = nullptr;
WlEglWindowCreateFn g_wl_egl_create = nullptr;

wl_display* g_wl_display = nullptr;
wl_registry* g_wl_registry = nullptr;
wl_compositor* g_wl_compositor = nullptr;
void* g_xdg_wm_base = nullptr;   // struct xdg_wm_base*
wl_surface* g_wl_surface = nullptr;
void* g_xdg_surface = nullptr;   // struct xdg_surface*
void* g_xdg_toplevel = nullptr;  // struct xdg_toplevel*
wl_egl_window* g_wl_egl_window = nullptr;
bool g_wayland_ready = false;
bool g_wayland_failed = false;
bool g_configured = false;
uint32_t g_configure_serial = 0;
int32_t g_toplevel_w = 0;
int32_t g_toplevel_h = 0;

void wm_base_ping(void*, void*, uint32_t);
void xdg_surface_configure(void*, void*, uint32_t);
void xdg_toplevel_configure(void*, void*, int32_t, int32_t, void*);
void xdg_toplevel_close(void*, void*);
void registry_global(void*, wl_registry*, uint32_t, const char*, uint32_t);
void registry_global_remove(void*, wl_registry*, uint32_t);

void (*g_wm_base_listener[1])(void*, void*, uint32_t) = {wm_base_ping};
void (*g_xdg_surface_listener[1])(void*, void*, uint32_t) = {
    xdg_surface_configure};
void (*g_xdg_toplevel_listener[2])(void) = {nullptr, nullptr};
struct wl_registry_listener g_registry_listener = {registry_global,
                                                   registry_global_remove};

bool wayland_window_enabled() {
    static int cached = -1;
    if (cached < 0) {
        const char* v = getenv("RBX_1_30_WAYLAND");
        cached = (v && v[0] == '1' && forwarding_enabled()) ? 1 : 0;
    }
    return cached == 1;
}

void wm_base_ping(void*, void* wm_base, uint32_t serial) {
    fprintf(stderr, "[egl_fwd] 1.30 WAYLAND-PING serial=%u\n", serial);
    if (g_wl_marshal) g_wl_marshal(wm_base, 3, nullptr, 0, 0, serial);
}

void xdg_surface_configure(void*, void* surf, uint32_t serial) {
    g_configured = true;
    g_configure_serial = serial;
    fprintf(stderr,
            "[egl_fwd] 1.30 WAYLAND-CONFIGURE xdg_surface=%p serial=%u\n", surf,
            serial);
}

void xdg_toplevel_configure(void*, void*, int32_t w, int32_t h, void*) {
    g_toplevel_w = w;
    g_toplevel_h = h;
    fprintf(stderr, "[egl_fwd] 1.30 WAYLAND-TOPLEVEL-CONFIGURE w=%d h=%d\n", w,
            h);
}

void xdg_toplevel_close(void*, void*) {
    fprintf(stderr, "[egl_fwd] 1.30 WAYLAND-CLOSE received\n");
}

void registry_global(void*, wl_registry* reg, uint32_t name,
                     const char* iface, uint32_t version) {
    if (!iface || !g_wl_marshal) return;
    if (strcmp(iface, "wl_compositor") == 0 && !g_wl_compositor) {
        uint32_t v = version < 4 ? version : 4;
        g_wl_compositor = reinterpret_cast<wl_compositor*>(g_wl_marshal(
            reg, 0, g_wl_compositor_iface, v, 0, name,
            g_wl_compositor_iface->name, v, (void*)nullptr));
        fprintf(stderr,
                "[egl_fwd] 1.30 WAYLAND-BIND wl_compositor v%u name=%u -> %p\n",
                v, name, (void*)g_wl_compositor);
    } else if (strcmp(iface, "xdg_wm_base") == 0 && !g_xdg_wm_base) {
        uint32_t v = version < 1 ? version : 1;
        g_xdg_wm_base = g_wl_marshal(reg, 0, &g_xdg_wm_base_iface, v, 0, name,
                                     g_xdg_wm_base_iface.name, v,
                                     (void*)nullptr);
        fprintf(stderr,
                "[egl_fwd] 1.30 WAYLAND-BIND xdg_wm_base v%u name=%u -> %p\n",
                v, name, g_xdg_wm_base);
        if (g_xdg_wm_base && g_wl_add_listener) {
            g_wl_add_listener(
                g_xdg_wm_base,
                reinterpret_cast<void (**)(void)>(g_wm_base_listener), nullptr);
        }
    }
}

void registry_global_remove(void*, wl_registry*, uint32_t) {}

bool wayland_init() {
    if (g_wayland_ready) return true;
    if (g_wayland_failed) return false;

    void* lib = dlopen("libwayland-client.so.0", RTLD_LAZY | RTLD_LOCAL);
    void* egl_lib = dlopen("libwayland-egl.so.1", RTLD_LAZY | RTLD_LOCAL);
    if (!lib || !egl_lib) {
        fprintf(stderr, "[egl_fwd] 1.30 WAYLAND-DLOPEN-FAILED client=%p egl=%p\n",
                lib, egl_lib);
        g_wayland_failed = true;
        return false;
    }

    g_wl_connect = reinterpret_cast<WlDisplayConnectFn>(
        dlsym(lib, "wl_display_connect"));
    g_wl_add_listener = reinterpret_cast<WlProxyAddListenerFn>(
        dlsym(lib, "wl_proxy_add_listener"));
    g_wl_marshal = reinterpret_cast<WlProxyMarshalFlagsFn>(
        dlsym(lib, "wl_proxy_marshal_flags"));
    g_wl_get_version = reinterpret_cast<WlProxyGetVersionFn>(
        dlsym(lib, "wl_proxy_get_version"));
    g_wl_roundtrip = reinterpret_cast<WlDisplayRoundtripFn>(
        dlsym(lib, "wl_display_roundtrip"));
    g_wl_flush = reinterpret_cast<WlDisplayFlushFn>(
        dlsym(lib, "wl_display_flush"));
    g_wl_egl_create = reinterpret_cast<WlEglWindowCreateFn>(
        dlsym(egl_lib, "wl_egl_window_create"));

    g_wl_compositor_iface = reinterpret_cast<const struct wl_interface*>(
        dlsym(lib, "wl_compositor_interface"));
    g_wl_surface_iface = reinterpret_cast<const struct wl_interface*>(
        dlsym(lib, "wl_surface_interface"));
    g_wl_output_iface = reinterpret_cast<const struct wl_interface*>(
        dlsym(lib, "wl_output_interface"));
    g_wl_seat_iface = reinterpret_cast<const struct wl_interface*>(
        dlsym(lib, "wl_seat_interface"));
    g_wl_registry_iface = reinterpret_cast<const struct wl_interface*>(
        dlsym(lib, "wl_registry_interface"));

    if (!g_wl_connect || !g_wl_add_listener || !g_wl_marshal ||
        !g_wl_get_version || !g_wl_roundtrip || !g_wl_flush ||
        !g_wl_egl_create || !g_wl_compositor_iface || !g_wl_surface_iface ||
        !g_wl_output_iface || !g_wl_seat_iface || !g_wl_registry_iface) {
        fprintf(stderr, "[egl_fwd] 1.30 WAYLAND-SYMBOL-MISSING\n");
        g_wayland_failed = true;
        return false;
    }

    for (int i = 0; i < 26; ++i) g_xdg_types[i] = nullptr;
    g_xdg_types[4] = &g_xdg_positioner_iface;
    g_xdg_types[5] = &g_xdg_surface_iface;
    g_xdg_types[6] = g_wl_surface_iface;
    g_xdg_types[7] = &g_xdg_toplevel_iface;
    g_xdg_types[8] = &g_xdg_popup_iface;
    g_xdg_types[9] = &g_xdg_surface_iface;
    g_xdg_types[10] = &g_xdg_positioner_iface;
    g_xdg_types[11] = &g_xdg_toplevel_iface;
    g_xdg_types[12] = g_wl_seat_iface;
    g_xdg_types[16] = g_wl_seat_iface;
    g_xdg_types[18] = g_wl_seat_iface;
    g_xdg_types[21] = g_wl_output_iface;
    g_xdg_types[22] = g_wl_seat_iface;
    g_xdg_types[24] = &g_xdg_positioner_iface;

    g_xdg_toplevel_listener[0] =
        reinterpret_cast<void (*)(void)>(xdg_toplevel_configure);
    g_xdg_toplevel_listener[1] =
        reinterpret_cast<void (*)(void)>(xdg_toplevel_close);

    g_wl_display = g_wl_connect(nullptr);
    if (!g_wl_display) {
        fprintf(stderr, "[egl_fwd] 1.30 WAYLAND-CONNECT-FAILED\n");
        g_wayland_failed = true;
        return false;
    }
    // wl_display_get_registry is a static inline wrapper around
    // wl_proxy_marshal_flags(opcode 1, wl_registry_interface).
    g_wl_registry = reinterpret_cast<wl_registry*>(g_wl_marshal(
        g_wl_display, 1, g_wl_registry_iface, g_wl_get_version(g_wl_display), 0,
        (void*)nullptr));
    if (!g_wl_registry) {
        fprintf(stderr, "[egl_fwd] 1.30 WAYLAND-REGISTRY-FAILED\n");
        g_wayland_failed = true;
        return false;
    }
    g_wl_add_listener(g_wl_registry,
                      reinterpret_cast<void (**)(void)>(&g_registry_listener),
                      nullptr);
    g_wl_roundtrip(g_wl_display);
    g_wl_roundtrip(g_wl_display);

    if (!g_wl_compositor || !g_xdg_wm_base) {
        fprintf(stderr,
                "[egl_fwd] 1.30 WAYLAND-GLOBALS-MISSING compositor=%p "
                "xdg_wm_base=%p\n",
                (void*)g_wl_compositor, g_xdg_wm_base);
        g_wayland_failed = true;
        return false;
    }
    g_wayland_ready = true;
    fprintf(stderr,
            "[egl_fwd] 1.30 WAYLAND-READY wl_display=%p compositor=%p "
            "xdg_wm_base=%p\n",
            (void*)g_wl_display, (void*)g_wl_compositor, g_xdg_wm_base);
    return true;
}

wl_egl_window* create_wayland_window(int width, int height) {
    if (!g_wayland_ready || !g_wl_marshal) return nullptr;

    uint32_t cv = g_wl_get_version(g_wl_compositor);
    g_wl_surface = reinterpret_cast<wl_surface*>(g_wl_marshal(
        g_wl_compositor, 0, g_wl_surface_iface, cv, 0, (void*)nullptr));
    if (!g_wl_surface) {
        fprintf(stderr, "[egl_fwd] 1.30 WAYLAND-SURFACE-FAILED\n");
        return nullptr;
    }

    uint32_t wv = g_wl_get_version(g_xdg_wm_base);
    g_xdg_surface = g_wl_marshal(g_xdg_wm_base, 2, &g_xdg_surface_iface, wv, 0,
                                 (void*)nullptr, g_wl_surface);
    g_xdg_toplevel = g_wl_marshal(
        g_xdg_surface, 1, &g_xdg_toplevel_iface,
        g_wl_get_version(g_xdg_surface), 0, (void*)nullptr);
    if (!g_xdg_surface || !g_xdg_toplevel) {
        fprintf(stderr,
                "[egl_fwd] 1.30 WAYLAND-XDG-FAILED surface=%p toplevel=%p\n",
                g_xdg_surface, g_xdg_toplevel);
        return nullptr;
    }

    g_wl_marshal(g_xdg_toplevel, 2, nullptr, 0, 0, "libroblox (1.30)");
    g_wl_marshal(g_xdg_toplevel, 3, nullptr, 0, 0, "libroblox-1.30");
    g_wl_add_listener(g_xdg_surface,
                      reinterpret_cast<void (**)(void)>(g_xdg_surface_listener),
                      nullptr);
    g_wl_add_listener(
        g_xdg_toplevel,
        reinterpret_cast<void (**)(void)>(g_xdg_toplevel_listener), nullptr);

    // First commit asks the compositor to configure the new toplevel.
    g_wl_marshal(g_wl_surface, 6, nullptr, 0, 0);
    for (int i = 0; i < 5 && !g_configured; ++i) {
        if (g_wl_roundtrip(g_wl_display) < 0) break;
    }
    if (g_configured) {
        g_wl_marshal(g_xdg_surface, 4, nullptr, 0, 0, g_configure_serial);
        fprintf(stderr, "[egl_fwd] 1.30 WAYLAND-ACK-CONFIGURE serial=%u\n",
                g_configure_serial);
    } else {
        fprintf(stderr, "[egl_fwd] 1.30 WAYLAND-NO-CONFIGURE (continuing)\n");
    }

    g_wl_egl_window = g_wl_egl_create(g_wl_surface, width, height);
    fprintf(stderr,
            "[egl_fwd] 1.30 WAYLAND-EGL-WINDOW wl_surface=%p size=%dx%d -> %p\n",
            (void*)g_wl_surface, width, height, (void*)g_wl_egl_window);
    return g_wl_egl_window;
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
    // Phase 1.30: bind system EGL to the same wl_display connection the stub
    // uses for its xdg-shell toplevel. Only then is wl_egl_window valid.
    if (wayland_window_enabled() && wayland_init()) {
        using PfFn = EGLDisplay (*)(EGLenum, void*, const EGLAttrib*);
        static PfFn pf = load_egl<PfFn>("eglGetPlatformDisplay");
        EGLDisplay wd = EGL_NO_DISPLAY;
        if (pf) wd = pf(EGL_PLATFORM_WAYLAND_KHR, (void*)g_wl_display, nullptr);
        if (wd == EGL_NO_DISPLAY) {
            using PfExtFn = EGLDisplay (*)(EGLenum, void*, const EGLint*);
            static PfExtFn pfe =
                load_egl<PfExtFn>("eglGetPlatformDisplayEXT");
            if (pfe)
                wd = pfe(EGL_PLATFORM_WAYLAND_KHR, (void*)g_wl_display, nullptr);
        }
        if (wd != EGL_NO_DISPLAY) {
            fprintf(stderr,
                    "[egl_fwd] 1.30 WAYLAND-DISPLAY wl_display=%p egl=%p\n",
                    (void*)g_wl_display, (void*)wd);
            return wd;
        }
        fprintf(stderr, "[egl_fwd] 1.30 WAYLAND-PLATFORM-DISPLAY-FAILED\n");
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
    const bool want_window = wayland_window_enabled();
    const EGLint* use = want_window
                            ? window_config_attribs(attrib_list, rewritten, 64)
                            : pbuffer_config_attribs(attrib_list, rewritten, 64);
    fprintf(stderr,
            "[egl_fwd] eglChooseConfig: forwarding with EGL_%s_BIT request\n",
            want_window ? "WINDOW" : "PBUFFER");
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
    // Phase 1.30: ignore the synthetic ANativeWindow and build a real xdg-shell
    // toplevel; system EGL then gets a real wl_egl_window.
    if (wayland_window_enabled()) {
        wl_egl_window* wew = create_wayland_window(1280, 720);
        if (wew) {
            using Fn = EGLSurface (*)(EGLDisplay, EGLConfig, EGLNativeWindowType,
                                      const EGLint*);
            static Fn fn = load_egl<Fn>("eglCreateWindowSurface");
            if (!fn) return EGL_NO_SURFACE;
            EGLSurface s =
                fn(dpy, config, reinterpret_cast<EGLNativeWindowType>(wew),
                   attrib_list);
            fprintf(stderr,
                    "[egl_fwd] 1.30 WAYLAND-CREATE-WINDOW-SURFACE "
                    "wl_egl_window=%p -> %p\n",
                    (void*)wew, (void*)s);
            return s;
        }
        fprintf(stderr,
                "[egl_fwd] 1.30 WAYLAND-CREATE-FAILED, falling back to pbuffer\n");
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
    if (r && wayland_window_enabled() && g_wl_flush && g_wl_display) {
        g_wl_flush(g_wl_display);
    }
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
