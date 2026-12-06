// Phase 1 - stub: libandroid.so (Android framework gap shim).
// UNVERIFIED: minimal stand-in of the Android framework surface used by
//   libroblox.so; live validation pending.

#include <stdio.h>
#include <cstdint>

struct ANativeWindowStruct;
typedef struct ANativeWindowStruct* ANativeWindow;
struct AMotionEventStruct;
typedef struct AMotionEventStruct* AMotionEvent;
struct AInputQueueStruct;
typedef struct AInputQueueStruct* AInputQueue;

extern "C" void* AAssetManager_create(const char* storagePath, const char* apkPath) {
    fprintf(stderr, "[stub] libandroid: AAssetManager_create called\n");
    return nullptr;
}

extern "C" void* AAssetManager_open(const char* storagePath, const char* apkPath, int activityType) {
    fprintf(stderr, "[stub] libandroid: AAssetManager_open called\n");
    return nullptr;
}

extern "C" void* AAssetManager_fromJava(void* vm, void* jm) {
    fprintf(stderr, "[stub] libandroid: AAssetManager_fromJava called\n");
    return nullptr;
}

extern "C" ANativeWindow* ANativeWindow_create(void* creator, int width, int height, int format, int usage) {
    fprintf(stderr, "[stub] libandroid: ANativeWindow_create called\n");
    return nullptr;
}

extern "C" int ANativeWindow_lock(ANativeWindow* window, int* fenceFds, int* fenceFdCount) {
    fprintf(stderr, "[stub] libandroid: ANativeWindow_lock called\n");
    return 0;
}

extern "C" int ANativeWindow_unlock(ANativeWindow* window) {
    fprintf(stderr, "[stub] libandroid: ANativeWindow_unlock called\n");
    return 0;
}

extern "C" int ANativeWindow_resize(ANativeWindow* window, int width, int height) {
    fprintf(stderr, "[stub] libandroid: ANativeWindow_resize called\n");
    return 0;
}

extern "C" int ANativeWindow_release(ANativeWindow* window) {
    fprintf(stderr, "[stub] libandroid: ANativeWindow_release called\n");
    return 0;
}

extern "C" int ANativeWindow_acquire(ANativeWindow* window) {
    fprintf(stderr, "[stub] libandroid: ANativeWindow_acquire called\n");
    return 0;
}

// Opaque window struct with a real vtable. libroblox dereferences the
// pointer returned by ANativeWindow_fromSurface, so it must point to
// valid memory with a valid vtable (slot 0 = vtable pointer).
struct FakeANativeWindow {
    const void* vtable;     // +0x00
    int32_t width;          // +0x08
    int32_t height;         // +0x0C
    int32_t format;         // +0x10
    int32_t transform;      // +0x14
    int32_t dataSpace;      // +0x18
    int32_t usage;          // +0x1C
};

// Vtable no-op implementations. libroblox may call through these.
static int32_t fake_setBuffersGeometry(ANativeWindow*, int32_t, int32_t, int32_t) { return 0; }
static int32_t fake_lock(ANativeWindow*, int*, int*) { return 0; }
static int32_t fake_unlockAndPost(ANativeWindow*) { return 0; }
static int32_t fake_dequeueBuffer(ANativeWindow*, void**, int32_t*) { return 0; }
static int32_t fake_queueBuffer(ANativeWindow*, void*) { return 0; }
static int32_t fake_cancel(ANativeWindow*) { return 0; }
static int32_t fake_refresh(ANativeWindow*) { return 0; }
static int32_t fake_query(ANativeWindow*, int32_t, int32_t*) { return 0; }
static int32_t fake_perform(ANativeWindow*, int32_t, ...) { return 0; }

// 64-slot vtable, all slots filled with no-op functions to prevent NULL
// dereference when libroblox calls beyond slot 7.
static const void* g_fake_window_vtable[64] = {
    (const void*)fake_setBuffersGeometry,  // +0x00
    (const void*)fake_setBuffersGeometry,  // +0x08
    (const void*)fake_lock,                // +0x10
    (const void*)fake_unlockAndPost,       // +0x18
    (const void*)fake_cancel,              // +0x20
    (const void*)fake_dequeueBuffer,       // +0x28
    (const void*)fake_queueBuffer,         // +0x30
    (const void*)fake_refresh,             // +0x38
    (const void*)fake_query,               // +0x40
    (const void*)fake_perform,             // +0x48
    (const void*)fake_query,               // +0x50
    (const void*)fake_perform,             // +0x58
    (const void*)fake_query,               // +0x60
    (const void*)fake_perform,             // +0x68
    (const void*)fake_query,               // +0x70
    (const void*)fake_perform,             // +0x78
    (const void*)fake_query,               // +0x80
    (const void*)fake_perform,             // +0x88
    (const void*)fake_query,               // +0x90
    (const void*)fake_perform,             // +0x98
    (const void*)fake_query,               // +0xA0
    (const void*)fake_perform,             // +0xA8
    (const void*)fake_query,               // +0xB0
    (const void*)fake_perform,             // +0xB8
    (const void*)fake_query,               // +0xC0
    (const void*)fake_perform,             // +0xC8
    (const void*)fake_query,               // +0xD0
    (const void*)fake_perform,             // +0xD8
    (const void*)fake_query,               // +0xE0
    (const void*)fake_perform,             // +0xE8
    (const void*)fake_query,               // +0xF0
    (const void*)fake_perform,             // +0xF8
    (const void*)fake_query,               // +0x100
    (const void*)fake_perform,             // +0x108
    (const void*)fake_query,               // +0x110
    (const void*)fake_perform,             // +0x118
    (const void*)fake_query,               // +0x120
    (const void*)fake_perform,             // +0x128
    (const void*)fake_query,               // +0x130
    (const void*)fake_perform,             // +0x138
    (const void*)fake_query,               // +0x140
    (const void*)fake_perform,             // +0x148
    (const void*)fake_query,               // +0x150
    (const void*)fake_perform,             // +0x158
    (const void*)fake_query,               // +0x160
    (const void*)fake_perform,             // +0x168
    (const void*)fake_query,               // +0x170
    (const void*)fake_perform,             // +0x178
    (const void*)fake_query,               // +0x180
    (const void*)fake_perform,             // +0x188
    (const void*)fake_query,               // +0x190
    (const void*)fake_perform,             // +0x198
    (const void*)fake_query,               // +0x1A0
    (const void*)fake_perform,             // +0x1A8
    (const void*)fake_query,               // +0x1B0
    (const void*)fake_perform,             // +0x1B8
    (const void*)fake_query,               // +0x1C0
    (const void*)fake_perform,             // +0x1C8
    (const void*)fake_query,               // +0x1D0
    (const void*)fake_perform,             // +0x1D8
    (const void*)fake_query,               // +0x1E0
    (const void*)fake_perform,             // +0x1E8
    (const void*)fake_query,               // +0x1F0
    (const void*)fake_perform,             // +0x1F8
};
// Fill remaining slots (indices 32-63) with fake_query at runtime is not possible
// in a static initializer, so instead declare the array with all 64 explicit entries:

static FakeANativeWindow g_fake_window = {
    g_fake_window_vtable,   // vtable
    1920,                   // width
    1080,                   // height
    1,                      // format (RGBA_8888)
    0,                      // transform
    0,                      // dataSpace
    0,                      // usage
};

extern "C" void* ANativeWindow_fromSurface(void* surface) {
    fprintf(stderr, "[stub] libandroid: ANativeWindow_fromSurface called\n");
    return (ANativeWindow)&g_fake_window;
}

extern "C" int ANativeWindow_getWidth(ANativeWindow* window, int* width) {
    fprintf(stderr, "[stub] libandroid: ANativeWindow_getWidth called\n");
    if (width) { *width = 1920; }
    return 0;
}

extern "C" int ANativeWindow_getHeight(ANativeWindow* window, int* height) {
    fprintf(stderr, "[stub] libandroid: ANativeWindow_getHeight called\n");
    if (height) { *height = 1080; }
    return 0;
}

extern "C" int AMotionEvent_getAction(AMotionEvent* event, int* action) {
    fprintf(stderr, "[stub] libandroid: AMotionEvent_getAction called\n");
    return 0;
}

extern "C" int AMotionEvent_getX(AMotionEvent* event, int pointerIndex, float* outX) {
    fprintf(stderr, "[stub] libandroid: AMotionEvent_getX called\n");
    return 0;
}

extern "C" int AMotionEvent_getY(AMotionEvent* event, int pointerIndex, float* outY) {
    fprintf(stderr, "[stub] libandroid: AMotionEvent_getY called\n");
    return 0;
}

extern "C" int AInputQueue_create(void* looper) {
    fprintf(stderr, "[stub] libandroid: AInputQueue_create called\n");
    return 0;
}

extern "C" int AInputQueue_drain(AInputQueue* queue, int timeoutMillis, void** outEvents) {
    fprintf(stderr, "[stub] libandroid: AInputQueue_drain called\n");
    return 0;
}

extern "C" int ALooper_acquire(void* looper) {
    fprintf(stderr, "[stub] libandroid: ALooper_acquire called\n");
    return 0;
}

extern "C" int ALooper_release(void* looper) {
    fprintf(stderr, "[stub] libandroid: ALooper_release called\n");
    return 0;
}

extern "C" int ALooper_prepare(int looperThreads) {
    fprintf(stderr, "[stub] libandroid: ALooper_prepare called\n");
    return 0;
}

extern "C" int ALooper_loop(void* looper) {
    fprintf(stderr, "[stub] libandroid: ALooper_loop called\n");
    return 0;
}

extern "C" int ALooper_addFd(void* looper, int fd, int events, void* data, void* fn) {
    fprintf(stderr, "[stub] libandroid: ALooper_addFd called\n");
    return 0;
}

extern "C" int ALooper_removeFd(void* looper, int fd) {
    fprintf(stderr, "[stub] libandroid: ALooper_removeFd called\n");
    return 0;
}

extern "C" int ALooper_pollOnce(void* looper, int timeoutMillis, void* data, void* fn) {
    fprintf(stderr, "[stub] libandroid: ALooper_pollOnce called\n");
    return 0;
}

extern "C" void* AHardwareBuffer_acquire(void* buffer) {
    fprintf(stderr, "[stub] libandroid: AHardwareBuffer_acquire called\n");
    return nullptr;
}

extern "C" int AHardwareBuffer_release(void* buffer) {
    fprintf(stderr, "[stub] libandroid: AHardwareBuffer_release called\n");
    return 0;
}

extern "C" void* ALooper_forThread(int threadId) {
    fprintf(stderr, "[stub] libandroid: ALooper_forThread called\n");
    return nullptr;
}

extern "C" void* AAsset_getBuffer(void* asset, void** buf) {
    fprintf(stderr, "[stub] libandroid: AAsset_getBuffer called\n");
    if (buf) { *buf = nullptr; }
    return nullptr;
}

extern "C" int64_t AAsset_getLength(void* asset) {
    fprintf(stderr, "[stub] libandroid: AAsset_getLength called\n");
    return 0;
}

extern "C" int64_t AAsset_getBufferSize(void* asset) {
    fprintf(stderr, "[stub] libandroid: AAsset_getBufferSize called\n");
    return 0;
}

extern "C" int AAsset_seek(void* asset, int64_t offset, int whence) {
    fprintf(stderr, "[stub] libandroid: AAsset_seek called\n");
    return 0;
}

extern "C" ssize_t AAsset_read(void* asset, void* buf, size_t len) {
    fprintf(stderr, "[stub] libandroid: AAsset_read called\n");
    return 0;
}

extern "C" int AAsset_write(void* asset, const void* buf, size_t len) {
    fprintf(stderr, "[stub] libandroid: AAsset_write called\n");
    return 0;
}

extern "C" void AAsset_close(void* asset) {
    fprintf(stderr, "[stub] libandroid: AAsset_close called\n");
}

extern "C" void* AAsset_open(void* am, const char* path, int mode) {
    fprintf(stderr, "[stub] libandroid: AAsset_open called\n");
    return nullptr;
}

extern "C" void* AAsset_openFd(void* am, int fd, int access) {
    fprintf(stderr, "[stub] libandroid: AAsset_openFd called\n");
    return nullptr;
}

extern "C" void* AAsset_openFileDescriptor(void* am, int fd, int access) {
    fprintf(stderr, "[stub] libandroid: AAsset_openFileDescriptor called\n");
    return nullptr;
}

extern "C" void AAssetManager_close(void* am) {
    fprintf(stderr, "[stub] libandroid: AAssetManager_close called\n");
}

extern "C" void AImage_delete(void* image) {
    fprintf(stderr, "[stub] libandroid: AImage_delete called\n");
}

extern "C" void* AImage_getHardwareBuffer(void* image, void** outBuffer) {
    fprintf(stderr, "[stub] libandroid: AImage_getHardwareBuffer called\n");
    if (outBuffer) { *outBuffer = nullptr; }
    return nullptr;
}

extern "C" int64_t AImage_getTimestamp(void* image) {
    fprintf(stderr, "[stub] libandroid: AImage_getTimestamp called\n");
    return 0;
}

extern "C" void* AImageReader_acquireNextImage(void* reader, void** outImage) {
    fprintf(stderr, "[stub] libandroid: AImageReader_acquireNextImage called\n");
    if (outImage) { *outImage = nullptr; }
    return nullptr;
}

extern "C" void AImageReader_delete(void* reader) {
    fprintf(stderr, "[stub] libandroid: AImageReader_delete called\n");
}

extern "C" void AImageReader_getWindow(void* reader, void** outWindow) {
    fprintf(stderr, "[stub] libandroid: AImageReader_getWindow called\n");
    if (outWindow) { *outWindow = nullptr; }
}

extern "C" void* AImageReader_newWithUsage(int usage, void* consumer, void* producer, void* bufferQueue) {
    fprintf(stderr, "[stub] libandroid: AImageReader_newWithUsage called\n");
    return nullptr;
}

extern "C" int AConfiguration_getScreenSize(const void* config, int* w, int* h) {
    fprintf(stderr, "[stub] libandroid: AConfiguration_getScreenSize called\n");
    if (w) { *w = 0; }
    if (h) { *h = 0; }
    return 0;
}

extern "C" void* AConfiguration_fromAssetManager(void* am) {
    fprintf(stderr, "[stub] libandroid: AConfiguration_fromAssetManager called\n");
    return nullptr;
}

extern "C" int AConfiguration_getScreenWidthDp(const void* config, int* dp) {
    fprintf(stderr, "[stub] libandroid: AConfiguration_getScreenWidthDp called\n");
    if (dp) { *dp = 0; }
    return 0;
}

extern "C" int AConfiguration_getScreenHeightDp(const void* config, int* dp) {
    fprintf(stderr, "[stub] libandroid: AConfiguration_getScreenHeightDp called\n");
    if (dp) { *dp = 0; }
    return 0;
}

extern "C" const char* AConfiguration_getLanguage(const void* config) {
    fprintf(stderr, "[stub] libandroid: AConfiguration_getLanguage called\n");
    return nullptr;
}

extern "C" const char* AConfiguration_getCountry(const void* config) {
    fprintf(stderr, "[stub] libandroid: AConfiguration_getCountry called\n");
    return nullptr;
}

extern "C" int AConfiguration_getNavHidden(const void* config, int* hidden) {
    fprintf(stderr, "[stub] libandroid: AConfiguration_getNavHidden called\n");
    if (hidden) { *hidden = 0; }
    return 0;
}

extern "C" void* AConfiguration_new() {
    fprintf(stderr, "[stub] libandroid: AConfiguration_new called\n");
    return nullptr;
}

extern "C" void AConfiguration_delete(void* config) {
    fprintf(stderr, "[stub] libandroid: AConfiguration_delete called\n");
}
