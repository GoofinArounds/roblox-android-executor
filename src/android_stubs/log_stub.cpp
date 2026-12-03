// Phase 1 - stub: liblog.so (Android framework gap shim).
// UNVERIFIED: minimal stand-in of the Android __android_log* surface used by
//   libroblox.so; live validation pending.
//
// Phase 1.8b - log forwarding to stderr with priority/tag formatting so
// abort-time diagnostics are visible.

#include <stdarg.h>
#include <stdio.h>

// Priority letters matching Android's android/log.h
static inline char prio_letter(int prio) {
    switch (prio) {
        case 2:  return 'V';  // ANDROID_LOG_VERBOSE
        case 3:  return 'D';  // ANDROID_LOG_DEBUG
        case 4:  return 'I';  // ANDROID_LOG_INFO
        case 5:  return 'W';  // ANDROID_LOG_WARN
        case 6:  return 'E';  // ANDROID_LOG_ERROR
        case 7:  return 'F';  // ANDROID_LOG_FATAL
        case 8:  return 'A';  // ANDROID_LOG_SILENT (assert)
        default: return '?';
    }
}

extern "C" int __android_log_print(int prio, const char* tag, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    fprintf(stderr, "[liblog] %c %s: ", prio_letter(prio), tag ? tag : "");
    vfprintf(stderr, fmt, ap);
    fprintf(stderr, "\n");
    va_end(ap);
    return 0;
}

extern "C" int __android_log_write(int prio, const char* tag, const char* text) {
    fprintf(stderr, "[liblog] %c %s: %s\n", prio_letter(prio), tag ? tag : "", text ? text : "");
    return 0;
}

extern "C" int __android_log_vprint(int prio, const char* tag, const char* fmt, va_list ap) {
    fprintf(stderr, "[liblog] %c %s: ", prio_letter(prio), tag ? tag : "");
    vfprintf(stderr, fmt, ap);
    fprintf(stderr, "\n");
    return 0;
}

extern "C" void __android_log_assert(const char* cond, const char* tag, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    fprintf(stderr, "[libc-assert] %s:%s: ", tag ? tag : "", cond ? cond : "");
    vfprintf(stderr, fmt, ap);
    fprintf(stderr, "\n");
    va_end(ap);
    // Do NOT abort here; the caller expects to call abort() itself.
}

extern "C" int __android_log_buf_write(int prio, int /*buf_id*/, const char* tag, const char* text) {
    // buf_id is ignored; we write to stderr.
    return __android_log_write(prio, tag, text);
}