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

// Token range for windows (disjoint from 1.9's other token ranges 0x7000-0x7400)
static constexpr uintptr_t kNativeWindowToken = 0x75000000ULL;

extern "C" void* ANativeWindow_fromSurface(void* surface) {
    fprintf(stderr, "[stub] libandroid: ANativeWindow_fromSurface called\n");
    return (ANativeWindow)kNativeWindowToken;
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
