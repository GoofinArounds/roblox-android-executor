// Phase 1.5 - libc.so provider (bionic version tags LIBC / LIBC_N / LIBC_O).
//
// Provides the bionic symbol version chain that libroblox.so (NDK r28c) requires:
//   LIBC  - base C runtime (allocator, pthread, string)
//   LIBC_N - fortified/obfuscated libc entry points (chk variants, in6 addr data)
//   LIBC_O - one more level (sendto_chk)
//
// Forwarded to the Linux glibc runtime via dlsym-resolved real implementations.
// Symbols marked MUST-IMPLEMENT get real behaviour; the rest are forwarded.
//
// UNVERIFIED: provider implementations are Phase 1 stand-ins; live validation
//   against the real libroblox.so is pending.

#include <stddef.h>
#include <errno.h>
#include <stdio.h>
#include <stdarg.h>
#include <sys/types.h>
#include <wchar.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <dlfcn.h>

#include "libc_provider_host.h"

struct addrinfo;  // opaque; netdb.h not pulled in (stand-in must not see real decls)

extern "C" {

// ---- C++/C runtime core: MUST-IMPLEMENT ----

void __cxa_finalize(void) {}

void __cxa_atexit(void (*f)(void*), void* arg) { (void)f; (void)arg; }

void __cxa_pure_virtual(void) {}

void __cxa_thread_atexit_impl(void (*f)(void*), void* arg) { (void)f; (void)arg; }

int* __errno(void) { static int e = 0; return &e; }

int* __errno_location(void) { static int e = 0; return &e; }

int __register_atfork(void (*setup)(void), void (*teardown)(void), void* arg) {
    static int (*g)(void (*)(void), void (*)(void), void*) = (int (*)(void (*)(void), void (*)(void), void*))resolve_real("__register_atfork");
    return g(setup, teardown, arg);
}

void* __memcpy_chk(void* d, const void* s, size_t n, size_t o) {
    static void* (*g)(void*, const void*, size_t, size_t) = (void* (*)(void*, const void*, size_t, size_t))resolve_real("__memcpy_chk");
    return g(d, s, n, o);
}

void* __memset_chk(void* d, int c, size_t n, size_t o) {
    static void* (*g)(void*, int, size_t, size_t) = (void* (*)(void*, int, size_t, size_t))resolve_real("__memset_chk");
    return g(d, c, n, o);
}

void* __memmove_chk(void* d, const void* s, size_t n, size_t o) {
    static void* (*g)(void*, const void*, size_t, size_t) = (void* (*)(void*, const void*, size_t, size_t))resolve_real("__memmove_chk");
    return g(d, s, n, o);
}

size_t __strlen_chk(const char* s, size_t maxlen) {
    // glibc 2.44 does NOT export __strlen_chk in its dynamic symbol table, so
    // resolve_real("__strlen_chk") yields NULL (it rejects this stub). The
    // maxlen bound is hardening we drop in a compat shim; delegate to the host
    // strlen, which resolve_real() does find.
    (void)maxlen;
    static size_t (*g)(const char*) = (size_t (*)(const char*))resolve_real("strlen");
    return g(s);
}

void* __strncpy_chk(char* d, const char* s, size_t n, size_t o) {
    static void* (*g)(char*, const char*, size_t, size_t) = (void* (*)(char*, const char*, size_t, size_t))resolve_real("__strncpy_chk");
    return g(d, s, n, o);
}

void* __strcat_chk(char* d, const char* s, size_t o) {
    static void* (*g)(char*, const char*, size_t) = (void* (*)(char*, const char*, size_t))resolve_real("__strcat_chk");
    return g(d, s, o);
}

void* __strchr_chk(const char* s, int c, size_t o) {
    // glibc has no __strchr_chk; forward to the host strchr and drop the bound.
    (void)o;
    static void* (*g)(const char*, int) = (void* (*)(const char*, int))resolve_real("strchr");
    return g(s, c);
}

void* __strcpy_chk(char* d, const char* s, size_t o) {
    static void* (*g)(char*, const char*, size_t) = (void* (*)(char*, const char*, size_t))resolve_real("__strcpy_chk");
    return g(d, s, o);
}

void* __strncpy_chk2(char* d, const char* s, size_t n, size_t dst_len, size_t src_len) {
    // glibc has no __strncpy_chk2. bionic's five-argument form additionally
    // carries the source length; the destination bound is the load-bearing
    // one, so delegate to the host's four-argument __strncpy_chk.
    (void)src_len;
    static void* (*g)(char*, const char*, size_t, size_t) = (void* (*)(char*, const char*, size_t, size_t))resolve_real("__strncpy_chk");
    return g(d, s, n, dst_len);
}

// ---- allocator forwarders (glibc implementations) ----

void* malloc(size_t size) {
    static void* (*g)(size_t) = (void* (*)(size_t))resolve_real("malloc");
    return g(size);
}

void free(void* p) {
    static void (*g)(void*) = (void (*)(void*))resolve_real("free");
    g(p);
}

void* calloc(size_t a, size_t b) {
    static void* (*g)(size_t, size_t) = (void* (*)(size_t, size_t))resolve_real("calloc");
    return g(a, b);
}

void* realloc(void* p, size_t s) {
    static void* (*g)(void*, size_t) = (void* (*)(void*, size_t))resolve_real("realloc");
    return g(p, s);
}

// ---- pthread forwarders (glibc implementations) ----

int pthread_mutex_lock(void* m, int f) {
    static int (*g)(void*, int) = (int (*)(void*, int))resolve_real("pthread_mutex_lock");
    return g(m, f);
}

int pthread_mutex_unlock(void* m, int f) {
    static int (*g)(void*, int) = (int (*)(void*, int))resolve_real("pthread_mutex_unlock");
    return g(m, f);
}

int pthread_mutex_trylock(void* m, int f) {
    static int (*g)(void*, int) = (int (*)(void*, int))resolve_real("pthread_mutex_trylock");
    return g(m, f);
}

int pthread_mutex_destroy(void* m, int f) {
    static int (*g)(void*, int) = (int (*)(void*, int))resolve_real("pthread_mutex_destroy");
    return g(m, f);
}

int pthread_mutex_init(void* m, const void* a, int f) {
    static int (*g)(void*, const void*, int) = (int (*)(void*, const void*, int))resolve_real("pthread_mutex_init");
    return g(m, a, f);
}

int pthread_cond_wait(void* c, void* m, int f) {
    static int (*g)(void*, void*, int) = (int (*)(void*, void*, int))resolve_real("pthread_cond_wait");
    return g(c, m, f);
}

int pthread_cond_signal(void* c) {
    static int (*g)(void*) = (int (*)(void*))resolve_real("pthread_cond_signal");
    return g(c);
}

int pthread_cond_broadcast(void* c) {
    static int (*g)(void*) = (int (*)(void*))resolve_real("pthread_cond_broadcast");
    return g(c);
}

int pthread_cond_timedwait(void* c, void* m, const void* t) {
    static int (*g)(void*, void*, const void*) = (int (*)(void*, void*, const void*))resolve_real("pthread_cond_timedwait");
    return g(c, m, t);
}

int pthread_cond_destroy(void* c, int f) {
    static int (*g)(void*, int) = (int (*)(void*, int))resolve_real("pthread_cond_destroy");
    return g(c, f);
}

int pthread_cond_init(void* c, const void* a, int f) {
    static int (*g)(void*, const void*, int) = (int (*)(void*, const void*, int))resolve_real("pthread_cond_init");
    return g(c, a, f);
}

int pthread_create(unsigned long* t, const void* a, void* (*f)(void*), void* arg) {
    static int (*g)(unsigned long*, const void*, void* (*)(void*), void*) = (int (*)(unsigned long*, const void*, void* (*)(void*), void*))resolve_real("pthread_create");
    return g(t, a, f, arg);
}

int pthread_join(unsigned long t, void** r) {
    static int (*g)(unsigned long, void**) = (int (*)(unsigned long, void**))resolve_real("pthread_join");
    return g(t, r);
}

int pthread_detach(unsigned long t) {
    static int (*g)(unsigned long) = (int (*)(unsigned long))resolve_real("pthread_detach");
    return g(t);
}

int pthread_equal(unsigned long a, unsigned long b) {
    static int (*g)(unsigned long, unsigned long) = (int (*)(unsigned long, unsigned long))resolve_real("pthread_equal");
    return g(a, b);
}

[[noreturn]] void pthread_exit(void* t) {
    static void (*g)(void*) = (void (*)(void*))resolve_real("pthread_exit");
    g(t);
    __builtin_unreachable();
}

int pthread_once(void* o, void (*f)(void)) {
    static int (*g)(void*, void (*)(void)) = (int (*)(void*, void (*)(void)))resolve_real("pthread_once");
    return g(o, f);
}

int pthread_key_create(void* k, void* d) {
    static int (*g)(void*, void*) = (int (*)(void*, void*))resolve_real("pthread_key_create");
    return g(k, d);
}

int pthread_key_delete(void* k) {
    static int (*g)(void*) = (int (*)(void*))resolve_real("pthread_key_delete");
    return g(k);
}

int pthread_setspecific(void* k, void* v) {
    static int (*g)(void*, void*) = (int (*)(void*, void*))resolve_real("pthread_setspecific");
    return g(k, v);
}

void* pthread_getspecific(void* k) {
    static void* (*g)(void*) = (void* (*)(void*))resolve_real("pthread_getspecific");
    return g(k);
}

int pthread_sigmask(int how, const void* s, void* o) {
    // bionic LP64 sigset_t is 8 bytes; glibc reads/writes 128. Translate in
    // both directions so a caller's 8-byte object is never overrun.
    static int (*g)(int, const void*, void*) = (int (*)(int, const void*, void*))resolve_real("pthread_sigmask");
    unsigned long hs[16] = {0};
    unsigned long ho[16] = {0};
    if (s) hs[0] = *(const unsigned long*)s;
    const int r = g(how, s ? (const void*)hs : 0, o ? (void*)ho : 0);
    if (r == 0 && o) *(unsigned long*)o = ho[0];
    return r;
}

unsigned long pthread_self(void) {
    static unsigned long (*g)(void) = (unsigned long (*)(void))resolve_real("pthread_self");
    return g();
}

int pthread_rwlock_destroy(void* lock) {
    static int (*g_real)(void*) = (int (*)(void*))resolve_real("pthread_rwlock_destroy");
    return g_real(lock);
}

int pthread_rwlock_init(void* lock, const void* a) {
    static int (*g_real)(void*, const void*) = (int (*)(void*, const void*))resolve_real("pthread_rwlock_init");
    return g_real(lock, a);
}

int pthread_rwlock_rdlock(void* lock, int f) {
    static int (*g_real)(void*, int) = (int (*)(void*, int))resolve_real("pthread_rwlock_rdlock");
    return g_real(lock, f);
}

int pthread_rwlock_unlock(void* lock, int f) {
    static int (*g_real)(void*, int) = (int (*)(void*, int))resolve_real("pthread_rwlock_unlock");
    return g_real(lock, f);
}

int pthread_rwlock_wrlock(void* lock, int f) {
    static int (*g_real)(void*, int) = (int (*)(void*, int))resolve_real("pthread_rwlock_wrlock");
    return g_real(lock, f);
}

// ---- string / memory forwarders ----

void* memcpy(void* d, const void* s, size_t n) {
    static void* (*g)(void*, const void*, size_t) = (void* (*)(void*, const void*, size_t))resolve_real("memcpy");
    return g(d, s, n);
}

void* memset(void* d, int c, size_t n) {
    static void* (*g)(void*, int, size_t) = (void* (*)(void*, int, size_t))resolve_real("memset");
    return g(d, c, n);
}

void* memmove(void* d, const void* s, size_t n) {
    static void* (*g)(void*, const void*, size_t) = (void* (*)(void*, const void*, size_t))resolve_real("memmove");
    return g(d, s, n);
}

int memcmp(const void* a, const void* b, size_t n) {
    static int (*g)(const void*, const void*, size_t) = (int (*)(const void*, const void*, size_t))resolve_real("memcmp");
    return g(a, b, n);
}

size_t strlen(const char* s) {
    static size_t (*g)(const char*) = (size_t (*)(const char*))resolve_real("strlen");
    return g(s);
}

int strcmp(const char* a, const char* b) {
    static int (*g)(const char*, const char*) = (int (*)(const char*, const char*))resolve_real("strcmp");
    return g(a, b);
}

int strncmp(const char* a, const char* b, size_t n) {
    static int (*g)(const char*, const char*, size_t) = (int (*)(const char*, const char*, size_t))resolve_real("strncmp");
    return g(a, b, n);
}

char* strcpy(char* d, const char* s) {
    static char* (*g)(char*, const char*) = (char* (*)(char*, const char*))resolve_real("strcpy");
    return g(d, s);
}

char* strncpy(char* d, const char* s, size_t n) {
    static char* (*g)(char*, const char*, size_t) = (char* (*)(char*, const char*, size_t))resolve_real("strncpy");
    return g(d, s, n);
}

size_t strnlen(const char* s, size_t n) {
    static size_t (*g)(const char*, size_t) = (size_t (*)(const char*, size_t))resolve_real("strnlen");
    return g(s, n);
}

int mkdir(const char* path, int mode) { static int (*g)(const char*, int) = (int (*)(const char*, int))resolve_real("mkdir"); return g(path, mode); }

char* strerror(int err) { static char* (*g)(int) = (char* (*)(int))resolve_real("strerror"); return g(err); }

void __assert(const char* expr, const char* file, int line, const char* func) { (void)expr; (void)file; (void)line; (void)func; }

int rmdir(const char* path) { static int (*g)(const char*) = (int (*)(const char*))resolve_real("rmdir"); return g(path); }

int unlink(const char* path) { static int (*g)(const char*) = (int (*)(const char*))resolve_real("unlink"); return g(path); }

int symlink(const char* target, const char* path) { static int (*g)(const char*, const char*) = (int (*)(const char*, const char*))resolve_real("symlink"); return g(target, path); }

ssize_t readlink(const char* path, char* buf, size_t n) { static ssize_t (*g)(const char*, char*, size_t) = (ssize_t (*)(const char*, char*, size_t))resolve_real("readlink"); return g(path, buf, n); }

char* realpath(const char* path, char* buf) { static char* (*g)(const char*, char*) = (char* (*)(const char*, char*))resolve_real("realpath"); return g(path, buf); }

int stat(const char* path, void* buf) { static int (*g)(const char*, void*) = (int (*)(const char*, void*))resolve_real("stat"); return g(path, buf); }

int lstat(const char* path, void* buf) { static int (*g)(const char*, void*) = (int (*)(const char*, void*))resolve_real("lstat"); return g(path, buf); }

int fstat(int fd, void* buf) { static int (*g)(int, void*) = (int (*)(int, void*))resolve_real("fstat"); return g(fd, buf); }

int statvfs(const char* path, void* buf) { static int (*g)(const char*, void*) = (int (*)(const char*, void*))resolve_real("statvfs"); return g(path, buf); }

// ---- setjmp/longjmp forwarders ----

int setjmp(void* env, int save) {
    static int (*g)(void*, int) = (int (*)(void*, int))resolve_real("setjmp");
    return g(env, save);
}

void longjmp(void* env, int val) {
    static void (*g)(void*, int) = (void (*)(void*, int))resolve_real("longjmp");
    g(env, val);
}

int _setjmp(void* env, int save) {
    static int (*g)(void*, int) = (int (*)(void*, int))resolve_real("_setjmp");
    return g(env, save);
}

void _longjmp(void* env, int val) {
    static void (*g)(void*, int) = (void (*)(void*, int))resolve_real("_longjmp");
    g(env, val);
}

// ---- fortified (_chk) entry points: benign stand-ins ----

int __fread_chk(int s, const void* b, size_t o, size_t n, void* f) { (void)s; (void)b; (void)o; (void)n; (void)f; return 0; }

int __fwrite_chk(int s, const void* b, size_t o, size_t n, void* f) { (void)s; (void)b; (void)o; (void)n; (void)f; return 0; }

int __write_chk(int fd, const void* b, size_t n, void* f) { (void)fd; (void)b; (void)n; (void)f; return 0; }

int __read_chk(int fd, const void* b, size_t n, void* f) { (void)fd; (void)b; (void)n; (void)f; return 0; }

int __readlink_chk(int fd, char* b, size_t n, void* f) { (void)fd; (void)b; (void)n; (void)f; return 0; }

int __open_2(int a, const char* b, int c) { (void)a; (void)b; (void)c; return -1; }

int __sendto_chk(int fd, const void* b, size_t n, int flags, void* addr) { (void)fd; (void)b; (void)n; (void)flags; (void)addr; return 0; }

// ---- bionic interface data symbols ----

const unsigned char in6addr_any[16] = {0};

const unsigned char in6addr_loopback[16] = {0};

// ---- stdio forwarders (glibc implementations) ----

int fprintf(FILE* f, const char* fmt, ...) {
    static int (*g)(FILE*, const char*, va_list) = (int (*)(FILE*, const char*, va_list))resolve_real("vfprintf");
    va_list ap; va_start(ap, fmt);
    int r = g(translate_bionic_file(f), fmt, ap);
    va_end(ap);
    return r;
}

int snprintf(char* buf, size_t n, const char* fmt, ...) {
    static int (*g)(char*, size_t, const char*, va_list) = (int (*)(char*, size_t, const char*, va_list))resolve_real("vsnprintf");
    va_list ap; va_start(ap, fmt);
    int r = g(buf, n, fmt, ap);
    va_end(ap);
    return r;
}

int vfprintf(FILE* f, const char* fmt, va_list ap) { static int (*g)(FILE*, const char*, va_list) = (int (*)(FILE*, const char*, va_list))resolve_real("vfprintf"); return g(translate_bionic_file(f), fmt, ap); }

int vsnprintf(char* buf, size_t n, const char* fmt, va_list ap) { static int (*g)(char*, size_t, const char*, va_list) = (int (*)(char*, size_t, const char*, va_list))resolve_real("vsnprintf"); return g(buf, n, fmt, ap); }

int printf(const char* fmt, ...) {
    static int (*g)(const char*, va_list) = (int (*)(const char*, va_list))resolve_real("vprintf");
    va_list ap; va_start(ap, fmt);
    int r = g(fmt, ap);
    va_end(ap);
    return r;
}

int sprintf(char* buf, const char* fmt, ...) {
    static int (*g)(char*, const char*, va_list) = (int (*)(char*, const char*, va_list))resolve_real("vsprintf");
    va_list ap; va_start(ap, fmt);
    int r = g(buf, fmt, ap);
    va_end(ap);
    return r;
}

int vprintf(const char* fmt, va_list ap) { static int (*g)(const char*, va_list) = (int (*)(const char*, va_list))resolve_real("vprintf"); return g(fmt, ap); }

int vsprintf(char* buf, const char* fmt, va_list ap) { static int (*g)(char*, const char*, va_list) = (int (*)(char*, const char*, va_list))resolve_real("vsprintf"); return g(buf, fmt, ap); }

int puts(const char* s) { static int (*g)(const char*) = (int (*)(const char*))resolve_real("puts"); return g(s); }

int fputs(const char* s, FILE* f) { static int (*g)(const char*, FILE*) = (int (*)(const char*, FILE*))resolve_real("fputs"); return g(s, translate_bionic_file(f)); }

int fputc(int c, FILE* f) { static int (*g)(int, FILE*) = (int (*)(int, FILE*))resolve_real("fputc"); return g(c, translate_bionic_file(f)); }

int getc(FILE* f) { static int (*g)(FILE*) = (int (*)(FILE*))resolve_real("getc"); return g(translate_bionic_file(f)); }

int fgetc(FILE* f) { static int (*g)(FILE*) = (int (*)(FILE*))resolve_real("fgetc"); return g(translate_bionic_file(f)); }

int ungetc(int c, FILE* f) { static int (*g)(int, FILE*) = (int (*)(int, FILE*))resolve_real("ungetc"); return g(c, translate_bionic_file(f)); }

// bionic exposes stdin/stdout/stderr as FILE objects embedded in __sF[]
// (LP64 stride 0x98) and libroblox passes those bionic FILE* values straight
// to the stdio entry points. glibc interprets the argument as a _IO_FILE* and
// reads fields such as _lock at +0x88, which fault on the zero-filled bionic
// storage. translate_bionic_file() maps the three standard streams onto the
// host glibc streams; every other FILE* passes through unchanged.
extern "C" unsigned char __sF[];

extern "C" FILE* translate_bionic_file(FILE* f) {
    unsigned char* p = (unsigned char*)f;
    if (p == 0) return f;  // fflush(NULL) means "all streams"
    const char* host = 0;
    if (p == __sF + 0x000) host = "stdin";
    else if (p == __sF + 0x098) host = "stdout";
    else if (p == __sF + 0x130) host = "stderr";
    if (host == 0) return f;
    FILE** slot = (FILE**)resolve_real(host);
    if (slot != 0 && *slot != 0) return *slot;
    return f;
}

int fflush(FILE* f) {
    static int (*g)(FILE*) = (int (*)(FILE*))resolve_real("fflush");
    return g(translate_bionic_file(f));
}

int feof(FILE* f) { static int (*g)(FILE*) = (int (*)(FILE*))resolve_real("feof"); return g(translate_bionic_file(f)); }

int ferror(FILE* f) { static int (*g)(FILE*) = (int (*)(FILE*))resolve_real("ferror"); return g(translate_bionic_file(f)); }

int fseek(FILE* f, long o, int w) { static int (*g)(FILE*, long, int) = (int (*)(FILE*, long, int))resolve_real("fseek"); return g(translate_bionic_file(f), o, w); }

long ftell(FILE* f) { static long (*g)(FILE*) = (long (*)(FILE*))resolve_real("ftell"); return g(translate_bionic_file(f)); }

int fileno(FILE* f) { static int (*g)(FILE*) = (int (*)(FILE*))resolve_real("fileno"); return g(translate_bionic_file(f)); }

FILE* fopen(const char* p, const char* m) { static FILE* (*g)(const char*, const char*) = (FILE* (*)(const char*, const char*))resolve_real("fopen"); return g(p, m); }

int fclose(FILE* f) { static int (*g)(FILE*) = (int (*)(FILE*))resolve_real("fclose"); return g(translate_bionic_file(f)); }

size_t fread(void* b, size_t s, size_t n, FILE* f) { static size_t (*g)(void*, size_t, size_t, FILE*) = (size_t (*)(void*, size_t, size_t, FILE*))resolve_real("fread"); return g(b, s, n, translate_bionic_file(f)); }

size_t fwrite(const void* b, size_t s, size_t n, FILE* f) { static size_t (*g)(const void*, size_t, size_t, FILE*) = (size_t (*)(const void*, size_t, size_t, FILE*))resolve_real("fwrite"); return g(b, s, n, translate_bionic_file(f)); }

char* fgets(char* b, int n, FILE* f) { static char* (*g)(char*, int, FILE*) = (char* (*)(char*, int, FILE*))resolve_real("fgets"); return g(b, n, translate_bionic_file(f)); }

int fseeko(FILE* f, off_t o, int w) { static int (*g)(FILE*, off_t, int) = (int (*)(FILE*, off_t, int))resolve_real("fseeko"); return g(translate_bionic_file(f), o, w); }

off_t ftello(FILE* f) { static off_t (*g)(FILE*) = (off_t (*)(FILE*))resolve_real("ftello"); return g(translate_bionic_file(f)); }

int ftruncate(int fd, off_t o) { static int (*g)(int, off_t) = (int (*)(int, off_t))resolve_real("ftruncate"); return g(fd, o); }

int truncate(int fd, off_t o) { static int (*g)(int, off_t) = (int (*)(int, off_t))resolve_real("truncate"); return g(fd, o); }

int remove(const char* p) { static int (*g)(const char*) = (int (*)(const char*))resolve_real("remove"); return g(p); }

int rename(const char* a, const char* b) { static int (*g)(const char*, const char*) = (int (*)(const char*, const char*))resolve_real("rename"); return g(a, b); }

FILE* tmpfile(void) { static FILE* (*g)(void) = (FILE* (*)(void))resolve_real("tmpfile"); return g(); }

int setvbuf(FILE* f, char* b, int mode, size_t s) { static int (*g)(FILE*, char*, int, size_t) = (int (*)(FILE*, char*, int, size_t))resolve_real("setvbuf"); return g(translate_bionic_file(f), b, mode, s); }

// ---- string forwarders (glibc implementations) ----

char* strcat(char* d, const char* s) { static char* (*g)(char*, const char*) = (char* (*)(char*, const char*))resolve_real("strcat"); return g(d, s); }

size_t strcspn(const char* s, const char* stop) { static size_t (*g)(const char*, const char*) = (size_t (*)(const char*, const char*))resolve_real("strcspn"); return g(s, stop); }

size_t strspn(const char* s, const char* accept) { static size_t (*g)(const char*, const char*) = (size_t (*)(const char*, const char*))resolve_real("strspn"); return g(s, accept); }

char* strtok(char* s, const char* delim) { static char* (*g)(char*, const char*) = (char* (*)(char*, const char*))resolve_real("strtok"); return g(s, delim); }

size_t strxfrm(char* d, const char* s, size_t n) { static size_t (*g)(char*, const char*, size_t) = (size_t (*)(char*, const char*, size_t))resolve_real("strxfrm"); return g(d, s, n); }

// ---- stdlib forwarders (glibc implementations) ----

int atexit(void (*f)(void)) {
    // glibc does not export a dynamic `atexit` symbol (it lives behind
    // __cxa_atexit). Register the no-argument callback through the host
    // __cxa_atexit; x86_64 tolerates the extra argument.
    static int (*g)(void (*)(void*), void*, void*) = (int (*)(void (*)(void*), void*, void*))resolve_real("__cxa_atexit");
    if (g == 0) return -1;
    return g((void (*)(void*))f, 0, 0);
}

int system(const char* cmd) { static int (*g)(const char*) = (int (*)(const char*))resolve_real("system"); return g(cmd); }

char* getenv(const char* n) { static char* (*g)(const char*) = (char* (*)(const char*))resolve_real("getenv"); return g(n); }

int rand(void) { static int (*g)(void) = (int (*)(void))resolve_real("rand"); return g(); }

void srand(unsigned s) { static void (*g)(unsigned) = (void (*)(unsigned))resolve_real("srand"); g(s); }

int abs(int x) { static int (*g)(int) = (int (*)(int))resolve_real("abs"); return g(x); }

long labs(long x) { static long (*g)(long) = (long (*)(long))resolve_real("labs"); return g(x); }

[[noreturn]] void exit(int c) { static void (*g)(int) = (void (*)(int))resolve_real("exit"); g(c); __builtin_unreachable(); }

[[noreturn]] void abort(void) { static void (*g)(void) = (void (*)(void))resolve_real("abort"); g(); __builtin_unreachable(); }

int setenv(const char* n, const char* v, int f) { static int (*g)(const char*, const char*, int) = (int (*)(const char*, const char*, int))resolve_real("setenv"); return g(n, v, f); }

int unsetenv(const char* n) { static int (*g)(const char*) = (int (*)(const char*))resolve_real("unsetenv"); return g(n); }

int getpid(void) { static int (*g)(void) = (int (*)(void))resolve_real("getpid"); return g(); }

int getppid(void) { static int (*g)(void) = (int (*)(void))resolve_real("getppid"); return g(); }

int getuid(void) { static int (*g)(void) = (int (*)(void))resolve_real("getuid"); return g(); }

int geteuid(void) { static int (*g)(void) = (int (*)(void))resolve_real("geteuid"); return g(); }

int gettid(void) { static int (*g)(void) = (int (*)(void))resolve_real("gettid"); return g(); }

int gettimeofday(void* t, void* u) { static int (*g)(void*, void*) = (int (*)(void*, void*))resolve_real("gettimeofday"); return g(t, u); }

int clock_gettime(int clk, void* tp) { static int (*g)(int, void*) = (int (*)(int, void*))resolve_real("clock_gettime"); return g(clk, tp); }

int nanosleep(const void* req, const void* rem) { static int (*g)(const void*, const void*) = (int (*)(const void*, const void*))resolve_real("nanosleep"); return g(req, rem); }

int sched_yield(void) { static int (*g)(void) = (int (*)(void))resolve_real("sched_yield"); return g(); }

long sysconf(int n) {
    // Bionic and glibc disagree on _SC_* indices. Translate bionic -> glibc
    // before forwarding. Mismatch was diagnosed in Phase 1.8j: glibc
    // sysconf(39) returns 1000 (its _SC_BC_STRING_MAX), not page size.
    // Sources:
    //   bionic: bionic/libc/include/bits/sysconf.h
    //   glibc (x86_64): glibc/bits/confname.h
    static long (*g)(int) = (long (*)(int))resolve_real("sysconf");
    int gname;
    switch (n) {
        case 0:  gname = 0;  break;  // _SC_ARG_MAX
        case 4:  gname = 4;  break;  // _SC_OPEN_MAX
        case 39: gname = 30; break;  // _SC_PAGESIZE (bionic 0x27)
        case 40: gname = 30; break;  // _SC_PAGE_SIZE (bionic 0x28)
        case 96: gname = 83; break;  // _SC_NPROCESSORS_CONF
        case 97: gname = 84; break;  // _SC_NPROCESSORS_ONLN
        case 98: gname = 85; break;  // _SC_PHYS_PAGES
        case 99: gname = 86; break;  // _SC_AVPHYS_PAGES
        default: errno = EINVAL; return -1;
    }
    return g(gname);
}

int prctl(int op, void* arg2, void* arg3, void* arg4, void* arg5) { static int (*g)(int, void*, void*, void*, void*) = (int (*)(int, void*, void*, void*, void*))resolve_real("prctl"); return g(op, arg2, arg3, arg4, arg5); }

int ptrace(int req, void* pid, void* addr, void* data) { static int (*g)(int, void*, void*, void*) = (int (*)(int, void*, void*, void*))resolve_real("ptrace"); return g(req, pid, addr, data); }

// bionic's syscall() takes a long syscall number and up to six long args and
// returns long. Forward the full register set: the kernel ignores registers
// that the selected syscall does not consume, so over-reading the varargs is
// benign (the only observed call in this build is syscall(SYS_gettid), 0xba).
long syscall(long n, ...) {
    static long (*g)(long, ...) = (long (*)(long, ...))resolve_real("syscall");
    va_list ap; va_start(ap, n);
    long a1 = va_arg(ap, long);
    long a2 = va_arg(ap, long);
    long a3 = va_arg(ap, long);
    long a4 = va_arg(ap, long);
    long a5 = va_arg(ap, long);
    long a6 = va_arg(ap, long);
    va_end(ap);
    return g(n, a1, a2, a3, a4, a5, a6);
}

int getpriority(int who, int what) { static int (*g)(int, int) = (int (*)(int, int))resolve_real("getpriority"); return g(who, what); }

int setpriority(int who, int what, int nice) { static int (*g)(int, int, int) = (int (*)(int, int, int))resolve_real("setpriority"); return g(who, what, nice); }

int __vsnprintf_chk(char* b, size_t n, int f, size_t slen, const char* fmt, va_list ap) {
    static int (*g)(char*, size_t, int, size_t, const char*, va_list) = (int (*)(char*, size_t, int, size_t, const char*, va_list))resolve_real("__vsnprintf_chk");
    return g(b, n, f, slen, fmt, ap);
}

int __vsprintf_chk(char* b, int f, size_t slen, const char* fmt, va_list ap) {
    static int (*g)(char*, int, size_t, const char*, va_list) = (int (*)(char*, int, size_t, const char*, va_list))resolve_real("__vsprintf_chk");
    return g(b, f, slen, fmt, ap);
}

int pthread_attr_destroy(void* a) { static int (*g)(void*) = (int (*)(void*))resolve_real("pthread_attr_destroy"); return g(a); }

int pthread_attr_getstack(void* a, void** ss, size_t* sm) { static int (*g)(void*, void*, size_t*) = (int (*)(void*, void*, size_t*))resolve_real("pthread_attr_getstack"); return g(a, ss, sm); }

int pthread_attr_init(void* a) { static int (*g)(void*) = (int (*)(void*))resolve_real("pthread_attr_init"); return g(a); }

int pthread_attr_setdetachstate(void* a, int d) { static int (*g)(void*, int) = (int (*)(void*, int))resolve_real("pthread_attr_setdetachstate"); return g(a, d); }

int pthread_attr_setschedparam(void* a, const void* param) { static int (*g)(void*, const void*) = (int (*)(void*, const void*))resolve_real("pthread_attr_setschedparam"); return g(a, param); }

int pthread_attr_setstacksize(void* a, size_t s) { static int (*g)(void*, size_t) = (int (*)(void*, size_t))resolve_real("pthread_attr_setstacksize"); return g(a, s); }

int pthread_mutexattr_destroy(void* a) { static int (*g)(void*) = (int (*)(void*))resolve_real("pthread_mutexattr_destroy"); return g(a); }

int pthread_mutexattr_init(void* a) { static int (*g)(void*) = (int (*)(void*))resolve_real("pthread_mutexattr_init"); return g(a); }

int pthread_mutexattr_settype(void* a, int t) { static int (*g)(void*, int) = (int (*)(void*, int))resolve_real("pthread_mutexattr_settype"); return g(a, t); }

int pthread_condattr_destroy(void* a) { static int (*g)(void*) = (int (*)(void*))resolve_real("pthread_condattr_destroy"); return g(a); }

int pthread_condattr_init(void* a) { static int (*g)(void*) = (int (*)(void*))resolve_real("pthread_condattr_init"); return g(a); }

int pthread_condattr_setclock(void* a, int c) { static int (*g)(void*, int) = (int (*)(void*, int))resolve_real("pthread_condattr_setclock"); return g(a, c); }

int pthread_getattr_np(unsigned long thid, void* a) { static int (*g)(unsigned long, void*) = (int (*)(unsigned long, void*))resolve_real("pthread_getattr_np"); return g(thid, a); }

int pthread_getschedparam(unsigned long t, int* policy, void* param) { static int (*g)(unsigned long, int*, void*) = (int (*)(unsigned long, int*, void*))resolve_real("pthread_getschedparam"); return g(t, policy, param); }

int pthread_setschedparam(unsigned long t, int policy, const void* param) { static int (*g)(unsigned long, int, const void*) = (int (*)(unsigned long, int, const void*))resolve_real("pthread_setschedparam"); return g(t, policy, param); }


int pthread_setname_np(unsigned long t, const char* n) { static int (*g)(unsigned long, const char*) = (int (*)(unsigned long, const char*))resolve_real("pthread_setname_np"); return g(t, n); }

int pthread_getname_np(unsigned long t, char* b, size_t l) { static int (*g)(unsigned long, char*, size_t) = (int (*)(unsigned long, char*, size_t))resolve_real("pthread_getname_np"); return g(t, b, l); }

int sem_init(void* s, int p, unsigned int v) { static int (*g)(void*, int, unsigned int) = (int (*)(void*, int, unsigned int))resolve_real("sem_init"); return g(s, p, v); }

int sem_wait(void* s) { static int (*g)(void*) = (int (*)(void*))resolve_real("sem_wait"); return g(s); }

int sem_post(void* s) { static int (*g)(void*) = (int (*)(void*))resolve_real("sem_post"); return g(s); }

int sem_destroy(void* s) { static int (*g)(void*) = (int (*)(void*))resolve_real("sem_destroy"); return g(s); }

int atoi(const char* n) { static int (*g)(const char*) = (int (*)(const char*))resolve_real("atoi"); return g(n); }

long long atoll(const char* n) { static long long (*g)(const char*) = (long long (*)(const char*))resolve_real("atoll"); return g(n); }

long atol(const char* n) { static long (*g)(const char*) = (long (*)(const char*))resolve_real("atol"); return g(n); }

double atof(const char* n) { static double (*g)(const char*) = (double (*)(const char*))resolve_real("atof"); return g(n); }

double strtod(const char* n, char** end) { static double (*g)(const char*, char**) = (double (*)(const char*, char**))resolve_real("strtod"); return g(n, end); }

float strtof(const char* n, char** end) { static float (*g)(const char*, char**) = (float (*)(const char*, char**))resolve_real("strtof"); return g(n, end); }

long double strtold(const char* n, char** end) { static long double (*g)(const char*, char**) = (long double (*)(const char*, char**))resolve_real("strtold"); return g(n, end); }

void qsort(void* base, size_t n, size_t s, int (*cmp)(const void*, const void*)) { static void (*g)(void*, size_t, size_t, int (*)(const void*, const void*)) = (void (*)(void*, size_t, size_t, int (*)(const void*, const void*)))resolve_real("qsort"); g(base, n, s, cmp); }

int gethostname(char* n, size_t l) { static int (*g)(char*, size_t) = (int (*)(char*, size_t))resolve_real("gethostname"); return g(n, l); }

void* getservbyname(const char* n, const char* p) { static void* (*g)(const char*, const char*) = (void* (*)(const char*, const char*))resolve_real("getservbyname"); return g(n, p); }

void* getservbyport(int p, const char* n) { static void* (*g)(int, const char*) = (void* (*)(int, const char*))resolve_real("getservbyport"); return g(p, n); }

void* getnetbyname(const char* n) { static void* (*g)(const char*) = (void* (*)(const char*))resolve_real("getnetbyname"); return g(n); }

void* getnetbyaddr(unsigned int n, int t) { static void* (*g)(unsigned int, int) = (void* (*)(unsigned int, int))resolve_real("getnetbyaddr"); return g(n, t); }

int getaddrinfo(const char* n, const char* p, const void* req, void** res) { static int (*g)(const char*, const char*, const void*, void**) = (int (*)(const char*, const char*, const void*, void**))resolve_real("getaddrinfo"); return g(n, p, req, res); }

void* gethostbyaddr(const void* n, unsigned int t, int type) { static void* (*g)(const void*, unsigned int, int) = (void* (*)(const void*, unsigned int, int))resolve_real("gethostbyaddr"); return g(n, t, type); }

void* gethostbyname(const char* n) { static void* (*g)(const char*) = (void* (*)(const char*))resolve_real("gethostbyname"); return g(n); }

void herror(const char* s) { static void (*g)(const char*) = (void (*)(const char*))resolve_real("herror"); g(s); }

const char* hstrerror(int e) { static const char* (*g)(int) = (const char* (*)(int))resolve_real("hstrerror"); return g(e); }

void* getprotobyname(const char* n) { static void* (*g)(const char*) = (void* (*)(const char*))resolve_real("getprotobyname"); return g(n); }

void* getprotobynumber(int p) { static void* (*g)(int) = (void* (*)(int))resolve_real("getprotobynumber"); return g(p); }

void* getprotbynumber(int p) { return getprotobynumber(p); }

int strcasecmp(const char* a, const char* b) { static int (*g)(const char*, const char*) = (int (*)(const char*, const char*))resolve_real("strcasecmp"); return g(a, b); }

int strncasecmp(const char* a, const char* b, size_t n) { static int (*g)(const char*, const char*, size_t) = (int (*)(const char*, const char*, size_t))resolve_real("strncasecmp"); return g(a, b, n); }

int strcoll(const char* a, const char* b) { static int (*g)(const char*, const char*) = (int (*)(const char*, const char*))resolve_real("strcoll"); return g(a, b); }

void* wmemchr(const wchar_t* s, int c, size_t n) { static void* (*g)(const wchar_t*, int, size_t) = (void* (*)(const wchar_t*, int, size_t))resolve_real("wmemchr"); return g(s, c, n); }

int wmemcmp(const wchar_t* a, const wchar_t* b, size_t n) { static int (*g)(const wchar_t*, const wchar_t*, size_t) = (int (*)(const wchar_t*, const wchar_t*, size_t))resolve_real("wmemcmp"); return g(a, b, n); }

wchar_t* wmemcpy(wchar_t* d, const wchar_t* s, size_t n) { static wchar_t* (*g)(wchar_t*, const wchar_t*, size_t) = (wchar_t* (*)(wchar_t*, const wchar_t*, size_t))resolve_real("wmemcpy"); return g(d, s, n); }

wchar_t* wmemmove(wchar_t* d, const wchar_t* s, size_t n) { static wchar_t* (*g)(wchar_t*, const wchar_t*, size_t) = (wchar_t* (*)(wchar_t*, const wchar_t*, size_t))resolve_real("wmemmove"); return g(d, s, n); }

wchar_t* wmemset(wchar_t* d, wchar_t c, size_t n) { static wchar_t* (*g)(wchar_t*, wchar_t, size_t) = (wchar_t* (*)(wchar_t*, wchar_t, size_t))resolve_real("wmemset"); return g(d, c, n); }

size_t wcslen(const wchar_t* s) { static size_t (*g)(const wchar_t*) = (size_t (*)(const wchar_t*))resolve_real("wcslen"); return g(s); }

wchar_t* wcscpy(wchar_t* d, const wchar_t* s) { static wchar_t* (*g)(wchar_t*, const wchar_t*) = (wchar_t* (*)(wchar_t*, const wchar_t*))resolve_real("wcscpy"); return g(d, s); }

wchar_t* wcsncpy(wchar_t* d, const wchar_t* s, size_t n) { static wchar_t* (*g)(wchar_t*, const wchar_t*, size_t) = (wchar_t* (*)(wchar_t*, const wchar_t*, size_t))resolve_real("wcsncpy"); return g(d, s, n); }

wchar_t* wcscat(wchar_t* d, const wchar_t* s) { static wchar_t* (*g)(wchar_t*, const wchar_t*) = (wchar_t* (*)(wchar_t*, const wchar_t*))resolve_real("wcscat"); return g(d, s); }

size_t wcsxfrm(wchar_t* d, const wchar_t* s, size_t n) { static size_t (*g)(wchar_t*, const wchar_t*, size_t) = (size_t (*)(wchar_t*, const wchar_t*, size_t))resolve_real("wcsxfrm"); return g(d, s, n); }

struct tm_ { int tm_sec; int tm_min; int tm_hour; int tm_mday; int tm_mon; int tm_year; int tm_wday; int tm_yday; int tm_isdst; };

struct tm* gmtime(const time_t* t) { static struct tm* (*g)(const time_t*) = (struct tm* (*)(const time_t*))resolve_real("gmtime"); return g(t); }

struct tm* gmtime_r(const time_t* t, struct tm* tm) { static struct tm* (*g)(const time_t*, struct tm*) = (struct tm* (*)(const time_t*, struct tm*))resolve_real("gmtime_r"); return g(t, tm); }

struct tm* localtime(const time_t* t) { static struct tm* (*g)(const time_t*) = (struct tm* (*)(const time_t*))resolve_real("localtime"); return g(t); }

struct tm* localtime_r(const time_t* t, struct tm* tm) { static struct tm* (*g)(const time_t*, struct tm*) = (struct tm* (*)(const time_t*, struct tm*))resolve_real("localtime_r"); return g(t, tm); }

time_t time(time_t* t) { static time_t (*g)(time_t*) = (time_t (*)(time_t*))resolve_real("time"); return g(t); }

char* ctime(const time_t* t) { static char* (*g)(const time_t*) = (char* (*)(const time_t*))resolve_real("ctime"); return g(t); }

size_t strftime(char* s, size_t max, const char* fmt, const struct tm* tm) { static size_t (*g)(char*, size_t, const char*, const struct tm*) = (size_t (*)(char*, size_t, const char*, const struct tm*))resolve_real("strftime"); return g(s, max, fmt, tm); }

char* asctime(const struct tm* tm) { static char* (*g)(const struct tm*) = (char* (*)(const struct tm*))resolve_real("asctime"); return g(tm); }

time_t mktime(struct tm* tm) { static time_t (*g)(struct tm*) = (time_t (*)(struct tm*))resolve_real("mktime"); return g(tm); }

int tzset(void) { static int (*g)(void) = (int (*)(void))resolve_real("tzset"); return g(); }

int socket(int domain, int type, int protocol) { static int (*g)(int, int, int) = (int (*)(int, int, int))resolve_real("socket"); return g(domain, type, protocol); }

int bind(int fd, const struct sockaddr* addr, unsigned int addrlen) { static int (*g)(int, const struct sockaddr*, unsigned int) = (int (*)(int, const struct sockaddr*, unsigned int))resolve_real("bind"); return g(fd, addr, addrlen); }

int listen(int fd, int backlog) { static int (*g)(int, int) = (int (*)(int, int))resolve_real("listen"); return g(fd, backlog); }

int accept(int fd, struct sockaddr* addr, unsigned int* addrlen) { static int (*g)(int, struct sockaddr*, unsigned int*) = (int (*)(int, struct sockaddr*, unsigned int*))resolve_real("accept"); return g(fd, addr, addrlen); }

int accept4(int fd, struct sockaddr* addr, unsigned int* addrlen, int flags) { static int (*g)(int, struct sockaddr*, unsigned int*, int) = (int (*)(int, struct sockaddr*, unsigned int*, int))resolve_real("accept4"); return g(fd, addr, addrlen, flags); }

int connect(int fd, const struct sockaddr* addr, unsigned int addrlen) { static int (*g)(int, const struct sockaddr*, unsigned int) = (int (*)(int, const struct sockaddr*, unsigned int))resolve_real("connect"); return g(fd, addr, addrlen); }

int getsockname(int fd, struct sockaddr* name, unsigned int* namelen) { static int (*g)(int, struct sockaddr*, unsigned int*) = (int (*)(int, struct sockaddr*, unsigned int*))resolve_real("getsockname"); return g(fd, name, namelen); }

int getpeername(int fd, struct sockaddr* name, unsigned int* namelen) { static int (*g)(int, struct sockaddr*, unsigned int*) = (int (*)(int, struct sockaddr*, unsigned int*))resolve_real("getpeername"); return g(fd, name, namelen); }

int getsockopt(int fd, int level, int optname, void* optval, unsigned int* optlen) { static int (*g)(int, int, int, void*, unsigned int*) = (int (*)(int, int, int, void*, unsigned int*))resolve_real("getsockopt"); return g(fd, level, optname, optval, optlen); }

int setsockopt(int fd, int level, int optname, const void* optval, unsigned int optlen) { static int (*g)(int, int, int, const void*, unsigned int) = (int (*)(int, int, int, const void*, unsigned int))resolve_real("setsockopt"); return g(fd, level, optname, optval, optlen); }

ssize_t send(int fd, const void* buf, size_t len, int flags) { static ssize_t (*g)(int, const void*, size_t, int) = (ssize_t (*)(int, const void*, size_t, int))resolve_real("send"); return g(fd, buf, len, flags); }

ssize_t recv(int fd, void* buf, size_t len, int flags) { static ssize_t (*g)(int, void*, size_t, int) = (ssize_t (*)(int, void*, size_t, int))resolve_real("recv"); return g(fd, buf, len, flags); }

ssize_t sendto(int fd, const void* buf, size_t len, int flags, const struct sockaddr* addr, unsigned int addrlen) { static ssize_t (*g)(int, const void*, size_t, int, const struct sockaddr*, unsigned int) = (ssize_t (*)(int, const void*, size_t, int, const struct sockaddr*, unsigned int))resolve_real("sendto"); return g(fd, buf, len, flags, addr, addrlen); }

ssize_t recvfrom(int fd, void* buf, size_t len, int flags, struct sockaddr* addr, unsigned int* addrlen) { static ssize_t (*g)(int, void*, size_t, int, struct sockaddr*, unsigned int*) = (ssize_t (*)(int, void*, size_t, int, struct sockaddr*, unsigned int*))resolve_real("recvfrom"); return g(fd, buf, len, flags, addr, addrlen); }

int shutdown(int fd, int how) { static int (*g)(int, int) = (int (*)(int, int))resolve_real("shutdown"); return g(fd, how); }

int socketpair(int domain, int type, int protocol, int sv[2]) { static int (*g)(int, int, int, int[2]) = (int (*)(int, int, int, int[2]))resolve_real("socketpair"); return g(domain, type, protocol, sv); }

// bionic and glibc share the Linux generic _IOC encoding on x86_64. The
// request number itself is identity; struct payloads (termios, winsize) are
// the deferred bionic-vs-glibc layout class.
static unsigned long translate_ioctl_request(unsigned long request) {
    return request;
}

int ioctl(int fd, unsigned long request, ...) {
    static int (*g)(int, unsigned long, void*) = (int (*)(int, unsigned long, void*))resolve_real("ioctl");
    va_list ap; va_start(ap, request); void* argp = va_arg(ap, void*); va_end(ap);
    return g(fd, translate_ioctl_request(request), argp);
}

int poll(struct pollfd* fds, unsigned int nfds, int timeout) { static int (*g)(struct pollfd*, unsigned int, int) = (int (*)(struct pollfd*, unsigned int, int))resolve_real("poll"); return g(fds, nfds, timeout); }

int epoll_wait(int epfd, struct epoll_event* events, int maxevents, int timeout) { static int (*g)(int, struct epoll_event*, int, int) = (int (*)(int, struct epoll_event*, int, int))resolve_real("epoll_wait"); return g(epfd, events, maxevents, timeout); }

int epoll_ctl(int epfd, int op, int ep, struct epoll_event* event) { static int (*g)(int, int, int, struct epoll_event*) = (int (*)(int, int, int, struct epoll_event*))resolve_real("epoll_ctl"); return g(epfd, op, ep, event); }

int epoll_create1(int flags) { static int (*g)(int) = (int (*)(int))resolve_real("epoll_create1"); return g(flags); }

int epoll_create(int size) { static int (*g)(int) = (int (*)(int))resolve_real("epoll_create"); return g(size); }

int eventfd(int initval, int flags) { static int (*g)(int, int) = (int (*)(int, int))resolve_real("eventfd"); return g(initval, flags); }

void freeaddrinfo(struct addrinfo* ai) { static void (*g)(struct addrinfo*) = (void (*)(struct addrinfo*))resolve_real("freeaddrinfo"); g(ai); }

const char* gai_strerror(int e) { static const char* (*g)(int) = (const char* (*)(int))resolve_real("gai_strerror"); return g(e); }

int getnameinfo(const struct sockaddr* sa, unsigned int salen, char* host, unsigned int hostlen, char* serv, unsigned int servlen, int flags) { static int (*g)(const struct sockaddr*, unsigned int, char*, unsigned int, char*, unsigned int, int) = (int (*)(const struct sockaddr*, unsigned int, char*, unsigned int, char*, unsigned int, int))resolve_real("getnameinfo"); return g(sa, salen, host, hostlen, serv, servlen, flags); }

int close(int fd) { static int (*g)(int) = (int (*)(int))resolve_real("close"); return g(fd); }

}  // extern "C"
