// Phase 1 - stub: libmediandk.so (Android framework gap shim).
// UNVERIFIED: minimal stand-in of the MediaNdk surface used by libroblox.so;
//   live validation pending.
//
// Phase 1.8 added the AMEDIAFORMAT_KEY_* data imports. Values are copied
// verbatim from AOSP:
//   frameworks/av/media/ndk/NdkMediaFormat.cpp  (android-ndk r28c, API 21+)
// and declared by frameworks/av/media/ndk/include/media/NdkMediaFormat.h as
//   extern const char* AMEDIAFORMAT_KEY_MIME;
// i.e. a writable pointer-to-const-char, eight bytes wide on x86-64. The
// definitions below match that exactly (no invented strings, no zero fill).

#include <stdarg.h>
#include <stdio.h>
#include <cstdint>

extern "C" int AMediaCodec_configure(void* codec, void* format, const void* config, int isEncoder) {
    fprintf(stderr, "[stub] libmediandk: AMediaCodec_configure called\n");
    return 0;
}

extern "C" void* AMediaCodec_createCodecByName(const char* name, int type) {
    fprintf(stderr, "[stub] libmediandk: AMediaCodec_createCodecByName called\n");
    return nullptr;
}

extern "C" void* AMediaCodec_createDecoderByType(const char* mime, int flags) {
    fprintf(stderr, "[stub] libmediandk: AMediaCodec_createDecoderByType called\n");
    return nullptr;
}

extern "C" void* AMediaCodec_createEncoderByType(const char* mime, int flags) {
    fprintf(stderr, "[stub] libmediandk: AMediaCodec_createEncoderByType called\n");
    return nullptr;
}

extern "C" int AMediaCodec_delete(void* codec) {
    fprintf(stderr, "[stub] libmediandk: AMediaCodec_delete called\n");
    return 0;
}

extern "C" int AMediaCodec_dequeueInputBuffer(void* codec, int64_t timeoutUs, int* outBufferIndex) {
    fprintf(stderr, "[stub] libmediandk: AMediaCodec_dequeueInputBuffer called\n");
    if (outBufferIndex) { *outBufferIndex = -1; }
    return -1;
}

extern "C" int AMediaCodec_dequeueOutputBuffer(void* codec, int index, void* outBuffer, int64_t timeoutUs, int* outBufferIndex) {
    fprintf(stderr, "[stub] libmediandk: AMediaCodec_dequeueOutputBuffer called\n");
    if (outBufferIndex) { *outBufferIndex = -1; }
    return -1;
}

extern "C" int AMediaCodec_flush(void* codec, int flushFlag) {
    fprintf(stderr, "[stub] libmediandk: AMediaCodec_flush called\n");
    return 0;
}

extern "C" int AMediaCodec_getInputBuffer(void* codec, int index, void** outBuffer, int* outSize) {
    fprintf(stderr, "[stub] libmediandk: AMediaCodec_getInputBuffer called\n");
    if (outBuffer) { *outBuffer = nullptr; }
    if (outSize) { *outSize = 0; }
    return 0;
}

extern "C" int AMediaCodec_getOutputBuffer(void* codec, int index, void** outBuffer, int* outSize) {
    fprintf(stderr, "[stub] libmediandk: AMediaCodec_getOutputBuffer called\n");
    if (outBuffer) { *outBuffer = nullptr; }
    if (outSize) { *outSize = 0; }
    return 0;
}

extern "C" int AMediaCodec_getOutputFormat(void* codec, void** outFormat) {
    fprintf(stderr, "[stub] libmediandk: AMediaCodec_getOutputFormat called\n");
    if (outFormat) { *outFormat = nullptr; }
    return 0;
}

extern "C" int AMediaCodec_queueInputBuffer(void* codec, int64_t ptsUs, int flags, const void* data, void* buffer) {
    fprintf(stderr, "[stub] libmediandk: AMediaCodec_queueInputBuffer called\n");
    return 0;
}

extern "C" int AMediaCodec_releaseOutputBuffer(void* codec, int index, int releaseSync) {
    fprintf(stderr, "[stub] libmediandk: AMediaCodec_releaseOutputBuffer called\n");
    return 0;
}

extern "C" int AMediaCodec_start(void* codec) {
    fprintf(stderr, "[stub] libmediandk: AMediaCodec_start called\n");
    return 0;
}

extern "C" int AMediaCodec_stop(void* codec) {
    fprintf(stderr, "[stub] libmediandk: AMediaCodec_stop called\n");
    return 0;
}

extern "C" void AMediaFormat_delete(void* format) {
    fprintf(stderr, "[stub] libmediandk: AMediaFormat_delete called\n");
}

extern "C" int AMediaFormat_getBuffer(void* format, const char* name, void** outBuffer) {
    fprintf(stderr, "[stub] libmediandk: AMediaFormat_getBuffer called\n");
    if (outBuffer) { *outBuffer = nullptr; }
    return 0;
}

extern "C" int AMediaFormat_getInt32(void* format, const char* name, int* outValue) {
    fprintf(stderr, "[stub] libmediandk: AMediaFormat_getInt32 called\n");
    if (outValue) { *outValue = 0; }
    return 0;
}

extern "C" void* AMediaFormat_new(void* format) {
    fprintf(stderr, "[stub] libmediandk: AMediaFormat_new called\n");
    return nullptr;
}

extern "C" int AMediaFormat_setBuffer(void* format, const char* name, void* value) {
    fprintf(stderr, "[stub] libmediandk: AMediaFormat_setBuffer called\n");
    return 0;
}

extern "C" int AMediaFormat_setFloat(void* format, const char* name, float value) {
    fprintf(stderr, "[stub] libmediandk: AMediaFormat_setFloat called\n");
    return 0;
}

extern "C" int AMediaFormat_setInt32(void* format, const char* name, int value) {
    fprintf(stderr, "[stub] libmediandk: AMediaFormat_setInt32 called\n");
    return 0;
}

extern "C" int AMediaFormat_setString(void* format, const char* name, const char* value) {
    fprintf(stderr, "[stub] libmediandk: AMediaFormat_setString called\n");
    return 0;
}

extern "C" void* AMediaFormat_toString(void* format) {
    fprintf(stderr, "[stub] libmediandk: AMediaFormat_toString called\n");
    return nullptr;
}

// ---------------------------------------------------------------------------
// AMEDIAFORMAT_KEY_* data imports (Phase 1.8)
//
// These are OBJECT imports, not functions: they only became reachable once the
// Phase 1.7 unpack fix let glibc process GLOB_DAT relocations. libroblox passes
// the pointer to AMediaFormat_set*/get* calls, so the *value* matters — a NULL
// or empty string would silently change the format keys it asks for.
//
// Source of truth (literal strings, byte for byte):
//   AOSP frameworks/av/media/ndk/NdkMediaFormat.cpp
//   NDK r28c, symbols introduced in API 21.
// Verified against the AOSP tree, not recalled.
// ---------------------------------------------------------------------------
extern "C" {
const char* AMEDIAFORMAT_KEY_BIT_RATE = "bitrate";
const char* AMEDIAFORMAT_KEY_CHANNEL_COUNT = "channel-count";
const char* AMEDIAFORMAT_KEY_COLOR_FORMAT = "color-format";
const char* AMEDIAFORMAT_KEY_FRAME_RATE = "frame-rate";
const char* AMEDIAFORMAT_KEY_HEIGHT = "height";
const char* AMEDIAFORMAT_KEY_I_FRAME_INTERVAL = "i-frame-interval";
const char* AMEDIAFORMAT_KEY_MIME = "mime";
const char* AMEDIAFORMAT_KEY_SAMPLE_RATE = "sample-rate";
const char* AMEDIAFORMAT_KEY_STRIDE = "stride";
const char* AMEDIAFORMAT_KEY_WIDTH = "width";
}
