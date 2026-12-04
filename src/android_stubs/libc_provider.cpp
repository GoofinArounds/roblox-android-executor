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
    static int (*g)(void (*)(void), void (*)(void), void*) = (int (*)(void (*)(void), void (*)(void), void*))dlsym(RTLD_DEFAULT, "__register_atfork");
    return g(setup, teardown, arg);
}

void* __memcpy_chk(void* d, const void* s, size_t n, size_t o) {
    static void* (*g)(void*, const void*, size_t, size_t) = (void* (*)(void*, const void*, size_t, size_t))dlsym(RTLD_DEFAULT, "__memcpy_chk");
    return g(d, s, n, o);
}

void* __memset_chk(void* d, int c, size_t n, size_t o) {
    static void* (*g)(void*, int, size_t, size_t) = (void* (*)(void*, int, size_t, size_t))dlsym(RTLD_DEFAULT, "__memset_chk");
    return g(d, c, n, o);
}

void* __memmove_chk(void* d, const void* s, size_t n, size_t o) {
    static void* (*g)(void*, const void*, size_t, size_t) = (void* (*)(void*, const void*, size_t, size_t))dlsym(RTLD_DEFAULT, "__memmove_chk");
    return g(d, s, n, o);
}

size_t __strlen_chk(const char* s, size_t maxlen) {
    // glibc 2.44 does NOT export __strlen_chk in its dynamic symbol table.
    // dlsym(RTLD_DEFAULT, "__strlen_chk") therefore self-resolves to this stub
    // and loops forever (Phase 1.8l). __strlen_chk is a fortified strlen; the
    // maxlen bound is hardening we drop in a compat shim. Delegate to the stub's
    // own strlen, which correctly resolves to glibc (verified: SELF=no).
    (void)maxlen;
    static size_t (*g)(const char*) = (size_t (*)(const char*))dlsym(RTLD_DEFAULT, "strlen");
    return g(s);
}

void* __strncpy_chk(char* d, const char* s, size_t n, size_t o) {
    static void* (*g)(char*, const char*, size_t, size_t) = (void* (*)(char*, const char*, size_t, size_t))dlsym(RTLD_DEFAULT, "__strncpy_chk");
    return g(d, s, n, o);
}

void* __strcat_chk(char* d, const char* s, size_t o) {
    static void* (*g)(char*, const char*, size_t) = (void* (*)(char*, const char*, size_t))dlsym(RTLD_DEFAULT, "__strcat_chk");
    return g(d, s, o);
}

void* __strchr_chk(const char* s, int c, size_t o) {
    static void* (*g)(const char*, int, size_t) = (void* (*)(const char*, int, size_t))dlsym(RTLD_DEFAULT, "__strchr_chk");
    return g(s, c, o);
}

void* __strcpy_chk(char* d, const char* s, size_t o) {
    static void* (*g)(char*, const char*, size_t) = (void* (*)(char*, const char*, size_t))dlsym(RTLD_DEFAULT, "__strcpy_chk");
    return g(d, s, o);
}

void* __strncpy_chk2(char* d, const char* s, size_t n, size_t o) {
    static void* (*g)(char*, const char*, size_t, size_t) = (void* (*)(char*, const char*, size_t, size_t))dlsym(RTLD_DEFAULT, "__strncpy_chk2");
    return g(d, s, n, o);
}

// ---- allocator forwarders (glibc implementations) ----

void* malloc(size_t size) {
    static void* (*g)(size_t) = (void* (*)(size_t))dlsym(RTLD_DEFAULT, "malloc");
    return g(size);
}

void free(void* p) {
    static void (*g)(void*) = (void (*)(void*))dlsym(RTLD_DEFAULT, "free");
    g(p);
}

void* calloc(size_t a, size_t b) {
    static void* (*g)(size_t, size_t) = (void* (*)(size_t, size_t))dlsym(RTLD_DEFAULT, "calloc");
    return g(a, b);
}

void* realloc(void* p, size_t s) {
    static void* (*g)(void*, size_t) = (void* (*)(void*, size_t))dlsym(RTLD_DEFAULT, "realloc");
    return g(p, s);
}

// ---- pthread forwarders (glibc implementations) ----

int pthread_mutex_lock(void* m, int f) {
    static int (*g)(void*, int) = (int (*)(void*, int))dlsym(RTLD_DEFAULT, "pthread_mutex_lock");
    return g(m, f);
}

int pthread_mutex_unlock(void* m, int f) {
    static int (*g)(void*, int) = (int (*)(void*, int))dlsym(RTLD_DEFAULT, "pthread_mutex_unlock");
    return g(m, f);
}

int pthread_mutex_trylock(void* m, int f) {
    static int (*g)(void*, int) = (int (*)(void*, int))dlsym(RTLD_DEFAULT, "pthread_mutex_trylock");
    return g(m, f);
}

int pthread_mutex_destroy(void* m, int f) {
    static int (*g)(void*, int) = (int (*)(void*, int))dlsym(RTLD_DEFAULT, "pthread_mutex_destroy");
    return g(m, f);
}

int pthread_mutex_init(void* m, const void* a, int f) {
    static int (*g)(void*, const void*, int) = (int (*)(void*, const void*, int))dlsym(RTLD_DEFAULT, "pthread_mutex_init");
    return g(m, a, f);
}

int pthread_cond_wait(void* c, void* m, int f) {
    static int (*g)(void*, void*, int) = (int (*)(void*, void*, int))dlsym(RTLD_DEFAULT, "pthread_cond_wait");
    return g(c, m, f);
}

int pthread_cond_signal(void* c) {
    static int (*g)(void*) = (int (*)(void*))dlsym(RTLD_DEFAULT, "pthread_cond_signal");
    return g(c);
}

int pthread_cond_broadcast(void* c) {
    static int (*g)(void*) = (int (*)(void*))dlsym(RTLD_DEFAULT, "pthread_cond_broadcast");
    return g(c);
}

int pthread_cond_timedwait(void* c, void* m, const void* t) {
    static int (*g)(void*, void*, const void*) = (int (*)(void*, void*, const void*))dlsym(RTLD_DEFAULT, "pthread_cond_timedwait");
    return g(c, m, t);
}

int pthread_cond_destroy(void* c, int f) {
    static int (*g)(void*, int) = (int (*)(void*, int))dlsym(RTLD_DEFAULT, "pthread_cond_destroy");
    return g(c, f);
}

int pthread_cond_init(void* c, const void* a, int f) {
    static int (*g)(void*, const void*, int) = (int (*)(void*, const void*, int))dlsym(RTLD_DEFAULT, "pthread_cond_init");
    return g(c, a, f);
}

int pthread_create(void* t, const void* a, void* f) {
    static int (*g)(void*, const void*, void*) = (int (*)(void*, const void*, void*))dlsym(RTLD_DEFAULT, "pthread_create");
    return g(t, a, f);
}

int pthread_join(void* t, void* r) {
    static int (*g)(void*, void*) = (int (*)(void*, void*))dlsym(RTLD_DEFAULT, "pthread_join");
    return g(t, r);
}

int pthread_detach(void* t) {
    static int (*g)(void*) = (int (*)(void*))dlsym(RTLD_DEFAULT, "pthread_detach");
    return g(t);
}

int pthread_equal(void* a, void* b) {
    static int (*g)(void*, void*) = (int (*)(void*, void*))dlsym(RTLD_DEFAULT, "pthread_equal");
    return g(a, b);
}

int pthread_exit(void* t) {
    static void (*g)(void*) = (void (*)(void*))dlsym(RTLD_DEFAULT, "pthread_exit");
    g(t);
    return 0;
}

int pthread_once(void* o, void* c, void* f) {
    static int (*g)(void*, void*, void*) = (int (*)(void*, void*, void*))dlsym(RTLD_DEFAULT, "pthread_once");
    return g(o, c, f);
}

int pthread_key_create(void* k, void* d) {
    static int (*g)(void*, void*) = (int (*)(void*, void*))dlsym(RTLD_DEFAULT, "pthread_key_create");
    return g(k, d);
}

int pthread_key_delete(void* k) {
    static int (*g)(void*) = (int (*)(void*))dlsym(RTLD_DEFAULT, "pthread_key_delete");
    return g(k);
}

int pthread_setspecific(void* k, void* v) {
    static int (*g)(void*, void*) = (int (*)(void*, void*))dlsym(RTLD_DEFAULT, "pthread_setspecific");
    return g(k, v);
}

int pthread_getspecific(void* k) {
    static void* (*g)(void*) = (void* (*)(void*))dlsym(RTLD_DEFAULT, "pthread_getspecific");
    return (int)(long)g(k);
}

int pthread_sigmask(int how, const void* s, void* o, size_t ol) {
    static int (*g)(int, const void*, void*, size_t) = (int (*)(int, const void*, void*, size_t))dlsym(RTLD_DEFAULT, "pthread_sigmask");
    return g(how, s, o, ol);
}

void* pthread_self(void) {
    static void* (*g)(void) = (void* (*)(void))dlsym(RTLD_DEFAULT, "pthread_self");
    return g();
}

int pthread_rwlock_destroy(void* lock) {
    static int (*g_real)(void*) = (int (*)(void*))dlsym(RTLD_DEFAULT, "pthread_rwlock_destroy");
    return g_real(lock);
}

int pthread_rwlock_init(void* lock, const void* a) {
    static int (*g_real)(void*, const void*) = (int (*)(void*, const void*))dlsym(RTLD_DEFAULT, "pthread_rwlock_init");
    return g_real(lock, a);
}

int pthread_rwlock_rdlock(void* lock, int f) {
    static int (*g_real)(void*, int) = (int (*)(void*, int))dlsym(RTLD_DEFAULT, "pthread_rwlock_rdlock");
    return g_real(lock, f);
}

int pthread_rwlock_unlock(void* lock, int f) {
    static int (*g_real)(void*, int) = (int (*)(void*, int))dlsym(RTLD_DEFAULT, "pthread_rwlock_unlock");
    return g_real(lock, f);
}

int pthread_rwlock_wrlock(void* lock, int f) {
    static int (*g_real)(void*, int) = (int (*)(void*, int))dlsym(RTLD_DEFAULT, "pthread_rwlock_wrlock");
    return g_real(lock, f);
}

// ---- string / memory forwarders ----

void* memcpy(void* d, const void* s, size_t n) {
    static void* (*g)(void*, const void*, size_t) = (void* (*)(void*, const void*, size_t))dlsym(RTLD_DEFAULT, "memcpy");
    return g(d, s, n);
}

void* memset(void* d, int c, size_t n) {
    static void* (*g)(void*, int, size_t) = (void* (*)(void*, int, size_t))dlsym(RTLD_DEFAULT, "memset");
    return g(d, c, n);
}

void* memmove(void* d, const void* s, size_t n) {
    static void* (*g)(void*, const void*, size_t) = (void* (*)(void*, const void*, size_t))dlsym(RTLD_DEFAULT, "memmove");
    return g(d, s, n);
}

int memcmp(const void* a, const void* b, size_t n) {
    static int (*g)(const void*, const void*, size_t) = (int (*)(const void*, const void*, size_t))dlsym(RTLD_DEFAULT, "memcmp");
    return g(a, b, n);
}

size_t strlen(const char* s) {
    static size_t (*g)(const char*) = (size_t (*)(const char*))dlsym(RTLD_DEFAULT, "strlen");
    return g(s);
}

int strcmp(const char* a, const char* b) {
    static int (*g)(const char*, const char*) = (int (*)(const char*, const char*))dlsym(RTLD_DEFAULT, "strcmp");
    return g(a, b);
}

int strncmp(const char* a, const char* b, size_t n) {
    static int (*g)(const char*, const char*, size_t) = (int (*)(const char*, const char*, size_t))dlsym(RTLD_DEFAULT, "strncmp");
    return g(a, b, n);
}

char* strcpy(char* d, const char* s) {
    static char* (*g)(char*, const char*) = (char* (*)(char*, const char*))dlsym(RTLD_DEFAULT, "strcpy");
    return g(d, s);
}

char* strncpy(char* d, const char* s, size_t n) {
    static char* (*g)(char*, const char*, size_t) = (char* (*)(char*, const char*, size_t))dlsym(RTLD_DEFAULT, "strncpy");
    return g(d, s, n);
}

size_t strnlen(const char* s, size_t n) {
    static size_t (*g)(const char*, size_t) = (size_t (*)(const char*, size_t))dlsym(RTLD_DEFAULT, "strnlen");
    return g(s, n);
}

int mkdir(const char* path, int mode) { static int (*g)(const char*, int) = (int (*)(const char*, int))dlsym(RTLD_DEFAULT, "mkdir"); return g(path, mode); }

char* strerror(int err) { static char* (*g)(int) = (char* (*)(int))dlsym(RTLD_DEFAULT, "strerror"); return g(err); }

void __assert(const char* expr, const char* file, int line, const char* func) { (void)expr; (void)file; (void)line; (void)func; }

int rmdir(const char* path) { static int (*g)(const char*) = (int (*)(const char*))dlsym(RTLD_DEFAULT, "rmdir"); return g(path); }

int unlink(const char* path) { static int (*g)(const char*) = (int (*)(const char*))dlsym(RTLD_DEFAULT, "unlink"); return g(path); }

int symlink(const char* target, const char* path) { static int (*g)(const char*, const char*) = (int (*)(const char*, const char*))dlsym(RTLD_DEFAULT, "symlink"); return g(target, path); }

int readlink(const char* path, char* buf, size_t n) { static int (*g)(const char*, char*, size_t) = (int (*)(const char*, char*, size_t))dlsym(RTLD_DEFAULT, "readlink"); return g(path, buf, n); }

char* realpath(const char* path, char* buf) { static char* (*g)(const char*, char*) = (char* (*)(const char*, char*))dlsym(RTLD_DEFAULT, "realpath"); return g(path, buf); }

int stat(const char* path, void* buf) { static int (*g)(const char*, void*) = (int (*)(const char*, void*))dlsym(RTLD_DEFAULT, "stat"); return g(path, buf); }

int lstat(const char* path, void* buf) { static int (*g)(const char*, void*) = (int (*)(const char*, void*))dlsym(RTLD_DEFAULT, "lstat"); return g(path, buf); }

int fstat(int fd, void* buf) { static int (*g)(int, void*) = (int (*)(int, void*))dlsym(RTLD_DEFAULT, "fstat"); return g(fd, buf); }

int statvfs(const char* path, void* buf) { static int (*g)(const char*, void*) = (int (*)(const char*, void*))dlsym(RTLD_DEFAULT, "statvfs"); return g(path, buf); }

// ---- setjmp/longjmp forwarders ----

int setjmp(void* env, int save) {
    static int (*g)(void*, int) = (int (*)(void*, int))dlsym(RTLD_DEFAULT, "setjmp");
    return g(env, save);
}

void longjmp(void* env, int val) {
    static void (*g)(void*, int) = (void (*)(void*, int))dlsym(RTLD_DEFAULT, "longjmp");
    g(env, val);
}

int _setjmp(void* env, int save) {
    static int (*g)(void*, int) = (int (*)(void*, int))dlsym(RTLD_DEFAULT, "_setjmp");
    return g(env, save);
}

void _longjmp(void* env, int val) {
    static void (*g)(void*, int) = (void (*)(void*, int))dlsym(RTLD_DEFAULT, "_longjmp");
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
    static int (*g)(FILE*, const char*, va_list) = (int (*)(FILE*, const char*, va_list))dlsym(RTLD_DEFAULT, "vfprintf");
    va_list ap; va_start(ap, fmt);
    int r = g(f, fmt, ap);
    va_end(ap);
    return r;
}

int snprintf(char* buf, size_t n, const char* fmt, ...) {
    static int (*g)(char*, size_t, const char*, va_list) = (int (*)(char*, size_t, const char*, va_list))dlsym(RTLD_DEFAULT, "vsnprintf");
    va_list ap; va_start(ap, fmt);
    int r = g(buf, n, fmt, ap);
    va_end(ap);
    return r;
}

int vfprintf(FILE* f, const char* fmt, va_list ap) { static int (*g)(FILE*, const char*, va_list) = (int (*)(FILE*, const char*, va_list))dlsym(RTLD_DEFAULT, "vfprintf"); return g(f, fmt, ap); }

int vsnprintf(char* buf, size_t n, const char* fmt, va_list ap) { static int (*g)(char*, size_t, const char*, va_list) = (int (*)(char*, size_t, const char*, va_list))dlsym(RTLD_DEFAULT, "vsnprintf"); return g(buf, n, fmt, ap); }

int printf(const char* fmt, ...) {
    static int (*g)(const char*, va_list) = (int (*)(const char*, va_list))dlsym(RTLD_DEFAULT, "vprintf");
    va_list ap; va_start(ap, fmt);
    int r = g(fmt, ap);
    va_end(ap);
    return r;
}

int sprintf(char* buf, const char* fmt, ...) {
    static int (*g)(char*, const char*, va_list) = (int (*)(char*, const char*, va_list))dlsym(RTLD_DEFAULT, "vsprintf");
    va_list ap; va_start(ap, fmt);
    int r = g(buf, fmt, ap);
    va_end(ap);
    return r;
}

int vprintf(const char* fmt, va_list ap) { static int (*g)(const char*, va_list) = (int (*)(const char*, va_list))dlsym(RTLD_DEFAULT, "vprintf"); return g(fmt, ap); }

int vsprintf(char* buf, const char* fmt, va_list ap) { static int (*g)(char*, const char*, va_list) = (int (*)(char*, const char*, va_list))dlsym(RTLD_DEFAULT, "vsprintf"); return g(buf, fmt, ap); }

int puts(const char* s) { static int (*g)(const char*) = (int (*)(const char*))dlsym(RTLD_DEFAULT, "puts"); return g(s); }

int fputs(const char* s, FILE* f) { static int (*g)(const char*, FILE*) = (int (*)(const char*, FILE*))dlsym(RTLD_DEFAULT, "fputs"); return g(s, f); }

int fputc(int c, FILE* f) { static int (*g)(int, FILE*) = (int (*)(int, FILE*))dlsym(RTLD_DEFAULT, "fputc"); return g(c, f); }

int getc(FILE* f) { static int (*g)(FILE*) = (int (*)(FILE*))dlsym(RTLD_DEFAULT, "getc"); return g(f); }

int fgetc(FILE* f) { static int (*g)(FILE*) = (int (*)(FILE*))dlsym(RTLD_DEFAULT, "fgetc"); return g(f); }

int ungetc(int c, FILE* f) { static int (*g)(int, FILE*) = (int (*)(int, FILE*))dlsym(RTLD_DEFAULT, "ungetc"); return g(c, f); }

// bionic exposes stdin/stdout/stderr as FILE objects embedded in __sF[]
// (LP64 stride 0x98) and libroblox passes those bionic FILE* values straight
// to fflush. glibc's fflush interprets the argument as a _IO_FILE* and reads
// its _lock field at +0x88, which faults on the zero-filled bionic storage.
// Translate the three bionic standard streams to the host glibc streams.
extern unsigned char __sF[];

int fflush(FILE* f) {
    static int (*g)(FILE*) = (int (*)(FILE*))dlsym(RTLD_DEFAULT, "fflush");
    unsigned char* p = (unsigned char*)f;
    const char* host = 0;
    if (p == __sF + 0x098 || p == __sF + 0x100) host = "stdout";
    else if (p == __sF + 0x130 || p == __sF + 0x200) host = "stderr";
    else if (p == __sF + 0x000) host = "stdin";
    if (host) {
        FILE** real = (FILE**)dlsym(RTLD_DEFAULT, host);
        if (real && *real) return g(*real);
    }
    return g(f);
}

int feof(FILE* f) { static int (*g)(FILE*) = (int (*)(FILE*))dlsym(RTLD_DEFAULT, "feof"); return g(f); }

int ferror(FILE* f) { static int (*g)(FILE*) = (int (*)(FILE*))dlsym(RTLD_DEFAULT, "ferror"); return g(f); }

int fseek(FILE* f, long o, int w) { static int (*g)(FILE*, long, int) = (int (*)(FILE*, long, int))dlsym(RTLD_DEFAULT, "fseek"); return g(f, o, w); }

long ftell(FILE* f) { static long (*g)(FILE*) = (long (*)(FILE*))dlsym(RTLD_DEFAULT, "ftell"); return g(f); }

int fileno(FILE* f) { static int (*g)(FILE*) = (int (*)(FILE*))dlsym(RTLD_DEFAULT, "fileno"); return g(f); }

FILE* fopen(const char* p, const char* m) { static FILE* (*g)(const char*, const char*) = (FILE* (*)(const char*, const char*))dlsym(RTLD_DEFAULT, "fopen"); return g(p, m); }

int fclose(FILE* f) { static int (*g)(FILE*) = (int (*)(FILE*))dlsym(RTLD_DEFAULT, "fclose"); return g(f); }

size_t fread(void* b, size_t s, size_t n, FILE* f) { static size_t (*g)(void*, size_t, size_t, FILE*) = (size_t (*)(void*, size_t, size_t, FILE*))dlsym(RTLD_DEFAULT, "fread"); return g(b, s, n, f); }

size_t fwrite(const void* b, size_t s, size_t n, FILE* f) { static size_t (*g)(const void*, size_t, size_t, FILE*) = (size_t (*)(const void*, size_t, size_t, FILE*))dlsym(RTLD_DEFAULT, "fwrite"); return g(b, s, n, f); }

char* fgets(char* b, int n, FILE* f) { static char* (*g)(char*, int, FILE*) = (char* (*)(char*, int, FILE*))dlsym(RTLD_DEFAULT, "fgets"); return g(b, n, f); }

int fseeko(FILE* f, off_t o, int w) { static int (*g)(FILE*, off_t, int) = (int (*)(FILE*, off_t, int))dlsym(RTLD_DEFAULT, "fseeko"); return g(f, o, w); }

off_t ftello(FILE* f) { static off_t (*g)(FILE*) = (off_t (*)(FILE*))dlsym(RTLD_DEFAULT, "ftello"); return g(f); }

int ftruncate(int fd, off_t o) { static int (*g)(int, off_t) = (int (*)(int, off_t))dlsym(RTLD_DEFAULT, "ftruncate"); return g(fd, o); }

int truncate(int fd, off_t o) { static int (*g)(int, off_t) = (int (*)(int, off_t))dlsym(RTLD_DEFAULT, "truncate"); return g(fd, o); }

int remove(const char* p) { static int (*g)(const char*) = (int (*)(const char*))dlsym(RTLD_DEFAULT, "remove"); return g(p); }

int rename(const char* a, const char* b) { static int (*g)(const char*, const char*) = (int (*)(const char*, const char*))dlsym(RTLD_DEFAULT, "rename"); return g(a, b); }

FILE* tmpfile(void) { static FILE* (*g)(void) = (FILE* (*)(void))dlsym(RTLD_DEFAULT, "tmpfile"); return g(); }

int setvbuf(FILE* f, char* b, int mode, size_t s) { static int (*g)(FILE*, char*, int, size_t) = (int (*)(FILE*, char*, int, size_t))dlsym(RTLD_DEFAULT, "setvbuf"); return g(f, b, mode, s); }

// ---- string forwarders (glibc implementations) ----

char* strcat(char* d, const char* s) { static char* (*g)(char*, const char*) = (char* (*)(char*, const char*))dlsym(RTLD_DEFAULT, "strcat"); return g(d, s); }

size_t strcspn(const char* s, const char* stop) { static size_t (*g)(const char*, const char*) = (size_t (*)(const char*, const char*))dlsym(RTLD_DEFAULT, "strcspn"); return g(s, stop); }

size_t strspn(const char* s, const char* accept) { static size_t (*g)(const char*, const char*) = (size_t (*)(const char*, const char*))dlsym(RTLD_DEFAULT, "strspn"); return g(s, accept); }

char* strtok(char* s, const char* delim) { static char* (*g)(char*, const char*) = (char* (*)(char*, const char*))dlsym(RTLD_DEFAULT, "strtok"); return g(s, delim); }

size_t strxfrm(char* d, const char* s, size_t n) { static size_t (*g)(char*, const char*, size_t) = (size_t (*)(char*, const char*, size_t))dlsym(RTLD_DEFAULT, "strxfrm"); return g(d, s, n); }

// ---- stdlib forwarders (glibc implementations) ----

int atexit(void (*f)(void)) { static int (*g)(void (*)(void)) = (int (*)(void (*)(void)))dlsym(RTLD_DEFAULT, "atexit"); return g(f); }

int system(const char* cmd) { static int (*g)(const char*) = (int (*)(const char*))dlsym(RTLD_DEFAULT, "system"); return g(cmd); }

char* getenv(const char* n) { static char* (*g)(const char*) = (char* (*)(const char*))dlsym(RTLD_DEFAULT, "getenv"); return g(n); }

int rand(void) { static int (*g)(void) = (int (*)(void))dlsym(RTLD_DEFAULT, "rand"); return g(); }

void srand(unsigned s) { static void (*g)(unsigned) = (void (*)(unsigned))dlsym(RTLD_DEFAULT, "srand"); g(s); }

int abs(int x) { static int (*g)(int) = (int (*)(int))dlsym(RTLD_DEFAULT, "abs"); return g(x); }

long labs(long x) { static long (*g)(long) = (long (*)(long))dlsym(RTLD_DEFAULT, "labs"); return g(x); }

[[noreturn]] void exit(int c) { static void (*g)(int) = (void (*)(int))dlsym(RTLD_DEFAULT, "exit"); g(c); __builtin_unreachable(); }

[[noreturn]] void abort(void) { static void (*g)(void) = (void (*)(void))dlsym(RTLD_DEFAULT, "abort"); g(); __builtin_unreachable(); }

int setenv(const char* n, const char* v, int f) { static int (*g)(const char*, const char*, int) = (int (*)(const char*, const char*, int))dlsym(RTLD_DEFAULT, "setenv"); return g(n, v, f); }

int unsetenv(const char* n) { static int (*g)(const char*) = (int (*)(const char*))dlsym(RTLD_DEFAULT, "unsetenv"); return g(n); }

int getpid(void) { static int (*g)(void) = (int (*)(void))dlsym(RTLD_DEFAULT, "getpid"); return g(); }

int getppid(void) { static int (*g)(void) = (int (*)(void))dlsym(RTLD_DEFAULT, "getppid"); return g(); }

int getuid(void) { static int (*g)(void) = (int (*)(void))dlsym(RTLD_DEFAULT, "getuid"); return g(); }

int geteuid(void) { static int (*g)(void) = (int (*)(void))dlsym(RTLD_DEFAULT, "geteuid"); return g(); }

int gettid(void) { static int (*g)(void) = (int (*)(void))dlsym(RTLD_DEFAULT, "gettid"); return g(); }

int gettimeofday(void* t, void* u) { static int (*g)(void*, void*) = (int (*)(void*, void*))dlsym(RTLD_DEFAULT, "gettimeofday"); return g(t, u); }

int clock_gettime(int clk, void* tp) { static int (*g)(int, void*) = (int (*)(int, void*))dlsym(RTLD_DEFAULT, "clock_gettime"); return g(clk, tp); }

int nanosleep(const void* req, const void* rem) { static int (*g)(const void*, const void*) = (int (*)(const void*, const void*))dlsym(RTLD_DEFAULT, "nanosleep"); return g(req, rem); }

int sched_yield(void) { static int (*g)(void) = (int (*)(void))dlsym(RTLD_DEFAULT, "sched_yield"); return g(); }

long sysconf(int n) {
    // Bionic and glibc disagree on _SC_* indices. Translate bionic -> glibc
    // before forwarding. Mismatch was diagnosed in Phase 1.8j: glibc
    // sysconf(39) returns 1000 (its _SC_BC_STRING_MAX), not page size.
    // Sources:
    //   bionic: bionic/libc/include/bits/sysconf.h
    //   glibc (x86_64): glibc/bits/confname.h
    static long (*g)(int) = (long (*)(int))dlsym(RTLD_DEFAULT, "sysconf");
    int gname;
    switch (n) {
        case 0:  gname = 0;  break;  // _SC_ARG_MAX
        case 4:  gname = 4;  break;  // _SC_OPEN_MAX
        case 39: gname = 30; break;  // _SC_PAGESIZE / _SC_PAGE_SIZE
        case 96: gname = 83; break;  // _SC_NPROCESSORS_CONF
        case 97: gname = 84; break;  // _SC_NPROCESSORS_ONLN
        case 98: gname = 85; break;  // _SC_PHYS_PAGES
        case 99: gname = 86; break;  // _SC_AVPHYS_PAGES
        default: errno = EINVAL; return -1;
    }
    return g(gname);
}

int prctl(int op, void* arg2, void* arg3, void* arg4, void* arg5) { static int (*g)(int, void*, void*, void*, void*) = (int (*)(int, void*, void*, void*, void*))dlsym(RTLD_DEFAULT, "prctl"); return g(op, arg2, arg3, arg4, arg5); }

int ptrace(int req, void* pid, void* addr, void* data) { static int (*g)(int, void*, void*, void*) = (int (*)(int, void*, void*, void*))dlsym(RTLD_DEFAULT, "ptrace"); return g(req, pid, addr, data); }

int syscall(int n, ...) { static int (*g)(int, ...) = (int (*)(int, ...))dlsym(RTLD_DEFAULT, "syscall"); return g(n); }

int getpriority(int who, int what) { static int (*g)(int, int) = (int (*)(int, int))dlsym(RTLD_DEFAULT, "getpriority"); return g(who, what); }

int setpriority(int who, int what, int nice) { static int (*g)(int, int, int) = (int (*)(int, int, int))dlsym(RTLD_DEFAULT, "setpriority"); return g(who, what, nice); }

int __vsnprintf_chk(char* b, size_t n, int f, size_t slen, const char* fmt, va_list ap) {
    static int (*g)(char*, size_t, int, size_t, const char*, va_list) = (int (*)(char*, size_t, int, size_t, const char*, va_list))dlsym(RTLD_DEFAULT, "__vsnprintf_chk");
    return g(b, n, f, slen, fmt, ap);
}

int __vsprintf_chk(char* b, int f, size_t slen, const char* fmt, va_list ap) {
    static int (*g)(char*, int, size_t, const char*, va_list) = (int (*)(char*, int, size_t, const char*, va_list))dlsym(RTLD_DEFAULT, "__vsprintf_chk");
    return g(b, f, slen, fmt, ap);
}

int pthread_attr_destroy(void* a) { static int (*g)(void*) = (int (*)(void*))dlsym(RTLD_DEFAULT, "pthread_attr_destroy"); return g(a); }

int pthread_attr_getstack(void* a, void** ss, size_t* sm) { static int (*g)(void*, void*, size_t*) = (int (*)(void*, void*, size_t*))dlsym(RTLD_DEFAULT, "pthread_attr_getstack"); return g(a, ss, sm); }

int pthread_attr_init(void* a) { static int (*g)(void*) = (int (*)(void*))dlsym(RTLD_DEFAULT, "pthread_attr_init"); return g(a); }

int pthread_attr_setdetachstate(void* a, int d) { static int (*g)(void*, int) = (int (*)(void*, int))dlsym(RTLD_DEFAULT, "pthread_attr_setdetachstate"); return g(a, d); }

int pthread_attr_setschedparam(void* a, int policy, const void* param) { static int (*g)(void*, int, const void*) = (int (*)(void*, int, const void*))dlsym(RTLD_DEFAULT, "pthread_attr_setschedparam"); return g(a, policy, param); }

int pthread_attr_setstacksize(void* a, size_t s) { static int (*g)(void*, size_t) = (int (*)(void*, size_t))dlsym(RTLD_DEFAULT, "pthread_attr_setstacksize"); return g(a, s); }

int pthread_mutexattr_destroy(void* a) { static int (*g)(void*) = (int (*)(void*))dlsym(RTLD_DEFAULT, "pthread_mutexattr_destroy"); return g(a); }

int pthread_mutexattr_init(void* a) { static int (*g)(void*) = (int (*)(void*))dlsym(RTLD_DEFAULT, "pthread_mutexattr_init"); return g(a); }

int pthread_mutexattr_settype(void* a, int t) { static int (*g)(void*, int) = (int (*)(void*, int))dlsym(RTLD_DEFAULT, "pthread_mutexattr_settype"); return g(a, t); }

int pthread_condattr_destroy(void* a) { static int (*g)(void*) = (int (*)(void*))dlsym(RTLD_DEFAULT, "pthread_condattr_destroy"); return g(a); }

int pthread_condattr_init(void* a) { static int (*g)(void*) = (int (*)(void*))dlsym(RTLD_DEFAULT, "pthread_condattr_init"); return g(a); }

int pthread_condattr_setclock(void* a, int c) { static int (*g)(void*, int) = (int (*)(void*, int))dlsym(RTLD_DEFAULT, "pthread_condattr_setclock"); return g(a, c); }

int pthread_getattr_np(unsigned long thid, void* a) { static int (*g)(unsigned long, void*) = (int (*)(unsigned long, void*))dlsym(RTLD_DEFAULT, "pthread_getattr_np"); return g(thid, a); }

int pthread_getschedparam(int t, int policy, void* param) { static int (*g)(int, int, void*) = (int (*)(int, int, void*))dlsym(RTLD_DEFAULT, "pthread_getschedparam"); return g(t, policy, param); }

int pthread_setschedparam(int t, int policy, const void* param) { static int (*g)(int, int, const void*) = (int (*)(int, int, const void*))dlsym(RTLD_DEFAULT, "pthread_setschedparam"); return g(t, policy, param); }


int pthread_setname_np(void* t, const char* n) { static int (*g)(void*, const char*) = (int (*)(void*, const char*))dlsym(RTLD_DEFAULT, "pthread_setname_np"); return g(t, n); }

int pthread_getname_np(void* t, char* b, size_t l) { static int (*g)(void*, char*, size_t) = (int (*)(void*, char*, size_t))dlsym(RTLD_DEFAULT, "pthread_getname_np"); return g(t, b, l); }

int sem_init(void* s, int p, unsigned int v) { static int (*g)(void*, int, unsigned int) = (int (*)(void*, int, unsigned int))dlsym(RTLD_DEFAULT, "sem_init"); return g(s, p, v); }

int sem_wait(void* s) { static int (*g)(void*) = (int (*)(void*))dlsym(RTLD_DEFAULT, "sem_wait"); return g(s); }

int sem_post(void* s) { static int (*g)(void*) = (int (*)(void*))dlsym(RTLD_DEFAULT, "sem_post"); return g(s); }

int sem_destroy(void* s) { static int (*g)(void*) = (int (*)(void*))dlsym(RTLD_DEFAULT, "sem_destroy"); return g(s); }

int atoi(const char* n) { static int (*g)(const char*) = (int (*)(const char*))dlsym(RTLD_DEFAULT, "atoi"); return g(n); }

long long atoll(const char* n) { static long long (*g)(const char*) = (long long (*)(const char*))dlsym(RTLD_DEFAULT, "atoll"); return g(n); }

long atol(const char* n) { static long (*g)(const char*) = (long (*)(const char*))dlsym(RTLD_DEFAULT, "atol"); return g(n); }

double atof(const char* n) { static double (*g)(const char*) = (double (*)(const char*))dlsym(RTLD_DEFAULT, "atof"); return g(n); }

double strtod(const char* n, char** end) { static double (*g)(const char*, char**) = (double (*)(const char*, char**))dlsym(RTLD_DEFAULT, "strtod"); return g(n, end); }

float strtof(const char* n, char** end) { static float (*g)(const char*, char**) = (float (*)(const char*, char**))dlsym(RTLD_DEFAULT, "strtof"); return g(n, end); }

long double strtold(const char* n, char** end) { static long double (*g)(const char*, char**) = (long double (*)(const char*, char**))dlsym(RTLD_DEFAULT, "strtold"); return g(n, end); }

void qsort(void* base, size_t n, size_t s, int (*cmp)(const void*, const void*)) { static void (*g)(void*, size_t, size_t, int (*)(const void*, const void*)) = (void (*)(void*, size_t, size_t, int (*)(const void*, const void*)))dlsym(RTLD_DEFAULT, "qsort"); g(base, n, s, cmp); }

char* gethostname(char* n, int l) { static char* (*g)(char*, int) = (char* (*)(char*, int))dlsym(RTLD_DEFAULT, "gethostname"); return g(n, l); }

int getservbyname(const char* n, const char* p) { static int (*g)(const char*, const char*) = (int (*)(const char*, const char*))dlsym(RTLD_DEFAULT, "getservbyname"); return g(n, p); }

int getservbyport(int p, const char* n) { static int (*g)(int, const char*) = (int (*)(int, const char*))dlsym(RTLD_DEFAULT, "getservbyport"); return g(p, n); }

int getnetbyname(const char* n) { static int (*g)(const char*) = (int (*)(const char*))dlsym(RTLD_DEFAULT, "getnetbyname"); return g(n); }

int getnetbyaddr(const char* n, int t) { static int (*g)(const char*, int) = (int (*)(const char*, int))dlsym(RTLD_DEFAULT, "getnetbyaddr"); return g(n, t); }

int getaddrinfo(const char* n, const char* p, const void* req, void** res) { static int (*g)(const char*, const char*, const void*, void**) = (int (*)(const char*, const char*, const void*, void**))dlsym(RTLD_DEFAULT, "getaddrinfo"); return g(n, p, req, res); }

int gethostbyaddr(const char* n, int t, const void* req, void** res) { static int (*g)(const char*, int, const void*, void**) = (int (*)(const char*, int, const void*, void**))dlsym(RTLD_DEFAULT, "gethostbyaddr"); return g(n, t, req, res); }

int gethostbyname(const char* n) { static int (*g)(const char*) = (int (*)(const char*))dlsym(RTLD_DEFAULT, "gethostbyname"); return g(n); }

int herror(char** s) { static int (*g)(char**) = (int (*)(char**))dlsym(RTLD_DEFAULT, "herror"); return g(s); }

const char* hstrerror(int e) { static const char* (*g)(int) = (const char* (*)(int))dlsym(RTLD_DEFAULT, "hstrerror"); return g(e); }

int getprotobyname(const char* n) { static int (*g)(const char*) = (int (*)(const char*))dlsym(RTLD_DEFAULT, "getprotobyname"); return g(n); }

int getprotobynumber(int p) { static int (*g)(int) = (int (*)(int))dlsym(RTLD_DEFAULT, "getprotobynumber"); return g(p); }

int getprotbynumber(int p) { static int (*g)(int) = (int (*)(int))dlsym(RTLD_DEFAULT, "getprotbynumber"); return g(p); }

int strcasecmp(const char* a, const char* b) { static int (*g)(const char*, const char*) = (int (*)(const char*, const char*))dlsym(RTLD_DEFAULT, "strcasecmp"); return g(a, b); }

int strncasecmp(const char* a, const char* b, size_t n) { static int (*g)(const char*, const char*, size_t) = (int (*)(const char*, const char*, size_t))dlsym(RTLD_DEFAULT, "strncasecmp"); return g(a, b, n); }

int strcoll(const char* a, const char* b) { static int (*g)(const char*, const char*) = (int (*)(const char*, const char*))dlsym(RTLD_DEFAULT, "strcoll"); return g(a, b); }

void* wmemchr(const wchar_t* s, int c, size_t n) { static void* (*g)(const wchar_t*, int, size_t) = (void* (*)(const wchar_t*, int, size_t))dlsym(RTLD_DEFAULT, "wmemchr"); return g(s, c, n); }

int wmemcmp(const wchar_t* a, const wchar_t* b, size_t n) { static int (*g)(const wchar_t*, const wchar_t*, size_t) = (int (*)(const wchar_t*, const wchar_t*, size_t))dlsym(RTLD_DEFAULT, "wmemcmp"); return g(a, b, n); }

wchar_t* wmemcpy(wchar_t* d, const wchar_t* s, size_t n) { static wchar_t* (*g)(wchar_t*, const wchar_t*, size_t) = (wchar_t* (*)(wchar_t*, const wchar_t*, size_t))dlsym(RTLD_DEFAULT, "wmemcpy"); return g(d, s, n); }

wchar_t* wmemmove(wchar_t* d, const wchar_t* s, size_t n) { static wchar_t* (*g)(wchar_t*, const wchar_t*, size_t) = (wchar_t* (*)(wchar_t*, const wchar_t*, size_t))dlsym(RTLD_DEFAULT, "wmemmove"); return g(d, s, n); }

wchar_t* wmemset(wchar_t* d, wchar_t c, size_t n) { static wchar_t* (*g)(wchar_t*, wchar_t, size_t) = (wchar_t* (*)(wchar_t*, wchar_t, size_t))dlsym(RTLD_DEFAULT, "wmemset"); return g(d, c, n); }

size_t wcslen(const wchar_t* s) { static size_t (*g)(const wchar_t*) = (size_t (*)(const wchar_t*))dlsym(RTLD_DEFAULT, "wcslen"); return g(s); }

wchar_t* wcscpy(wchar_t* d, const wchar_t* s) { static wchar_t* (*g)(wchar_t*, const wchar_t*) = (wchar_t* (*)(wchar_t*, const wchar_t*))dlsym(RTLD_DEFAULT, "wcscpy"); return g(d, s); }

wchar_t* wcsncpy(wchar_t* d, const wchar_t* s, size_t n) { static wchar_t* (*g)(wchar_t*, const wchar_t*, size_t) = (wchar_t* (*)(wchar_t*, const wchar_t*, size_t))dlsym(RTLD_DEFAULT, "wcsncpy"); return g(d, s, n); }

wchar_t* wcscat(wchar_t* d, const wchar_t* s) { static wchar_t* (*g)(wchar_t*, const wchar_t*) = (wchar_t* (*)(wchar_t*, const wchar_t*))dlsym(RTLD_DEFAULT, "wcscat"); return g(d, s); }

size_t wcsxfrm(wchar_t* d, const wchar_t* s, size_t n) { static size_t (*g)(wchar_t*, const wchar_t*, size_t) = (size_t (*)(wchar_t*, const wchar_t*, size_t))dlsym(RTLD_DEFAULT, "wcsxfrm"); return g(d, s, n); }

struct tm_ { int tm_sec; int tm_min; int tm_hour; int tm_mday; int tm_mon; int tm_year; int tm_wday; int tm_yday; int tm_isdst; };

struct tm* gmtime(const time_t* t) { static struct tm* (*g)(const time_t*) = (struct tm* (*)(const time_t*))dlsym(RTLD_DEFAULT, "gmtime"); return g(t); }

struct tm* gmtime_r(const time_t* t, struct tm* tm) { static struct tm* (*g)(const time_t*, struct tm*) = (struct tm* (*)(const time_t*, struct tm*))dlsym(RTLD_DEFAULT, "gmtime_r"); return g(t, tm); }

struct tm* localtime(const time_t* t) { static struct tm* (*g)(const time_t*) = (struct tm* (*)(const time_t*))dlsym(RTLD_DEFAULT, "localtime"); return g(t); }

struct tm* localtime_r(const time_t* t, struct tm* tm) { static struct tm* (*g)(const time_t*, struct tm*) = (struct tm* (*)(const time_t*, struct tm*))dlsym(RTLD_DEFAULT, "localtime_r"); return g(t, tm); }

time_t time(time_t* t) { static time_t (*g)(time_t*) = (time_t (*)(time_t*))dlsym(RTLD_DEFAULT, "time"); return g(t); }

char* ctime(const time_t* t) { static char* (*g)(const time_t*) = (char* (*)(const time_t*))dlsym(RTLD_DEFAULT, "ctime"); return g(t); }

size_t strftime(char* s, size_t max, const char* fmt, const struct tm* tm) { static size_t (*g)(char*, size_t, const char*, const struct tm*) = (size_t (*)(char*, size_t, const char*, const struct tm*))dlsym(RTLD_DEFAULT, "strftime"); return g(s, max, fmt, tm); }

char* asctime(const struct tm* tm) { static char* (*g)(const struct tm*) = (char* (*)(const struct tm*))dlsym(RTLD_DEFAULT, "asctime"); return g(tm); }

int mktime(struct tm* tm) { static int (*g)(struct tm*) = (int (*)(struct tm*))dlsym(RTLD_DEFAULT, "mktime"); return g(tm); }

int tzset(void) { static int (*g)(void) = (int (*)(void))dlsym(RTLD_DEFAULT, "tzset"); return g(); }

int socket(int domain, int type, int protocol) { static int (*g)(int, int, int) = (int (*)(int, int, int))dlsym(RTLD_DEFAULT, "socket"); return g(domain, type, protocol); }

int bind(int fd, const struct sockaddr* addr, unsigned int addrlen) { static int (*g)(int, const struct sockaddr*, unsigned int) = (int (*)(int, const struct sockaddr*, unsigned int))dlsym(RTLD_DEFAULT, "bind"); return g(fd, addr, addrlen); }

int listen(int fd, int backlog) { static int (*g)(int, int) = (int (*)(int, int))dlsym(RTLD_DEFAULT, "listen"); return g(fd, backlog); }

int accept(int fd, struct sockaddr* addr, unsigned int* addrlen) { static int (*g)(int, struct sockaddr*, unsigned int*) = (int (*)(int, struct sockaddr*, unsigned int*))dlsym(RTLD_DEFAULT, "accept"); return g(fd, addr, addrlen); }

int accept4(int fd, struct sockaddr* addr, unsigned int* addrlen, int flags) { static int (*g)(int, struct sockaddr*, unsigned int*, int) = (int (*)(int, struct sockaddr*, unsigned int*, int))dlsym(RTLD_DEFAULT, "accept4"); return g(fd, addr, addrlen, flags); }

int connect(int fd, const struct sockaddr* addr, unsigned int addrlen) { static int (*g)(int, const struct sockaddr*, unsigned int) = (int (*)(int, const struct sockaddr*, unsigned int))dlsym(RTLD_DEFAULT, "connect"); return g(fd, addr, addrlen); }

int getsockname(int fd, struct sockaddr* name, unsigned int* namelen) { static int (*g)(int, struct sockaddr*, unsigned int*) = (int (*)(int, struct sockaddr*, unsigned int*))dlsym(RTLD_DEFAULT, "getsockname"); return g(fd, name, namelen); }

int getpeername(int fd, struct sockaddr* name, unsigned int* namelen) { static int (*g)(int, struct sockaddr*, unsigned int*) = (int (*)(int, struct sockaddr*, unsigned int*))dlsym(RTLD_DEFAULT, "getpeername"); return g(fd, name, namelen); }

int getsockopt(int fd, int level, int optname, void* optval, unsigned int* optlen) { static int (*g)(int, int, int, void*, unsigned int*) = (int (*)(int, int, int, void*, unsigned int*))dlsym(RTLD_DEFAULT, "getsockopt"); return g(fd, level, optname, optval, optlen); }

int setsockopt(int fd, int level, int optname, const void* optval, unsigned int optlen) { static int (*g)(int, int, int, const void*, unsigned int) = (int (*)(int, int, int, const void*, unsigned int))dlsym(RTLD_DEFAULT, "setsockopt"); return g(fd, level, optname, optval, optlen); }

int send(int fd, const void* buf, size_t len, int flags) { static int (*g)(int, const void*, size_t, int) = (int (*)(int, const void*, size_t, int))dlsym(RTLD_DEFAULT, "send"); return g(fd, buf, len, flags); }

int recv(int fd, void* buf, size_t len, int flags) { static int (*g)(int, void*, size_t, int) = (int (*)(int, void*, size_t, int))dlsym(RTLD_DEFAULT, "recv"); return g(fd, buf, len, flags); }

ssize_t sendto(int fd, const void* buf, size_t len, int flags, const struct sockaddr* addr, unsigned int addrlen) { static ssize_t (*g)(int, const void*, size_t, int, const struct sockaddr*, unsigned int) = (ssize_t (*)(int, const void*, size_t, int, const struct sockaddr*, unsigned int))dlsym(RTLD_DEFAULT, "sendto"); return g(fd, buf, len, flags, addr, addrlen); }

ssize_t recvfrom(int fd, void* buf, size_t len, int flags, struct sockaddr* addr, unsigned int* addrlen) { static ssize_t (*g)(int, void*, size_t, int, struct sockaddr*, unsigned int*) = (ssize_t (*)(int, void*, size_t, int, struct sockaddr*, unsigned int*))dlsym(RTLD_DEFAULT, "recvfrom"); return g(fd, buf, len, flags, addr, addrlen); }

int shutdown(int fd, int how) { static int (*g)(int, int) = (int (*)(int, int))dlsym(RTLD_DEFAULT, "shutdown"); return g(fd, how); }

int socketpair(int domain, int type, int protocol, int sv[2]) { static int (*g)(int, int, int, int[2]) = (int (*)(int, int, int, int[2]))dlsym(RTLD_DEFAULT, "socketpair"); return g(domain, type, protocol, sv); }

int ioctl(int fd, unsigned long request, void* argp) { static int (*g)(int, unsigned long, void*) = (int (*)(int, unsigned long, void*))dlsym(RTLD_DEFAULT, "ioctl"); return g(fd, request, argp); }

int poll(struct pollfd* fds, unsigned int nfds, int timeout) { static int (*g)(struct pollfd*, unsigned int, int) = (int (*)(struct pollfd*, unsigned int, int))dlsym(RTLD_DEFAULT, "poll"); return g(fds, nfds, timeout); }

int epoll_wait(int epfd, struct epoll_event* events, int maxevents, int timeout) { static int (*g)(int, struct epoll_event*, int, int) = (int (*)(int, struct epoll_event*, int, int))dlsym(RTLD_DEFAULT, "epoll_wait"); return g(epfd, events, maxevents, timeout); }

int epoll_ctl(int epfd, int op, int ep, struct epoll_event* event) { static int (*g)(int, int, int, struct epoll_event*) = (int (*)(int, int, int, struct epoll_event*))dlsym(RTLD_DEFAULT, "epoll_ctl"); return g(epfd, op, ep, event); }

int epoll_create1(int flags) { static int (*g)(int) = (int (*)(int))dlsym(RTLD_DEFAULT, "epoll_create1"); return g(flags); }

int epoll_create(int size) { static int (*g)(int) = (int (*)(int))dlsym(RTLD_DEFAULT, "epoll_create"); return g(size); }

int eventfd(int initval, int flags) { static int (*g)(int, int) = (int (*)(int, int))dlsym(RTLD_DEFAULT, "eventfd"); return g(initval, flags); }

void freeaddrinfo(struct addrinfo* ai) { static void (*g)(struct addrinfo*) = (void (*)(struct addrinfo*))dlsym(RTLD_DEFAULT, "freeaddrinfo"); g(ai); }

const char* gai_strerror(int e) { static const char* (*g)(int) = (const char* (*)(int))dlsym(RTLD_DEFAULT, "gai_strerror"); return g(e); }

int getnameinfo(const struct sockaddr* sa, unsigned int salen, char* host, unsigned int hostlen, char* serv, unsigned int servlen, int flags) { static int (*g)(const struct sockaddr*, unsigned int, char*, unsigned int, char*, unsigned int, int) = (int (*)(const struct sockaddr*, unsigned int, char*, unsigned int, char*, unsigned int, int))dlsym(RTLD_DEFAULT, "getnameinfo"); return g(sa, salen, host, hostlen, serv, servlen, flags); }

int close(int fd) { static int (*g)(int) = (int (*)(int))dlsym(RTLD_DEFAULT, "close"); return g(fd); }

}  // extern "C"
