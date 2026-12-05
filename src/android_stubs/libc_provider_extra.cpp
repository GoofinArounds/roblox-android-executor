// Phase 1.5 - libc.so provider, surface expansion.
//
// The base provider (libc_provider.cpp) covers the first slice of the bionic
// libc surface; this companion TU supplies the remaining LIBC / LIBC_N entry
// points requested by the real libroblox.so so the versioned link can finish.
// Symbols are exported through libc_provider.map exactly like the base file,
// so the version tags (LIBC / LIBC_N) come from the shared version script.
//
// Forwarders resolve the host implementation with resolve_real(...)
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

#include "libc_provider_host.h"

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

// ABI-RISK: opaque bionic FILE storage backing stdin/stdout/stderr. LP64
// bionic sizeof(__sFILE) is 0x98 and the three standard streams sit at
// __sF + 0x000 / 0x098 / 0x130 (Phase 1.8q). Keep the array exactly 0x1c8
// bytes so readelf reports the bionic size.
unsigned char __sF[0x1c8];
void* stdin = (void*)&__sF[0x000];
void* stdout = (void*)&__sF[0x098];
void* stderr = (void*)&__sF[0x130];

unsigned long __stack_chk_guard = 0x5a5a5a5a5a5a5a5aUL;

// ABI-RISK: struct in6_addr (16 bytes) as raw storage; values match the
// standard any/loopback addresses, so the layout is observationally correct.
unsigned char in6addr_any[16] = { 0 };
unsigned char in6addr_loopback[16] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 };

// ---- primitive I/O ----

// bionic's open/fcntl/ioctl/signal constants are the Linux generic x86_64
// values, which are also glibc's. The translators are explicit identities so
// the bionic->host ABI boundary has one auditable place to change if a target
// (or bionic revision) diverges.
static int translate_open_flags(int f) {
    const int bits[] = {
        0000100,    // O_CREAT
        0000200,    // O_EXCL
        0000400,    // O_NOCTTY
        0001000,    // O_TRUNC
        0002000,    // O_APPEND
        0004000,    // O_NONBLOCK
        0010000,    // O_DSYNC
        0020000,    // O_ASYNC
        0040000,    // O_DIRECT
        0200000,    // O_DIRECTORY
        0400000,    // O_NOFOLLOW
        01000000,   // O_NOATIME
        02000000,   // O_CLOEXEC
        04010000,   // O_SYNC (includes O_DSYNC)
        010000000,  // O_PATH
        020200000,  // O_TMPFILE
    };
    int out = f & 3;  // O_RDONLY / O_WRONLY / O_RDWR
    for (unsigned i = 0; i < sizeof(bits) / sizeof(bits[0]); ++i) {
        if (f & bits[i]) out |= bits[i];
    }
    return out;
}

static int translate_fcntl_cmd(int cmd) {
    // Linux generic values: F_DUPFD=0, F_GETFD=1, F_SETFD=2, F_GETFL=3,
    // F_SETFL=4, F_GETLK=5, F_SETLK=6, F_SETLKW=7, F_DUPFD_CLOEXEC=1030.
    // bionic and glibc agree on all of them on x86_64.
    switch (cmd) {
        case 0: case 1: case 2: case 3: case 4:
        case 5: case 6: case 7: case 1030:
            return cmd;
        default:
            return cmd;
    }
}

static int translate_signal(int sig) {
    // Linux generic signal numbers are shared; bionic adds no remapping.
    return sig;
}

long read(int fd, void* buf, size_t n) {
    static long (*g)(int, void*, size_t) = (long (*)(int, void*, size_t))resolve_real("read");
    return g(fd, buf, n);
}

long write(int fd, const void* buf, size_t n) {
    static long (*g)(int, const void*, size_t) = (long (*)(int, const void*, size_t))resolve_real("write");
    return g(fd, buf, n);
}

int open(const char* path, int flags, ...) {
    static int (*g)(const char*, int, ...) = (int (*)(const char*, int, ...))resolve_real("open");
    const int tf = translate_open_flags(flags);
    if ((tf & (0000100 | 020200000)) != 0) {  // O_CREAT | O_TMPFILE
        va_list ap; va_start(ap, flags); int mode = va_arg(ap, int); va_end(ap);
        return g(path, tf, mode);
    }
    return g(path, tf);
}

int openat(int dirfd, const char* path, int flags, ...) {
    static int (*g)(int, const char*, int, ...) = (int (*)(int, const char*, int, ...))resolve_real("openat");
    const int tf = translate_open_flags(flags);
    if ((tf & (0000100 | 020200000)) != 0) {  // O_CREAT | O_TMPFILE
        va_list ap; va_start(ap, flags); int mode = va_arg(ap, int); va_end(ap);
        return g(dirfd, path, tf, mode);
    }
    return g(dirfd, path, tf);
}

long lseek(int fd, long off, int whence) {
    static long (*g)(int, long, int) = (long (*)(int, long, int))resolve_real("lseek");
    return g(fd, off, whence);
}

long pread(int fd, void* buf, size_t n, long off) {
    static long (*g)(int, void*, size_t, long) = (long (*)(int, void*, size_t, long))resolve_real("pread");
    return g(fd, buf, n, off);
}

long pread64(int fd, void* buf, size_t n, long off) {
    static long (*g)(int, void*, size_t, long) = (long (*)(int, void*, size_t, long))resolve_real("pread64");
    return g(fd, buf, n, off);
}

long __pread_chk(int fd, void* buf, size_t n, long off, size_t buflen) {
    static long (*g)(int, void*, size_t, long, size_t) = (long (*)(int, void*, size_t, long, size_t))resolve_real("__pread_chk");
    if (n > buflen) n = buflen;
    return g(fd, buf, n, off, buflen);
}

long pwrite(int fd, const void* buf, size_t n, long off) {
    static long (*g)(int, const void*, size_t, long) = (long (*)(int, const void*, size_t, long))resolve_real("pwrite");
    return g(fd, buf, n, off);
}

long writev(int fd, const void* iov, int cnt) {
    static long (*g)(int, const void*, int) = (long (*)(int, const void*, int))resolve_real("writev");
    return g(fd, iov, cnt);
}

int pipe(int fds[2]) {
    static int (*g)(int[2]) = (int (*)(int[2]))resolve_real("pipe");
    return g(fds);
}

int fsync(int fd) {
    static int (*g)(int) = (int (*)(int))resolve_real("fsync");
    return g(fd);
}

int fcntl(int fd, int cmd, ...) {
    static int (*g)(int, int, ...) = (int (*)(int, int, ...))resolve_real("fcntl");
    const int tcmd = translate_fcntl_cmd(cmd);
    // Commands with no third argument: F_GETFD, F_GETFL, F_GETOWN, F_GETSIG.
    if (cmd == 1 || cmd == 3 || cmd == 9 || cmd == 11) {
        return g(fd, tcmd);
    }
    va_list ap; va_start(ap, cmd); long arg = va_arg(ap, long); va_end(ap);
    return g(fd, tcmd, arg);
}

int fchmod(int fd, unsigned int mode) {
    static int (*g)(int, unsigned int) = (int (*)(int, unsigned int))resolve_real("fchmod");
    return g(fd, mode);
}

int fchown(int fd, unsigned int uid, unsigned int gid) {
    static int (*g)(int, unsigned int, unsigned int) = (int (*)(int, unsigned int, unsigned int))resolve_real("fchown");
    return g(fd, uid, gid);
}

int posix_fallocate(int fd, long off, long len) {
    static int (*g)(int, long, long) = (int (*)(int, long, long))resolve_real("posix_fallocate");
    return g(fd, off, len);
}

// ---- memory management ----

void* mmap(void* addr, size_t len, int prot, int flags, int fd, long off) {
    static void* (*g)(void*, size_t, int, int, int, long) = (void* (*)(void*, size_t, int, int, int, long))resolve_real("mmap");
    return g(addr, len, prot, flags, fd, off);
}

int munmap(void* addr, size_t len) {
    static int (*g)(void*, size_t) = (int (*)(void*, size_t))resolve_real("munmap");
    return g(addr, len);
}

int mprotect(void* addr, size_t len, int prot) {
    static int (*g)(void*, size_t, int) = (int (*)(void*, size_t, int))resolve_real("mprotect");
    return g(addr, len, prot);
}

int madvise(void* addr, size_t len, int advice) {
    static int (*g)(void*, size_t, int) = (int (*)(void*, size_t, int))resolve_real("madvise");
    return g(addr, len, advice);
}

int mlock(const void* addr, size_t len) {
    static int (*g)(const void*, size_t) = (int (*)(const void*, size_t))resolve_real("mlock");
    return g(addr, len);
}

int msync(void* addr, size_t len, int flags) {
    static int (*g)(void*, size_t, int) = (int (*)(void*, size_t, int))resolve_real("msync");
    return g(addr, len, flags);
}

void* mremap(void* oldAddr, size_t oldSize, size_t newSize, int flags, ...) {
    va_list ap; va_start(ap, flags); void* newAddr = va_arg(ap, void*); va_end(ap);
    static void* (*g)(void*, size_t, size_t, int, void*) = (void* (*)(void*, size_t, size_t, int, void*))resolve_real("mremap");
    return g(oldAddr, oldSize, newSize, flags, newAddr);
}

struct mallinfo_layout { int arena, ordblks, smblks, hblks, hblkhd, usmblks, fsmblks, uordblks, fordblks, keepcost; };

struct mallinfo_layout mallinfo(void) {
    static struct mallinfo_layout (*g)(void) = (struct mallinfo_layout (*)(void))resolve_real("mallinfo");
    return g();
}

// ---- process / system ----

int access(const char* path, int mode) {
    static int (*g)(const char*, int) = (int (*)(const char*, int))resolve_real("access");
    return g(path, mode);
}

int fork(void) {
    static int (*g)(void) = (int (*)(void))resolve_real("fork");
    return g();
}

int execv(const char* path, char* const argv[]) {
    static int (*g)(const char*, char* const[]) = (int (*)(const char*, char* const[]))resolve_real("execv");
    return g(path, argv);
}

int execve(const char* path, char* const argv[], char* const envp[]) {
    static int (*g)(const char*, char* const[], char* const[]) = (int (*)(const char*, char* const[], char* const[]))resolve_real("execve");
    return g(path, argv, envp);
}

void _exit(int st) {
    static void (*g)(int) = (void (*)(int))resolve_real("_exit");
    g(st);
}

[[noreturn]] void _Exit(int st) {
    static void (*g)(int) = (void (*)(int))resolve_real("_Exit");
    g(st);
    __builtin_unreachable();
}

int waitpid(int pid, int* status, int options) {
    static int (*g)(int, int*, int) = (int (*)(int, int*, int))resolve_real("waitpid");
    return g(pid, status, options);
}

int uname(void* buf) {
    static int (*g)(void*) = (int (*)(void*))resolve_real("uname");
    return g(buf);
}

int sysinfo(void* info) {
    static int (*g)(void*) = (int (*)(void*))resolve_real("sysinfo");
    return g(info);
}

unsigned long getauxval(unsigned long type) {
    static unsigned long (*g)(unsigned long) = (unsigned long (*)(unsigned long))resolve_real("getauxval");
    return g(type);
}

int getpagesize(void) {
    static int (*g)(void) = (int (*)(void))resolve_real("getpagesize");
    return g();
}

char* getcwd(char* buf, size_t n) {
    static char* (*g)(char*, size_t) = (char* (*)(char*, size_t))resolve_real("getcwd");
    return g(buf, n);
}

int getopt_long(int argc, char* const argv[], const char* optstr, const void* longopts, int* longindex) {
    static int (*g)(int, char* const[], const char*, const void*, int*) = (int (*)(int, char* const[], const char*, const void*, int*))resolve_real("getopt_long");
    return g(argc, argv, optstr, longopts, longindex);
}

int raise(int sig) {
    static int (*g)(int) = (int (*)(int))resolve_real("raise");
    return g(translate_signal(sig));
}

int kill(int pid, int sig) {
    static int (*g)(int, int) = (int (*)(int, int))resolve_real("kill");
    return g(pid, translate_signal(sig));
}

long clock(void) {
    static long (*g)(void) = (long (*)(void))resolve_real("clock");
    return g();
}

double difftime(long t1, long t0) {
    static double (*g)(long, long) = (double (*)(long, long))resolve_real("difftime");
    return g(t1, t0);
}

// ---- directory / log ----

void* opendir(const char* name) {
    static void* (*g)(const char*) = (void* (*)(const char*))resolve_real("opendir");
    return g(name);
}

void* readdir(void* dir) {
    static void* (*g)(void*) = (void* (*)(void*))resolve_real("readdir");
    return g(dir);
}

int closedir(void* dir) {
    static int (*g)(void*) = (int (*)(void*))resolve_real("closedir");
    return g(dir);
}

void openlog(const char* ident, int option, int facility) {
    static void (*g)(const char*, int, int) = (void (*)(const char*, int, int))resolve_real("openlog");
    g(ident, option, facility);
}

void closelog(void) {
    static void (*g)(void) = (void (*)(void))resolve_real("closelog");
    g();
}

void syslog(int pri, const char* fmt, ...) {
    va_list ap; va_start(ap, fmt);
    static void (*g)(int, const char*, va_list) = (void (*)(int, const char*, va_list))resolve_real("vsyslog");
    if (g) g(pri, fmt, ap);
    va_end(ap);
}

int utime(const char* path, const void* times) {
    static int (*g)(const char*, const void*) = (int (*)(const char*, const void*))resolve_real("utime");
    return g(path, times);
}

int utimes(const char* path, const void* times) {
    static int (*g)(const char*, const void*) = (int (*)(const char*, const void*))resolve_real("utimes");
    return g(path, times);
}

// ---- networking ----

int inet_pton(int af, const char* src, void* dst) {
    static int (*g)(int, const char*, void*) = (int (*)(int, const char*, void*))resolve_real("inet_pton");
    return g(af, src, dst);
}

const char* inet_ntop(int af, const void* src, char* dst, unsigned int size) {
    static const char* (*g)(int, const void*, char*, unsigned int) = (const char* (*)(int, const void*, char*, unsigned int))resolve_real("inet_ntop");
    return g(af, src, dst, size);
}

unsigned int if_nametoindex(const char* name) {
    static unsigned int (*g)(const char*) = (unsigned int (*)(const char*))resolve_real("if_nametoindex");
    return g(name);
}

char* if_indextoname(unsigned int idx, char* name) {
    static char* (*g)(unsigned int, char*) = (char* (*)(unsigned int, char*))resolve_real("if_indextoname");
    return g(idx, name);
}

long sendmsg(int fd, const void* msg, int flags) {
    static long (*g)(int, const void*, int) = (long (*)(int, const void*, int))resolve_real("sendmsg");
    return g(fd, msg, flags);
}

long recvmsg(int fd, void* msg, int flags) {
    static long (*g)(int, void*, int) = (long (*)(int, void*, int))resolve_real("recvmsg");
    return g(fd, msg, flags);
}

int sendmmsg(int fd, void* msgvec, unsigned int vlen, int flags) {
    static int (*g)(int, void*, unsigned int, int) = (int (*)(int, void*, unsigned int, int))resolve_real("sendmmsg");
    return g(fd, msgvec, vlen, flags);
}

int recvmmsg(int fd, void* msgvec, unsigned int vlen, int flags, void* timeout) {
    static int (*g)(int, void*, unsigned int, int, void*) = (int (*)(int, void*, unsigned int, int, void*))resolve_real("recvmmsg");
    return g(fd, msgvec, vlen, flags, timeout);
}

void* __cmsg_nxthdr(void* mhdr, void* cmsg) {
    static void* (*g)(void*, void*) = (void* (*)(void*, void*))resolve_real("__cmsg_nxthdr");
    return g ? g(mhdr, cmsg) : 0;
}

int select(int nfds, void* rd, void* wr, void* ex, void* timeout) {
    static int (*g)(int, void*, void*, void*, void*) = (int (*)(int, void*, void*, void*, void*))resolve_real("select");
    return g(nfds, rd, wr, ex, timeout);
}

// ---- signals / scheduling / terminal ----

// Phase 1.8rst ABI audit (x86_64 / bionic LP64):
//   stat/dirent/fd_set: identical bionic/glibc layout -> pass-through.
//   pthread_mutex_t/cond_t/attr_t/rwlock_t: LP64 bionic reserves the same
//     storage as glibc (40/48/56/56); every operation is forwarded, so the
//     object is opaque host storage -> pass-through (no pointer->slot pool).
//   sigset_t: bionic 8 bytes vs glibc 128 -> translated below.
//   jmp_buf: bionic 88 vs glibc 200 -> BLOCKED; do not forward.
union sigaction_handler_1_8rst {
    void (*sa_handler)(int);
    void (*sa_sigaction)(int, void*, void*);
};

struct bionic_sigaction_1_8rst {
    int sa_flags;
    sigaction_handler_1_8rst handler;
    unsigned long sa_mask;      // bionic LP64 sigset_t (8 bytes)
    void (*sa_restorer)(void);
};

struct host_sigaction_1_8rst {
    sigaction_handler_1_8rst handler;
    unsigned long sa_mask[16];  // glibc sigset_t (128 bytes)
    int sa_flags;
    int __pad;
    void (*sa_restorer)(void);
};

static_assert(sizeof(bionic_sigaction_1_8rst) == 32, "bionic sigaction is 32 bytes");
static_assert(sizeof(host_sigaction_1_8rst) == 152, "glibc sigaction is 152 bytes");

int sigaction(int sig, const void* act, void* old) {
    static int (*g)(int, const void*, void*) = (int (*)(int, const void*, void*))resolve_real("sigaction");
    const bionic_sigaction_1_8rst* b = (const bionic_sigaction_1_8rst*)act;
    bionic_sigaction_1_8rst* bo = (bionic_sigaction_1_8rst*)old;
    host_sigaction_1_8rst h;
    host_sigaction_1_8rst ho;
    if (b) {
        h.handler = b->handler;
        h.sa_flags = b->sa_flags;
        h.sa_restorer = b->sa_restorer;
        for (int i = 0; i < 16; ++i) h.sa_mask[i] = 0;
        h.sa_mask[0] = b->sa_mask;
    }
    const int r = g(sig, b ? &h : 0, bo ? &ho : 0);
    if (r == 0 && bo) {
        bo->handler = ho.handler;
        bo->sa_flags = ho.sa_flags;
        bo->sa_restorer = ho.sa_restorer;
        bo->sa_mask = ho.sa_mask[0];
    }
    return r;
}

int sigaltstack(const void* ss, void* old) {
    static int (*g)(const void*, void*) = (int (*)(const void*, void*))resolve_real("sigaltstack");
    return g(ss, old);
}

int sigemptyset(void* set) {
    // bionic LP64 sigset_t is one 8-byte word; glibc's is 128 bytes.
    if (set) *(unsigned long*)set = 0UL;
    return 0;
}

int sigfillset(void* set) {
    if (set) *(unsigned long*)set = ~0UL;
    return 0;
}

void (*signal(int sig, void (*handler)(int)))(int) {
    typedef void (*sighandler_t)(int);
    static sighandler_t (*g)(int, sighandler_t) = (sighandler_t (*)(int, sighandler_t))resolve_real("signal");
    return g(sig, handler);
}

int sched_getcpu(void) {
    static int (*g)(void) = (int (*)(void))resolve_real("sched_getcpu");
    return g();
}

int sched_getparam(int pid, void* param) {
    static int (*g)(int, void*) = (int (*)(int, void*))resolve_real("sched_getparam");
    return g(pid, param);
}

int sched_get_priority_max(int policy) {
    static int (*g)(int) = (int (*)(int))resolve_real("sched_get_priority_max");
    return g(policy);
}

int sched_get_priority_min(int policy) {
    static int (*g)(int) = (int (*)(int))resolve_real("sched_get_priority_min");
    return g(policy);
}

int sched_getscheduler(int pid) {
    static int (*g)(int) = (int (*)(int))resolve_real("sched_getscheduler");
    return g(pid);
}

int sched_setscheduler(int pid, int policy, const void* param) {
    static int (*g)(int, int, const void*) = (int (*)(int, int, const void*))resolve_real("sched_setscheduler");
    return g(pid, policy, param);
}

int tcgetattr(int fd, void* termios) {
    static int (*g)(int, void*) = (int (*)(int, void*))resolve_real("tcgetattr");
    return g(fd, termios);
}

int tcsetattr(int fd, int action, const void* termios) {
    static int (*g)(int, int, const void*) = (int (*)(int, int, const void*))resolve_real("tcsetattr");
    return g(fd, action, termios);
}

int timerfd_create(int clockid, int flags) {
    static int (*g)(int, int) = (int (*)(int, int))resolve_real("timerfd_create");
    return g(clockid, flags);
}

int timerfd_settime(int fd, int flags, const void* newval, void* oldval) {
    static int (*g)(int, int, const void*, void*) = (int (*)(int, int, const void*, void*))resolve_real("timerfd_settime");
    return g(fd, flags, newval, oldval);
}

// ---- locale / ctype / wide chars ----

void* newlocale(int mask, const char* locale, void* base) {
    static void* (*g)(int, const char*, void*) = (void* (*)(int, const char*, void*))resolve_real("newlocale");
    return g(mask, locale, base);
}

void freelocale(void* loc) {
    static void (*g)(void*) = (void (*)(void*))resolve_real("freelocale");
    g(loc);
}

void* uselocale(void* loc) {
    static void* (*g)(void*) = (void* (*)(void*))resolve_real("uselocale");
    return g(loc);
}

void* localeconv(void) {
    static void* (*g)(void) = (void* (*)(void))resolve_real("localeconv");
    return g();
}

int isspace(int c) {
    static int (*g)(int) = (int (*)(int))resolve_real("isspace");
    return g(c);
}

int tolower(int c) {
    static int (*g)(int) = (int (*)(int))resolve_real("tolower");
    return g(c);
}

int iswalpha_l(int wc, void* loc) {
    static int (*g)(int, void*) = (int (*)(int, void*))resolve_real("iswalpha_l");
    return g(wc, loc);
}

int iswblank_l(int wc, void* loc) {
    static int (*g)(int, void*) = (int (*)(int, void*))resolve_real("iswblank_l");
    return g(wc, loc);
}

int iswcntrl_l(int wc, void* loc) {
    static int (*g)(int, void*) = (int (*)(int, void*))resolve_real("iswcntrl_l");
    return g(wc, loc);
}

int iswdigit_l(int wc, void* loc) {
    static int (*g)(int, void*) = (int (*)(int, void*))resolve_real("iswdigit_l");
    return g(wc, loc);
}

int iswlower_l(int wc, void* loc) {
    static int (*g)(int, void*) = (int (*)(int, void*))resolve_real("iswlower_l");
    return g(wc, loc);
}

int iswprint_l(int wc, void* loc) {
    static int (*g)(int, void*) = (int (*)(int, void*))resolve_real("iswprint_l");
    return g(wc, loc);
}

int iswpunct_l(int wc, void* loc) {
    static int (*g)(int, void*) = (int (*)(int, void*))resolve_real("iswpunct_l");
    return g(wc, loc);
}

int iswspace_l(int wc, void* loc) {
    static int (*g)(int, void*) = (int (*)(int, void*))resolve_real("iswspace_l");
    return g(wc, loc);
}

int iswupper_l(int wc, void* loc) {
    static int (*g)(int, void*) = (int (*)(int, void*))resolve_real("iswupper_l");
    return g(wc, loc);
}

int iswxdigit_l(int wc, void* loc) {
    static int (*g)(int, void*) = (int (*)(int, void*))resolve_real("iswxdigit_l");
    return g(wc, loc);
}

int towlower_l(int wc, void* loc) {
    static int (*g)(int, void*) = (int (*)(int, void*))resolve_real("towlower_l");
    return g(wc, loc);
}

int towupper_l(int wc, void* loc) {
    static int (*g)(int, void*) = (int (*)(int, void*))resolve_real("towupper_l");
    return g(wc, loc);
}

int btowc(int c) {
    static int (*g)(int) = (int (*)(int))resolve_real("btowc");
    return g(c);
}

int wctob(int wc) {
    static int (*g)(int) = (int (*)(int))resolve_real("wctob");
    return g(wc);
}

int mbtowc(int* pwc, const char* s, size_t n) {
    static int (*g)(int*, const char*, size_t) = (int (*)(int*, const char*, size_t))resolve_real("mbtowc");
    return g(pwc, s, n);
}

size_t mbrlen(const char* s, size_t n, void* ps) {
    static size_t (*g)(const char*, size_t, void*) = (size_t (*)(const char*, size_t, void*))resolve_real("mbrlen");
    return g(s, n, ps);
}

size_t mbrtowc(int* pwc, const char* s, size_t n, void* ps) {
    static size_t (*g)(int*, const char*, size_t, void*) = (size_t (*)(int*, const char*, size_t, void*))resolve_real("mbrtowc");
    return g(pwc, s, n, ps);
}

size_t mbsrtowcs(int* dst, const char** src, size_t len, void* ps) {
    static size_t (*g)(int*, const char**, size_t, void*) = (size_t (*)(int*, const char**, size_t, void*))resolve_real("mbsrtowcs");
    return g(dst, src, len, ps);
}

size_t mbsnrtowcs(int* dst, const char** src, size_t nms, size_t len, void* ps) {
    static size_t (*g)(int*, const char**, size_t, size_t, void*) = (size_t (*)(int*, const char**, size_t, size_t, void*))resolve_real("mbsnrtowcs");
    return g(dst, src, nms, len, ps);
}

size_t wcrtomb(char* s, int wc, void* ps) {
    static size_t (*g)(char*, int, void*) = (size_t (*)(char*, int, void*))resolve_real("wcrtomb");
    return g(s, wc, ps);
}

size_t wcsnrtombs(char* dst, const int** src, size_t nwc, size_t len, void* ps) {
    static size_t (*g)(char*, const int**, size_t, size_t, void*) = (size_t (*)(char*, const int**, size_t, size_t, void*))resolve_real("wcsnrtombs");
    return g(dst, src, nwc, len, ps);
}

int strcoll_l(const char* a, const char* b, void* loc) {
    static int (*g)(const char*, const char*, void*) = (int (*)(const char*, const char*, void*))resolve_real("strcoll_l");
    return g(a, b, loc);
}

int wcscoll_l(const int* a, const int* b, void* loc) {
    static int (*g)(const int*, const int*, void*) = (int (*)(const int*, const int*, void*))resolve_real("wcscoll_l");
    return g(a, b, loc);
}

size_t strxfrm_l(char* d, const char* s, size_t n, void* loc) {
    static size_t (*g)(char*, const char*, size_t, void*) = (size_t (*)(char*, const char*, size_t, void*))resolve_real("strxfrm_l");
    return g(d, s, n, loc);
}

size_t wcsxfrm_l(int* d, const int* s, size_t n, void* loc) {
    static size_t (*g)(int*, const int*, size_t, void*) = (size_t (*)(int*, const int*, size_t, void*))resolve_real("wcsxfrm_l");
    return g(d, s, n, loc);
}

size_t strftime_l(char* s, size_t max, const char* fmt, const void* tm, void* loc) {
    static size_t (*g)(char*, size_t, const char*, const void*, void*) = (size_t (*)(char*, size_t, const char*, const void*, void*))resolve_real("strftime_l");
    return g(s, max, fmt, tm, loc);
}

long double strtold_l(const char* s, char** end, void* loc) {
    static long double (*g)(const char*, char**, void*) = (long double (*)(const char*, char**, void*))resolve_real("strtold_l");
    return g(s, end, loc);
}

long long strtoll_l(const char* s, char** end, int base, void* loc) {
    static long long (*g)(const char*, char**, int, void*) = (long long (*)(const char*, char**, int, void*))resolve_real("strtoll_l");
    return g(s, end, base, loc);
}

unsigned long long strtoull_l(const char* s, char** end, int base, void* loc) {
    static unsigned long long (*g)(const char*, char**, int, void*) = (unsigned long long (*)(const char*, char**, int, void*))resolve_real("strtoull_l");
    return g(s, end, base, loc);
}

// ---- stdio / string ----

void clearerr(void* stream) {
    static void (*g)(void*) = (void (*)(void*))resolve_real("clearerr");
    g((void*)translate_bionic_file((FILE*)stream));
}

void* fdopen(int fd, const char* mode) {
    static void* (*g)(int, const char*) = (void* (*)(int, const char*))resolve_real("fdopen");
    return g(fd, mode);
}

int fscanf(void* stream, const char* fmt, ...) {
    va_list ap; va_start(ap, fmt);
    static int (*g)(void*, const char*, va_list) = (int (*)(void*, const char*, va_list))resolve_real("vfscanf");
    int r = g ? g((void*)translate_bionic_file((FILE*)stream), fmt, ap) : -1;
    va_end(ap);
    return r;
}

int sscanf(const char* s, const char* fmt, ...) {
    va_list ap; va_start(ap, fmt);
    static int (*g)(const char*, const char*, va_list) = (int (*)(const char*, const char*, va_list))resolve_real("vsscanf");
    int r = g ? g(s, fmt, ap) : -1;
    va_end(ap);
    return r;
}

int vsscanf(const char* s, const char* fmt, va_list ap) {
    static int (*g)(const char*, const char*, va_list) = (int (*)(const char*, const char*, va_list))resolve_real("vsscanf");
    return g(s, fmt, ap);
}

int vasprintf(char** str, const char* fmt, va_list ap) {
    static int (*g)(char**, const char*, va_list) = (int (*)(char**, const char*, va_list))resolve_real("vasprintf");
    return g(str, fmt, ap);
}

char* strncat(char* d, const char* s, size_t n) {
    static char* (*g)(char*, const char*, size_t) = (char* (*)(char*, const char*, size_t))resolve_real("strncat");
    return g(d, s, n);
}

void* memrchr(const void* s, int c, size_t n) {
    static void* (*g)(const void*, int, size_t) = (void* (*)(const void*, int, size_t))resolve_real("memrchr");
    return g(s, c, n);
}

int fputwc(int wc, void* stream) {
    static int (*g)(int, void*) = (int (*)(int, void*))resolve_real("fputwc");
    return g(wc, (void*)translate_bionic_file((FILE*)stream));
}

int getwc(void* stream) {
    static int (*g)(void*) = (int (*)(void*))resolve_real("getwc");
    return g((void*)translate_bionic_file((FILE*)stream));
}

int ungetwc(int wc, void* stream) {
    static int (*g)(int, void*) = (int (*)(int, void*))resolve_real("ungetwc");
    return g(wc, (void*)translate_bionic_file((FILE*)stream));
}

int strerror_r(int errnum, char* buf, size_t buflen) {
    // bionic's strerror_r is the POSIX/XSI int-returning form. glibc's default
    // `strerror_r` is the GNU char*-returning form, so bind the XSI symbol.
    static int (*g)(int, char*, size_t) = (int (*)(int, char*, size_t))resolve_real("__xpg_strerror_r");
    if (g == 0) return -1;
    return g(errnum, buf, buflen);
}

char* __gnu_strerror_r(int errnum, char* buf, size_t buflen) {
    // bionic-only name; glibc does not export it. Build the GNU-style result
    // from the host strerror() text instead of self-resolving.
    static char* (*g)(int) = (char* (*)(int))resolve_real("strerror");
    const char* msg = (g != 0) ? g(errnum) : 0;
    if (buf != 0 && buflen != 0) {
        size_t i = 0;
        if (msg != 0) {
            for (; i + 1 < buflen && msg[i] != '\0'; ++i) buf[i] = msg[i];
        }
        buf[i] = '\0';
    }
    return buf;
}

void* bsearch(const void* key, const void* base, size_t n, size_t sz, int (*cmp)(const void*, const void*)) {
    static void* (*g)(const void*, const void*, size_t, size_t, int (*)(const void*, const void*)) = (void* (*)(const void*, const void*, size_t, size_t, int (*)(const void*, const void*)))resolve_real("bsearch");
    return g(key, base, n, sz, cmp);
}

struct ldiv_layout { long quot; long rem; };

struct ldiv_layout ldiv(long num, long den) {
    static struct ldiv_layout (*g)(long, long) = (struct ldiv_layout (*)(long, long))resolve_real("ldiv");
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
    static void (*g)(void) = (void (*)(void))resolve_real("abort");
    g();
}

size_t __ctype_get_mb_cur_max(void) {
    static size_t (*g)(void) = (size_t (*)(void))resolve_real("__ctype_get_mb_cur_max");
    return g();
}

void arc4random_buf(void* buf, size_t n) {
    static void (*g)(void*, size_t) = (void (*)(void*, size_t))resolve_real("arc4random_buf");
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
    static float (*g)(float) = (float (*)(float))resolve_real("erff");
    return g(x);
}

float erfcf(float x) {
    static float (*g)(float) = (float (*)(float))resolve_real("erfcf");
    return g(x);
}

double expm1(double x) {
    static double (*g)(double) = (double (*)(double))resolve_real("expm1");
    return g(x);
}

long double fmal(long double x, long double y, long double z) {
    static long double (*g)(long double, long double, long double) = (long double (*)(long double, long double, long double))resolve_real("fmal");
    return g(x, y, z);
}

int ilogb(double x) {
    static int (*g)(double) = (int (*)(double))resolve_real("ilogb");
    return g(x);
}

long long llroundl(long double x) {
    static long long (*g)(long double) = (long long (*)(long double))resolve_real("llroundl");
    return g(x);
}

long double powl(long double x, long double y) {
    static long double (*g)(long double, long double) = (long double (*)(long double, long double))resolve_real("powl");
    return g(x, y);
}

float remainderf(float x, float y) {
    static float (*g)(float, float) = (float (*)(float, float))resolve_real("remainderf");
    return g(x, y);
}

float remquof(float x, float y, int* quo) {
    static float (*g)(float, float, int*) = (float (*)(float, float, int*))resolve_real("remquof");
    return g(x, y, quo);
}

long double roundl(long double x) {
    static long double (*g)(long double) = (long double (*)(long double))resolve_real("roundl");
    return g(x);
}

double scalbn(double x, int e) {
    static double (*g)(double, int) = (double (*)(double, int))resolve_real("scalbn");
    return g(x, e);
}

void sincos(double x, double* s, double* c) {
    static void (*g)(double, double*, double*) = (void (*)(double, double*, double*))resolve_real("sincos");
    g(x, s, c);
}

void sincosf(float x, float* s, float* c) {
    static void (*g)(float, float*, float*) = (void (*)(float, float*, float*))resolve_real("sincosf");
    g(x, s, c);
}

int finitef(float x) {
    static int (*g)(float) = (int (*)(float))resolve_real("finitef");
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
    static void* (*g)(const void*, int, size_t) = (void* (*)(const void*, int, size_t))resolve_real("memchr");
    return g(s, c, n);
}

char* strchr(const char* s, int c) {
    static char* (*g)(const char*, int) = (char* (*)(const char*, int))resolve_real("strchr");
    return g(s, c);
}

char* strrchr(const char* s, int c) {
    static char* (*g)(const char*, int) = (char* (*)(const char*, int))resolve_real("strrchr");
    return g(s, c);
}

char* strstr(const char* h, const char* n) {
    static char* (*g)(const char*, const char*) = (char* (*)(const char*, const char*))resolve_real("strstr");
    return g(h, n);
}

char* strpbrk(const char* s, const char* accept) {
    static char* (*g)(const char*, const char*) = (char* (*)(const char*, const char*))resolve_real("strpbrk");
    return g(s, accept);
}

// ---- integer parsing ----
// These live here because glibc >= 2.38 declares them with __REDIRECT to
// __isoc23_strtol & co when ISO C23 is enabled; that asm alias would follow a
// definition in a <stdlib.h>-including TU and silently export the wrong name.
// bionic exports the historical names, so define them here, header-free.
long strtol(const char* n, char** end, int b) {
    static long (*g)(const char*, char**, int) = (long (*)(const char*, char**, int))resolve_real("strtol");
    return g(n, end, b);
}

long long strtoll(const char* n, char** end, int b) {
    static long long (*g)(const char*, char**, int) = (long long (*)(const char*, char**, int))resolve_real("strtoll");
    return g(n, end, b);
}

unsigned long strtoul(const char* n, char** end, int b) {
    static unsigned long (*g)(const char*, char**, int) = (unsigned long (*)(const char*, char**, int))resolve_real("strtoul");
    return g(n, end, b);
}

unsigned long long strtoull(const char* n, char** end, int b) {
    static unsigned long long (*g)(const char*, char**, int) = (unsigned long long (*)(const char*, char**, int))resolve_real("strtoull");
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
    static int (*g)(void*, size_t) = (int (*)(void*, size_t))resolve_real("getentropy");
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
