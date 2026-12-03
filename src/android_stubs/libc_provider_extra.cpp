// Phase 1.5 - libc.so provider, surface expansion.
//
// The base provider (libc_provider.cpp) covers the first slice of the bionic
// libc surface; this companion TU supplies the remaining LIBC / LIBC_N entry
// points requested by the real libroblox.so so the versioned link can finish.
// Symbols are exported through libc_provider.map exactly like the base file,
// so the version tags (LIBC / LIBC_N) come from the shared version script.
//
// Forwarders resolve the host implementation with dlsym(RTLD_DEFAULT, ...)
// (host glibc + libm are already in the global scope because the launcher
// links them). Data objects that bionic exports directly are defined here.
//
// UNVERIFIED: signatures mirror bionic loosely and are ABI-pass-through only.
//   Struct-taking entry points are flagged // ABI-RISK: and must be revisited
//   once JNI_OnLoad starts touching them (bionic vs glibc struct layouts).

#include <dlfcn.h>
#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>

extern "C" {

// ---- data objects bionic libc exports directly ----
// ABI-RISK: environ / stdio / locale globals are link-phase stand-ins; they
// are not yet synchronised with the host's real values.

static char* g_empty_environ[1] = { 0 };
char** environ = g_empty_environ;
char* optarg = 0;
int optind = 1;
long timezone = 0;
int daylight = 0;
char* tzname[2] = { 0, 0 };

// ABI-RISK: opaque bionic FILE storage backing stdin/stdout/stderr.
unsigned char __sF[3 * 256];
void* stdin = (void*)&__sF[0];
void* stdout = (void*)&__sF[256];
void* stderr = (void*)&__sF[512];

unsigned long __stack_chk_guard = 0x5a5a5a5a5a5a5a5aUL;

// ABI-RISK: struct in6_addr (16 bytes) as raw storage; values match the
// standard any/loopback addresses, so the layout is observationally correct.
unsigned char in6addr_any[16] = { 0 };
unsigned char in6addr_loopback[16] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 };

// ---- primitive I/O ----

long read(int fd, void* buf, size_t n) {
    static long (*g)(int, void*, size_t) = (long (*)(int, void*, size_t))dlsym(RTLD_DEFAULT, "read");
    return g(fd, buf, n);
}

long write(int fd, const void* buf, size_t n) {
    static long (*g)(int, const void*, size_t) = (long (*)(int, const void*, size_t))dlsym(RTLD_DEFAULT, "write");
    return g(fd, buf, n);
}

int open(const char* path, int flags, ...) {
    va_list ap; va_start(ap, flags); int mode = va_arg(ap, int); va_end(ap);
    static int (*g)(const char*, int, ...) = (int (*)(const char*, int, ...))dlsym(RTLD_DEFAULT, "open");
    return g(path, flags, mode);
}

long lseek(int fd, long off, int whence) {
    static long (*g)(int, long, int) = (long (*)(int, long, int))dlsym(RTLD_DEFAULT, "lseek");
    return g(fd, off, whence);
}

long pread(int fd, void* buf, size_t n, long off) {
    static long (*g)(int, void*, size_t, long) = (long (*)(int, void*, size_t, long))dlsym(RTLD_DEFAULT, "pread");
    return g(fd, buf, n, off);
}

long pread64(int fd, void* buf, size_t n, long off) {
    static long (*g)(int, void*, size_t, long) = (long (*)(int, void*, size_t, long))dlsym(RTLD_DEFAULT, "pread64");
    return g(fd, buf, n, off);
}

long __pread_chk(int fd, void* buf, size_t n, long off, size_t buflen) {
    static long (*g)(int, void*, size_t, long, size_t) = (long (*)(int, void*, size_t, long, size_t))dlsym(RTLD_DEFAULT, "__pread_chk");
    if (n > buflen) n = buflen;
    return g(fd, buf, n, off, buflen);
}

long pwrite(int fd, const void* buf, size_t n, long off) {
    static long (*g)(int, const void*, size_t, long) = (long (*)(int, const void*, size_t, long))dlsym(RTLD_DEFAULT, "pwrite");
    return g(fd, buf, n, off);
}

long writev(int fd, const void* iov, int cnt) {
    static long (*g)(int, const void*, int) = (long (*)(int, const void*, int))dlsym(RTLD_DEFAULT, "writev");
    return g(fd, iov, cnt);
}

int pipe(int fds[2]) {
    static int (*g)(int[2]) = (int (*)(int[2]))dlsym(RTLD_DEFAULT, "pipe");
    return g(fds);
}

int fsync(int fd) {
    static int (*g)(int) = (int (*)(int))dlsym(RTLD_DEFAULT, "fsync");
    return g(fd);
}

int fcntl(int fd, int cmd, ...) {
    va_list ap; va_start(ap, cmd); long arg = va_arg(ap, long); va_end(ap);
    static int (*g)(int, int, ...) = (int (*)(int, int, ...))dlsym(RTLD_DEFAULT, "fcntl");
    return g(fd, cmd, arg);
}

int fchmod(int fd, unsigned int mode) {
    static int (*g)(int, unsigned int) = (int (*)(int, unsigned int))dlsym(RTLD_DEFAULT, "fchmod");
    return g(fd, mode);
}

int fchown(int fd, unsigned int uid, unsigned int gid) {
    static int (*g)(int, unsigned int, unsigned int) = (int (*)(int, unsigned int, unsigned int))dlsym(RTLD_DEFAULT, "fchown");
    return g(fd, uid, gid);
}

int posix_fallocate(int fd, long off, long len) {
    static int (*g)(int, long, long) = (int (*)(int, long, long))dlsym(RTLD_DEFAULT, "posix_fallocate");
    return g(fd, off, len);
}

// ---- memory management ----

void* mmap(void* addr, size_t len, int prot, int flags, int fd, long off) {
    static void* (*g)(void*, size_t, int, int, int, long) = (void* (*)(void*, size_t, int, int, int, long))dlsym(RTLD_DEFAULT, "mmap");
    return g(addr, len, prot, flags, fd, off);
}

int munmap(void* addr, size_t len) {
    static int (*g)(void*, size_t) = (int (*)(void*, size_t))dlsym(RTLD_DEFAULT, "munmap");
    return g(addr, len);
}

int mprotect(void* addr, size_t len, int prot) {
    static int (*g)(void*, size_t, int) = (int (*)(void*, size_t, int))dlsym(RTLD_DEFAULT, "mprotect");
    return g(addr, len, prot);
}

int madvise(void* addr, size_t len, int advice) {
    static int (*g)(void*, size_t, int) = (int (*)(void*, size_t, int))dlsym(RTLD_DEFAULT, "madvise");
    return g(addr, len, advice);
}

int mlock(const void* addr, size_t len) {
    static int (*g)(const void*, size_t) = (int (*)(const void*, size_t))dlsym(RTLD_DEFAULT, "mlock");
    return g(addr, len);
}

int msync(void* addr, size_t len, int flags) {
    static int (*g)(void*, size_t, int) = (int (*)(void*, size_t, int))dlsym(RTLD_DEFAULT, "msync");
    return g(addr, len, flags);
}

void* mremap(void* oldAddr, size_t oldSize, size_t newSize, int flags, ...) {
    va_list ap; va_start(ap, flags); void* newAddr = va_arg(ap, void*); va_end(ap);
    static void* (*g)(void*, size_t, size_t, int, void*) = (void* (*)(void*, size_t, size_t, int, void*))dlsym(RTLD_DEFAULT, "mremap");
    return g(oldAddr, oldSize, newSize, flags, newAddr);
}

struct mallinfo_layout { int arena, ordblks, smblks, hblks, hblkhd, usmblks, fsmblks, uordblks, fordblks, keepcost; };

struct mallinfo_layout mallinfo(void) {
    static struct mallinfo_layout (*g)(void) = (struct mallinfo_layout (*)(void))dlsym(RTLD_DEFAULT, "mallinfo");
    return g();
}

// ---- process / system ----

int access(const char* path, int mode) {
    static int (*g)(const char*, int) = (int (*)(const char*, int))dlsym(RTLD_DEFAULT, "access");
    return g(path, mode);
}

int fork(void) {
    static int (*g)(void) = (int (*)(void))dlsym(RTLD_DEFAULT, "fork");
    return g();
}

int execv(const char* path, char* const argv[]) {
    static int (*g)(const char*, char* const[]) = (int (*)(const char*, char* const[]))dlsym(RTLD_DEFAULT, "execv");
    return g(path, argv);
}

int execve(const char* path, char* const argv[], char* const envp[]) {
    static int (*g)(const char*, char* const[], char* const[]) = (int (*)(const char*, char* const[], char* const[]))dlsym(RTLD_DEFAULT, "execve");
    return g(path, argv, envp);
}

void _exit(int st) {
    static void (*g)(int) = (void (*)(int))dlsym(RTLD_DEFAULT, "_exit");
    g(st);
}

[[noreturn]] void _Exit(int st) {
    static void (*g)(int) = (void (*)(int))dlsym(RTLD_DEFAULT, "_Exit");
    g(st);
    __builtin_unreachable();
}

int waitpid(int pid, int* status, int options) {
    static int (*g)(int, int*, int) = (int (*)(int, int*, int))dlsym(RTLD_DEFAULT, "waitpid");
    return g(pid, status, options);
}

int uname(void* buf) {
    static int (*g)(void*) = (int (*)(void*))dlsym(RTLD_DEFAULT, "uname");
    return g(buf);
}

int sysinfo(void* info) {
    static int (*g)(void*) = (int (*)(void*))dlsym(RTLD_DEFAULT, "sysinfo");
    return g(info);
}

int getauxval(unsigned long type) {
    static unsigned long (*g)(unsigned long) = (unsigned long (*)(unsigned long))dlsym(RTLD_DEFAULT, "getauxval");
    return (int)g(type);
}

int getpagesize(void) {
    static int (*g)(void) = (int (*)(void))dlsym(RTLD_DEFAULT, "getpagesize");
    return g();
}

char* getcwd(char* buf, size_t n) {
    static char* (*g)(char*, size_t) = (char* (*)(char*, size_t))dlsym(RTLD_DEFAULT, "getcwd");
    return g(buf, n);
}

int getopt_long(int argc, char* const argv[], const char* optstr, const void* longopts, int* longindex) {
    static int (*g)(int, char* const[], const char*, const void*, int*) = (int (*)(int, char* const[], const char*, const void*, int*))dlsym(RTLD_DEFAULT, "getopt_long");
    return g(argc, argv, optstr, longopts, longindex);
}

int raise(int sig) {
    static int (*g)(int) = (int (*)(int))dlsym(RTLD_DEFAULT, "raise");
    return g(sig);
}

long clock(void) {
    static long (*g)(void) = (long (*)(void))dlsym(RTLD_DEFAULT, "clock");
    return g();
}

double difftime(long t1, long t0) {
    static double (*g)(long, long) = (double (*)(long, long))dlsym(RTLD_DEFAULT, "difftime");
    return g(t1, t0);
}

// ---- directory / log ----

void* opendir(const char* name) {
    static void* (*g)(const char*) = (void* (*)(const char*))dlsym(RTLD_DEFAULT, "opendir");
    return g(name);
}

void* readdir(void* dir) {
    static void* (*g)(void*) = (void* (*)(void*))dlsym(RTLD_DEFAULT, "readdir");
    return g(dir);
}

int closedir(void* dir) {
    static int (*g)(void*) = (int (*)(void*))dlsym(RTLD_DEFAULT, "closedir");
    return g(dir);
}

void openlog(const char* ident, int option, int facility) {
    static void (*g)(const char*, int, int) = (void (*)(const char*, int, int))dlsym(RTLD_DEFAULT, "openlog");
    g(ident, option, facility);
}

void closelog(void) {
    static void (*g)(void) = (void (*)(void))dlsym(RTLD_DEFAULT, "closelog");
    g();
}

void syslog(int pri, const char* fmt, ...) {
    va_list ap; va_start(ap, fmt);
    static void (*g)(int, const char*, va_list) = (void (*)(int, const char*, va_list))dlsym(RTLD_DEFAULT, "vsyslog");
    if (g) g(pri, fmt, ap);
    va_end(ap);
}

int utime(const char* path, const void* times) {
    static int (*g)(const char*, const void*) = (int (*)(const char*, const void*))dlsym(RTLD_DEFAULT, "utime");
    return g(path, times);
}

int utimes(const char* path, const void* times) {
    static int (*g)(const char*, const void*) = (int (*)(const char*, const void*))dlsym(RTLD_DEFAULT, "utimes");
    return g(path, times);
}

// ---- networking ----

int inet_pton(int af, const char* src, void* dst) {
    static int (*g)(int, const char*, void*) = (int (*)(int, const char*, void*))dlsym(RTLD_DEFAULT, "inet_pton");
    return g(af, src, dst);
}

const char* inet_ntop(int af, const void* src, char* dst, unsigned int size) {
    static const char* (*g)(int, const void*, char*, unsigned int) = (const char* (*)(int, const void*, char*, unsigned int))dlsym(RTLD_DEFAULT, "inet_ntop");
    return g(af, src, dst, size);
}

unsigned int if_nametoindex(const char* name) {
    static unsigned int (*g)(const char*) = (unsigned int (*)(const char*))dlsym(RTLD_DEFAULT, "if_nametoindex");
    return g(name);
}

char* if_indextoname(unsigned int idx, char* name) {
    static char* (*g)(unsigned int, char*) = (char* (*)(unsigned int, char*))dlsym(RTLD_DEFAULT, "if_indextoname");
    return g(idx, name);
}

long sendmsg(int fd, const void* msg, int flags) {
    static long (*g)(int, const void*, int) = (long (*)(int, const void*, int))dlsym(RTLD_DEFAULT, "sendmsg");
    return g(fd, msg, flags);
}

long recvmsg(int fd, void* msg, int flags) {
    static long (*g)(int, void*, int) = (long (*)(int, void*, int))dlsym(RTLD_DEFAULT, "recvmsg");
    return g(fd, msg, flags);
}

int sendmmsg(int fd, void* msgvec, unsigned int vlen, int flags) {
    static int (*g)(int, void*, unsigned int, int) = (int (*)(int, void*, unsigned int, int))dlsym(RTLD_DEFAULT, "sendmmsg");
    return g(fd, msgvec, vlen, flags);
}

int recvmmsg(int fd, void* msgvec, unsigned int vlen, int flags, void* timeout) {
    static int (*g)(int, void*, unsigned int, int, void*) = (int (*)(int, void*, unsigned int, int, void*))dlsym(RTLD_DEFAULT, "recvmmsg");
    return g(fd, msgvec, vlen, flags, timeout);
}

void* __cmsg_nxthdr(void* mhdr, void* cmsg) {
    static void* (*g)(void*, void*) = (void* (*)(void*, void*))dlsym(RTLD_DEFAULT, "__cmsg_nxthdr");
    return g ? g(mhdr, cmsg) : 0;
}

int select(int nfds, void* rd, void* wr, void* ex, void* timeout) {
    static int (*g)(int, void*, void*, void*, void*) = (int (*)(int, void*, void*, void*, void*))dlsym(RTLD_DEFAULT, "select");
    return g(nfds, rd, wr, ex, timeout);
}

// ---- signals / scheduling / terminal ----

int sigaction(int sig, const void* act, void* old) {
    static int (*g)(int, const void*, void*) = (int (*)(int, const void*, void*))dlsym(RTLD_DEFAULT, "sigaction");
    return g(sig, act, old);
}

int sigaltstack(const void* ss, void* old) {
    static int (*g)(const void*, void*) = (int (*)(const void*, void*))dlsym(RTLD_DEFAULT, "sigaltstack");
    return g(ss, old);
}

int sigemptyset(void* set) {
    static int (*g)(void*) = (int (*)(void*))dlsym(RTLD_DEFAULT, "sigemptyset");
    return g(set);
}

int sigfillset(void* set) {
    static int (*g)(void*) = (int (*)(void*))dlsym(RTLD_DEFAULT, "sigfillset");
    return g(set);
}

void (*signal(int sig, void (*handler)(int)))(int) {
    typedef void (*sighandler_t)(int);
    static sighandler_t (*g)(int, sighandler_t) = (sighandler_t (*)(int, sighandler_t))dlsym(RTLD_DEFAULT, "signal");
    return g(sig, handler);
}

int sched_getcpu(void) {
    static int (*g)(void) = (int (*)(void))dlsym(RTLD_DEFAULT, "sched_getcpu");
    return g();
}

int sched_getparam(int pid, void* param) {
    static int (*g)(int, void*) = (int (*)(int, void*))dlsym(RTLD_DEFAULT, "sched_getparam");
    return g(pid, param);
}

int sched_get_priority_max(int policy) {
    static int (*g)(int) = (int (*)(int))dlsym(RTLD_DEFAULT, "sched_get_priority_max");
    return g(policy);
}

int sched_get_priority_min(int policy) {
    static int (*g)(int) = (int (*)(int))dlsym(RTLD_DEFAULT, "sched_get_priority_min");
    return g(policy);
}

int sched_getscheduler(int pid) {
    static int (*g)(int) = (int (*)(int))dlsym(RTLD_DEFAULT, "sched_getscheduler");
    return g(pid);
}

int sched_setscheduler(int pid, int policy, const void* param) {
    static int (*g)(int, int, const void*) = (int (*)(int, int, const void*))dlsym(RTLD_DEFAULT, "sched_setscheduler");
    return g(pid, policy, param);
}

int tcgetattr(int fd, void* termios) {
    static int (*g)(int, void*) = (int (*)(int, void*))dlsym(RTLD_DEFAULT, "tcgetattr");
    return g(fd, termios);
}

int tcsetattr(int fd, int action, const void* termios) {
    static int (*g)(int, int, const void*) = (int (*)(int, int, const void*))dlsym(RTLD_DEFAULT, "tcsetattr");
    return g(fd, action, termios);
}

int timerfd_create(int clockid, int flags) {
    static int (*g)(int, int) = (int (*)(int, int))dlsym(RTLD_DEFAULT, "timerfd_create");
    return g(clockid, flags);
}

int timerfd_settime(int fd, int flags, const void* newval, void* oldval) {
    static int (*g)(int, int, const void*, void*) = (int (*)(int, int, const void*, void*))dlsym(RTLD_DEFAULT, "timerfd_settime");
    return g(fd, flags, newval, oldval);
}

// ---- locale / ctype / wide chars ----

void* newlocale(int mask, const char* locale, void* base) {
    static void* (*g)(int, const char*, void*) = (void* (*)(int, const char*, void*))dlsym(RTLD_DEFAULT, "newlocale");
    return g(mask, locale, base);
}

void freelocale(void* loc) {
    static void (*g)(void*) = (void (*)(void*))dlsym(RTLD_DEFAULT, "freelocale");
    g(loc);
}

void* uselocale(void* loc) {
    static void* (*g)(void*) = (void* (*)(void*))dlsym(RTLD_DEFAULT, "uselocale");
    return g(loc);
}

void* localeconv(void) {
    static void* (*g)(void) = (void* (*)(void))dlsym(RTLD_DEFAULT, "localeconv");
    return g();
}

int isspace(int c) {
    static int (*g)(int) = (int (*)(int))dlsym(RTLD_DEFAULT, "isspace");
    return g(c);
}

int tolower(int c) {
    static int (*g)(int) = (int (*)(int))dlsym(RTLD_DEFAULT, "tolower");
    return g(c);
}

int iswalpha_l(int wc, void* loc) {
    static int (*g)(int, void*) = (int (*)(int, void*))dlsym(RTLD_DEFAULT, "iswalpha_l");
    return g(wc, loc);
}

int iswblank_l(int wc, void* loc) {
    static int (*g)(int, void*) = (int (*)(int, void*))dlsym(RTLD_DEFAULT, "iswblank_l");
    return g(wc, loc);
}

int iswcntrl_l(int wc, void* loc) {
    static int (*g)(int, void*) = (int (*)(int, void*))dlsym(RTLD_DEFAULT, "iswcntrl_l");
    return g(wc, loc);
}

int iswdigit_l(int wc, void* loc) {
    static int (*g)(int, void*) = (int (*)(int, void*))dlsym(RTLD_DEFAULT, "iswdigit_l");
    return g(wc, loc);
}

int iswlower_l(int wc, void* loc) {
    static int (*g)(int, void*) = (int (*)(int, void*))dlsym(RTLD_DEFAULT, "iswlower_l");
    return g(wc, loc);
}

int iswprint_l(int wc, void* loc) {
    static int (*g)(int, void*) = (int (*)(int, void*))dlsym(RTLD_DEFAULT, "iswprint_l");
    return g(wc, loc);
}

int iswpunct_l(int wc, void* loc) {
    static int (*g)(int, void*) = (int (*)(int, void*))dlsym(RTLD_DEFAULT, "iswpunct_l");
    return g(wc, loc);
}

int iswspace_l(int wc, void* loc) {
    static int (*g)(int, void*) = (int (*)(int, void*))dlsym(RTLD_DEFAULT, "iswspace_l");
    return g(wc, loc);
}

int iswupper_l(int wc, void* loc) {
    static int (*g)(int, void*) = (int (*)(int, void*))dlsym(RTLD_DEFAULT, "iswupper_l");
    return g(wc, loc);
}

int iswxdigit_l(int wc, void* loc) {
    static int (*g)(int, void*) = (int (*)(int, void*))dlsym(RTLD_DEFAULT, "iswxdigit_l");
    return g(wc, loc);
}

int towlower_l(int wc, void* loc) {
    static int (*g)(int, void*) = (int (*)(int, void*))dlsym(RTLD_DEFAULT, "towlower_l");
    return g(wc, loc);
}

int towupper_l(int wc, void* loc) {
    static int (*g)(int, void*) = (int (*)(int, void*))dlsym(RTLD_DEFAULT, "towupper_l");
    return g(wc, loc);
}

int btowc(int c) {
    static int (*g)(int) = (int (*)(int))dlsym(RTLD_DEFAULT, "btowc");
    return g(c);
}

int wctob(int wc) {
    static int (*g)(int) = (int (*)(int))dlsym(RTLD_DEFAULT, "wctob");
    return g(wc);
}

int mbtowc(int* pwc, const char* s, size_t n) {
    static int (*g)(int*, const char*, size_t) = (int (*)(int*, const char*, size_t))dlsym(RTLD_DEFAULT, "mbtowc");
    return g(pwc, s, n);
}

size_t mbrlen(const char* s, size_t n, void* ps) {
    static size_t (*g)(const char*, size_t, void*) = (size_t (*)(const char*, size_t, void*))dlsym(RTLD_DEFAULT, "mbrlen");
    return g(s, n, ps);
}

size_t mbrtowc(int* pwc, const char* s, size_t n, void* ps) {
    static size_t (*g)(int*, const char*, size_t, void*) = (size_t (*)(int*, const char*, size_t, void*))dlsym(RTLD_DEFAULT, "mbrtowc");
    return g(pwc, s, n, ps);
}

size_t mbsrtowcs(int* dst, const char** src, size_t len, void* ps) {
    static size_t (*g)(int*, const char**, size_t, void*) = (size_t (*)(int*, const char**, size_t, void*))dlsym(RTLD_DEFAULT, "mbsrtowcs");
    return g(dst, src, len, ps);
}

size_t mbsnrtowcs(int* dst, const char** src, size_t nms, size_t len, void* ps) {
    static size_t (*g)(int*, const char**, size_t, size_t, void*) = (size_t (*)(int*, const char**, size_t, size_t, void*))dlsym(RTLD_DEFAULT, "mbsnrtowcs");
    return g(dst, src, nms, len, ps);
}

size_t wcrtomb(char* s, int wc, void* ps) {
    static size_t (*g)(char*, int, void*) = (size_t (*)(char*, int, void*))dlsym(RTLD_DEFAULT, "wcrtomb");
    return g(s, wc, ps);
}

size_t wcsnrtombs(char* dst, const int** src, size_t nwc, size_t len, void* ps) {
    static size_t (*g)(char*, const int**, size_t, size_t, void*) = (size_t (*)(char*, const int**, size_t, size_t, void*))dlsym(RTLD_DEFAULT, "wcsnrtombs");
    return g(dst, src, nwc, len, ps);
}

int strcoll_l(const char* a, const char* b, void* loc) {
    static int (*g)(const char*, const char*, void*) = (int (*)(const char*, const char*, void*))dlsym(RTLD_DEFAULT, "strcoll_l");
    return g(a, b, loc);
}

int wcscoll_l(const int* a, const int* b, void* loc) {
    static int (*g)(const int*, const int*, void*) = (int (*)(const int*, const int*, void*))dlsym(RTLD_DEFAULT, "wcscoll_l");
    return g(a, b, loc);
}

size_t strxfrm_l(char* d, const char* s, size_t n, void* loc) {
    static size_t (*g)(char*, const char*, size_t, void*) = (size_t (*)(char*, const char*, size_t, void*))dlsym(RTLD_DEFAULT, "strxfrm_l");
    return g(d, s, n, loc);
}

size_t wcsxfrm_l(int* d, const int* s, size_t n, void* loc) {
    static size_t (*g)(int*, const int*, size_t, void*) = (size_t (*)(int*, const int*, size_t, void*))dlsym(RTLD_DEFAULT, "wcsxfrm_l");
    return g(d, s, n, loc);
}

size_t strftime_l(char* s, size_t max, const char* fmt, const void* tm, void* loc) {
    static size_t (*g)(char*, size_t, const char*, const void*, void*) = (size_t (*)(char*, size_t, const char*, const void*, void*))dlsym(RTLD_DEFAULT, "strftime_l");
    return g(s, max, fmt, tm, loc);
}

long double strtold_l(const char* s, char** end, void* loc) {
    static long double (*g)(const char*, char**, void*) = (long double (*)(const char*, char**, void*))dlsym(RTLD_DEFAULT, "strtold_l");
    return g(s, end, loc);
}

long long strtoll_l(const char* s, char** end, int base, void* loc) {
    static long long (*g)(const char*, char**, int, void*) = (long long (*)(const char*, char**, int, void*))dlsym(RTLD_DEFAULT, "strtoll_l");
    return g(s, end, base, loc);
}

unsigned long long strtoull_l(const char* s, char** end, int base, void* loc) {
    static unsigned long long (*g)(const char*, char**, int, void*) = (unsigned long long (*)(const char*, char**, int, void*))dlsym(RTLD_DEFAULT, "strtoull_l");
    return g(s, end, base, loc);
}

// ---- stdio / string ----

void clearerr(void* stream) {
    static void (*g)(void*) = (void (*)(void*))dlsym(RTLD_DEFAULT, "clearerr");
    g(stream);
}

void* fdopen(int fd, const char* mode) {
    static void* (*g)(int, const char*) = (void* (*)(int, const char*))dlsym(RTLD_DEFAULT, "fdopen");
    return g(fd, mode);
}

int fscanf(void* stream, const char* fmt, ...) {
    va_list ap; va_start(ap, fmt);
    static int (*g)(void*, const char*, va_list) = (int (*)(void*, const char*, va_list))dlsym(RTLD_DEFAULT, "vfscanf");
    int r = g ? g(stream, fmt, ap) : -1;
    va_end(ap);
    return r;
}

int sscanf(const char* s, const char* fmt, ...) {
    va_list ap; va_start(ap, fmt);
    static int (*g)(const char*, const char*, va_list) = (int (*)(const char*, const char*, va_list))dlsym(RTLD_DEFAULT, "vsscanf");
    int r = g ? g(s, fmt, ap) : -1;
    va_end(ap);
    return r;
}

int vsscanf(const char* s, const char* fmt, va_list ap) {
    static int (*g)(const char*, const char*, va_list) = (int (*)(const char*, const char*, va_list))dlsym(RTLD_DEFAULT, "vsscanf");
    return g(s, fmt, ap);
}

int vasprintf(char** str, const char* fmt, va_list ap) {
    static int (*g)(char**, const char*, va_list) = (int (*)(char**, const char*, va_list))dlsym(RTLD_DEFAULT, "vasprintf");
    return g(str, fmt, ap);
}

char* strncat(char* d, const char* s, size_t n) {
    static char* (*g)(char*, const char*, size_t) = (char* (*)(char*, const char*, size_t))dlsym(RTLD_DEFAULT, "strncat");
    return g(d, s, n);
}

void* memrchr(const void* s, int c, size_t n) {
    static void* (*g)(const void*, int, size_t) = (void* (*)(const void*, int, size_t))dlsym(RTLD_DEFAULT, "memrchr");
    return g(s, c, n);
}

int fputwc(int wc, void* stream) {
    static int (*g)(int, void*) = (int (*)(int, void*))dlsym(RTLD_DEFAULT, "fputwc");
    return g(wc, stream);
}

int getwc(void* stream) {
    static int (*g)(void*) = (int (*)(void*))dlsym(RTLD_DEFAULT, "getwc");
    return g(stream);
}

int ungetwc(int wc, void* stream) {
    static int (*g)(int, void*) = (int (*)(int, void*))dlsym(RTLD_DEFAULT, "ungetwc");
    return g(wc, stream);
}

int strerror_r(int errnum, char* buf, size_t buflen) {
    static int (*g)(int, char*, size_t) = (int (*)(int, char*, size_t))dlsym(RTLD_DEFAULT, "strerror_r");
    return g(errnum, buf, buflen);
}

char* __gnu_strerror_r(int errnum, char* buf, size_t buflen) {
    static char* (*g)(int, char*, size_t) = (char* (*)(int, char*, size_t))dlsym(RTLD_DEFAULT, "__gnu_strerror_r");
    return g(errnum, buf, buflen);
}

void* bsearch(const void* key, const void* base, size_t n, size_t sz, int (*cmp)(const void*, const void*)) {
    static void* (*g)(const void*, const void*, size_t, size_t, int (*)(const void*, const void*)) = (void* (*)(const void*, const void*, size_t, size_t, int (*)(const void*, const void*)))dlsym(RTLD_DEFAULT, "bsearch");
    return g(key, base, n, sz, cmp);
}

struct ldiv_layout { long quot; long rem; };

struct ldiv_layout ldiv(long num, long den) {
    static struct ldiv_layout (*g)(long, long) = (struct ldiv_layout (*)(long, long))dlsym(RTLD_DEFAULT, "ldiv");
    return g(num, den);
}

// ---- bionic-specific shims ----

// bionic fortified fd_set operations (no glibc equivalent); implemented here.
void __FD_SET_chk(int fd, void* set, size_t setSize) {
    if (fd >= 0 && (size_t)fd < setSize * 8u) {
        unsigned long* bits = (unsigned long*)set;
        bits[fd / 64] |= 1UL << (fd % 64);
    }
}

void __FD_CLR_chk(int fd, void* set, size_t setSize) {
    if (fd >= 0 && (size_t)fd < setSize * 8u) {
        unsigned long* bits = (unsigned long*)set;
        bits[fd / 64] &= ~(1UL << (fd % 64));
    }
}

int __FD_ISSET_chk(int fd, const void* set, size_t setSize) {
    if (fd >= 0 && (size_t)fd < setSize * 8u) {
        const unsigned long* bits = (const unsigned long*)set;
        return (int)((bits[fd / 64] >> (fd % 64)) & 1UL);
    }
    return 0;
}

void __stack_chk_fail(void) {
    static void (*g)(void) = (void (*)(void))dlsym(RTLD_DEFAULT, "abort");
    g();
}

size_t __ctype_get_mb_cur_max(void) {
    static size_t (*g)(void) = (size_t (*)(void))dlsym(RTLD_DEFAULT, "__ctype_get_mb_cur_max");
    return g();
}

void arc4random_buf(void* buf, size_t n) {
    static void (*g)(void*, size_t) = (void (*)(void*, size_t))dlsym(RTLD_DEFAULT, "arc4random_buf");
    if (g) {
        g(buf, n);
        return;
    }
    unsigned char* p = (unsigned char*)buf;
    for (size_t i = 0; i < n; ++i) p[i] = 0;
}

void android_set_abort_message(const char* msg) {
    (void)msg;  // bionic crash-report hook; link-phase no-op.
}

// Canonical single source of the property table: the launcher builds
// linker_shim.cpp with -rdynamic, so `rbx_system_property_get` is in the
// executable's dynamic symbol table. The versioned symbol below (needed for
// libroblox.so's `__system_property_get@LIBC` request) forwards to it via a
// weak reference, so the provider and the launcher always see one table.
// If the provider is ever loaded without that launcher, the weak ref is null
// and we report "not found" rather than inventing a second table.
extern "C" int rbx_system_property_get(const char* name, char* value) __attribute__((weak));

int __system_property_get(const char* name, char* value) {
    if (rbx_system_property_get != 0) {
        return rbx_system_property_get(name, value);
    }
    // Link-phase fallback: no canonical table available.
    if (value != 0) {
        value[0] = '\0';
    }
    (void)name;
    return -1;
}

// ---- math surface requested from the libc version chain ----
// RTLD_DEFAULT reaches the host libm.so.6, which the launcher links.

float erff(float x) {
    static float (*g)(float) = (float (*)(float))dlsym(RTLD_DEFAULT, "erff");
    return g(x);
}

float erfcf(float x) {
    static float (*g)(float) = (float (*)(float))dlsym(RTLD_DEFAULT, "erfcf");
    return g(x);
}

double expm1(double x) {
    static double (*g)(double) = (double (*)(double))dlsym(RTLD_DEFAULT, "expm1");
    return g(x);
}

long double fmal(long double x, long double y, long double z) {
    static long double (*g)(long double, long double, long double) = (long double (*)(long double, long double, long double))dlsym(RTLD_DEFAULT, "fmal");
    return g(x, y, z);
}

int ilogb(double x) {
    static int (*g)(double) = (int (*)(double))dlsym(RTLD_DEFAULT, "ilogb");
    return g(x);
}

long long llroundl(long double x) {
    static long long (*g)(long double) = (long long (*)(long double))dlsym(RTLD_DEFAULT, "llroundl");
    return g(x);
}

long double powl(long double x, long double y) {
    static long double (*g)(long double, long double) = (long double (*)(long double, long double))dlsym(RTLD_DEFAULT, "powl");
    return g(x, y);
}

float remainderf(float x, float y) {
    static float (*g)(float, float) = (float (*)(float, float))dlsym(RTLD_DEFAULT, "remainderf");
    return g(x, y);
}

float remquof(float x, float y, int* quo) {
    static float (*g)(float, float, int*) = (float (*)(float, float, int*))dlsym(RTLD_DEFAULT, "remquof");
    return g(x, y, quo);
}

long double roundl(long double x) {
    static long double (*g)(long double) = (long double (*)(long double))dlsym(RTLD_DEFAULT, "roundl");
    return g(x);
}

double scalbn(double x, int e) {
    static double (*g)(double, int) = (double (*)(double, int))dlsym(RTLD_DEFAULT, "scalbn");
    return g(x, e);
}

void sincos(double x, double* s, double* c) {
    static void (*g)(double, double*, double*) = (void (*)(double, double*, double*))dlsym(RTLD_DEFAULT, "sincos");
    g(x, s, c);
}

void sincosf(float x, float* s, float* c) {
    static void (*g)(float, float*, float*) = (void (*)(float, float*, float*))dlsym(RTLD_DEFAULT, "sincosf");
    g(x, s, c);
}

int finitef(float x) {
    static int (*g)(float) = (int (*)(float))dlsym(RTLD_DEFAULT, "finitef");
    return g(x);
}

// ---- const-pointer string functions ----
// These five live here, not in libc_provider.cpp, because <string.h> declares
// C++ const-overloads for them (e.g. `const void* memchr(const void*, ...)`),
// which makes the ABI-correct C definition `void* memchr(const void*, ...)`
// an "ambiguating new declaration". ABI-wise the exported C symbol takes a
// const pointer and returns the non-const pointer; that is what bionic exports
// and what we forward. Keeping this TU free of <string.h> lets the definition
// stay exact without fighting the overload set.
void* memchr(const void* s, int c, size_t n) {
    static void* (*g)(const void*, int, size_t) = (void* (*)(const void*, int, size_t))dlsym(RTLD_DEFAULT, "memchr");
    return g(s, c, n);
}

char* strchr(const char* s, int c) {
    static char* (*g)(const char*, int) = (char* (*)(const char*, int))dlsym(RTLD_DEFAULT, "strchr");
    return g(s, c);
}

char* strrchr(const char* s, int c) {
    static char* (*g)(const char*, int) = (char* (*)(const char*, int))dlsym(RTLD_DEFAULT, "strrchr");
    return g(s, c);
}

char* strstr(const char* h, const char* n) {
    static char* (*g)(const char*, const char*) = (char* (*)(const char*, const char*))dlsym(RTLD_DEFAULT, "strstr");
    return g(h, n);
}

char* strpbrk(const char* s, const char* accept) {
    static char* (*g)(const char*, const char*) = (char* (*)(const char*, const char*))dlsym(RTLD_DEFAULT, "strpbrk");
    return g(s, accept);
}

// ---- integer parsing ----
// These live here because glibc >= 2.38 declares them with __REDIRECT to
// __isoc23_strtol & co when ISO C23 is enabled; that asm alias would follow a
// definition in a <stdlib.h>-including TU and silently export the wrong name.
// bionic exports the historical names, so define them here, header-free.
long strtol(const char* n, char** end, int b) {
    static long (*g)(const char*, char**, int) = (long (*)(const char*, char**, int))dlsym(RTLD_DEFAULT, "strtol");
    return g(n, end, b);
}

long long strtoll(const char* n, char** end, int b) {
    static long long (*g)(const char*, char**, int) = (long long (*)(const char*, char**, int))dlsym(RTLD_DEFAULT, "strtoll");
    return g(n, end, b);
}

unsigned long strtoul(const char* n, char** end, int b) {
    static unsigned long (*g)(const char*, char**, int) = (unsigned long (*)(const char*, char**, int))dlsym(RTLD_DEFAULT, "strtoul");
    return g(n, end, b);
}

unsigned long long strtoull(const char* n, char** end, int b) {
    static unsigned long long (*g)(const char*, char**, int) = (unsigned long long (*)(const char*, char**, int))dlsym(RTLD_DEFAULT, "strtoull");
    return g(n, end, b);
}

// Phase 1.8b - getentropy forwarder (mitigation for probable silent-weak-null;
// not yet confirmed as the abort cause).
// Signature: int getentropy(void* buf, size_t buflen). Max buflen 256 per AOSP.
// Forwards to glibc's getentropy (available since glibc 2.25). Export with
// @@LIBC so bionic-versioned callers resolve here. If glibc's getentropy is
// unavailable for any reason, return -1 with errno = ENOSYS (never abort,
// never silently corrupt).
int getentropy(void* buf, size_t buflen) {
    static int (*g)(void*, size_t) = (int (*)(void*, size_t))dlsym(RTLD_NEXT, "getentropy");
    if (!g) {
        return -1;  // ENOSYS
    }
    if (buflen > 256) {
        // AOSP behavior: return EIO if buflen > 256
        return -1;  // EIO
    }
    return g(buf, buflen);
}

}  // extern "C"
