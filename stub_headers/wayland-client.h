#ifndef WAYLAND_CLIENT_H_STUB
#define WAYLAND_CLIENT_H_STUB

// Stub header for wayland-client.h — minimal types only.
// The headless EGL provider references wl_display opaquely.

struct wl_display;
struct wl_registry;
struct wl_compositor;
struct wl_surface;

struct wl_message {
    const char* name;
    const char* signature;
    const struct wl_interface** types;
};

struct wl_interface {
    const char* name;
    int version;
    int method_count;
    const struct wl_message* methods;
    int event_count;
    const struct wl_message* events;
};

struct wl_registry_listener {
    void (*global)(void* data, struct wl_registry* registry, uint32_t id, const char* interface, uint32_t version);
    void (*global_remove)(void* data, struct wl_registry* registry, uint32_t id);
};

typedef void (*wl_dispatch_func_t)(void);

struct wl_display* wl_display_connect(const char* name);
void wl_display_disconnect(struct wl_display* display);
int wl_display_dispatch(struct wl_display* display);
int wl_display_get_fd(struct wl_display* display);

struct wl_registry* wl_display_get_registry(struct wl_display* display);
void wl_registry_destroy(struct wl_registry* registry);

struct wl_compositor* wl_registry_bind(struct wl_registry* registry, uint32_t name, const void* interface, uint32_t version);
struct wl_surface* wl_compositor_create_surface(struct wl_compositor* compositor);
void wl_surface_destroy(struct wl_surface* surface);

#endif // WAYLAND_CLIENT_H_STUB
