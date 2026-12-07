#ifndef WAYLAND_EGL_H_STUB
#define WAYLAND_EGL_H_STUB

// Stub header for wayland-egl.h — minimal type only.
struct wl_egl_window;

struct wl_egl_window* wl_egl_window_create(struct wl_surface* surface, int width, int height);
void wl_egl_window_destroy(struct wl_egl_window* window);
void wl_egl_window_resize(struct wl_egl_window* window, int width, int height, int dx, int dy);

#endif // WAYLAND_EGL_H_STUB
