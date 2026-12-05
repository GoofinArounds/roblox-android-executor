# Phase 1.8q Gate: systematic bionic↔glibc forwarding-class sweep

**Builder classification: `NEXT-WALL = OTHER`.** The process now stops on a
deliberate `int3` in libroblox's JNI class-loader path (`RBXCRASH: HardAssert`),
not on a bionic/glibc ABI fault. C1–C4 are fixed and C5's `FILE*` half is
fixed; C5's scoped struct/handle list is deferred to 1.8r, and the broadened
scan additionally deferred bionic `jmp_buf`. Per the
1.8q stop rule this is **PARTIAL (candidate)**: the next wall is `OTHER`, all
six tests pass, but part of C5 remains deferred. The builder does **not**
stamp PASSED; §11 is left for the verifier.

---

## 1. Pre-run provenance

The tree that produced these logs is the fix commit itself. The probe in §10
prints the same `HEAD` and launcher hash inside its first line.

```text
$ git rev-parse HEAD
584428fe48e94f315ace7b701f0128e5e1e78eac

$ sha256sum build/src/rbx_launcher build/android_stubs/libc.so
2e20e1ea20d1d3b08be090eccb20428d52d812118449cae3d5f41c60c148f52e  build/src/rbx_launcher
6b07c31b9aa476776ccf3dbab38712ee4f5f05d07e08242b53dc69dda3580627  build/android_stubs/libc.so

$ sha256sum recon/tmp/lib/x86_64/libroblox.so recon/tmp/lib/x86_64/libroblox.unpacked.so
ca6822c705888047e066bb9cfbb883cf316cc75a324680aff0cbd2b554771ab4  recon/tmp/lib/x86_64/libroblox.so
8711043e42fcd1380d681fecd3719488f9164aaece18b82f78460dc8cdc07a9b  recon/tmp/lib/x86_64/libroblox.unpacked.so

$ git log --oneline -14
584428f 1.8q: settle host-symbol resolution and bionic ABI forwarding
8b9213d Phase 1.8p evidence: H1-CONFIRMED bionic __sF FILE* into glibc fflush; verifier reprobe pending
8ddfeca Phase 1.8p: stub fflush must translate bionic __sF standard streams
04734cf Phase 1.8o evidence: H1-CONFIRMED pthread_t truncation; fix verified, new wall in fflush
3ea771e Phase 1.8o: pthread_getattr_np must not truncate 64-bit pthread_t
d070664 Phase 1.8n evidence: H1-CONFIRMED NULL ExceptionCheck slot; fix verified, new wall in pthread_getattr_np
b77900f Phase 1.8n: correct JNI ABI layouts and fully populate the host native table
7d90d53 Phase 1.8m evidence: printf fix verified; new wall NULL-fptr call from JNI_OnLoad
077d498 Phase 1.8m: fix 6 vararg forwarders (snprintf/sprintf/fprintf/printf + __v[s]nprintf_chk) via va_list bridging
37e7484 Phase 1.8m evidence: SIGSEGV in __printf_buffer from stub __vsnprintf_chk wrong signature (varargs vs va_list)
a078784 Phase 1.8l evidence: __strlen_chk fix verified (HIT=2, returns); new wall SIGSEGV in glibc __printf_buffer
587c4d9 Phase 1.8l: __strlen_chk must not self-resolve (glibc 2.44 does not export it); delegate to stub strlen
4709e36 Phase 1.8k evidence: sysconf fix verified, allocator reaches fastpath, ABORT=0; track recon/logs .gdb
03a37dc Phase 1.8k evidence: sysconf bionic->glibc fix verified (PAGE_SIZE 39->30); allocator reaches fastpath, ABORT=0
```

Manifest (`versions/ca6822c705888047e066bb9cfbb883cf316cc75a324680aff0cbd2b554771ab4.json`):
```text
manifest_version_name = 2.748.1527
libroblox_sha256     = ca6822c705888047e066bb9cfbb883cf316cc75a324680aff0cbd2b554771ab4
repack_byte_identical = true
derived.sha256       = 8711043e42fcd1380d681fecd3719488f9164aaece18b82f78460dc8cdc07a9b
```

The 1.8k–1.8p commits are present and their fix text is unchanged. The only
edits applied to prior-fix bodies by 1.8q are: (a) the mandated
`dlsym(RTLD_DEFAULT, "X")` → `resolve_real("X")` spelling, which changes no
logic in `sysconf`'s index map, the 1.8m `va_list` bridges, or
`pthread_getattr_np` (`git diff 8b9213d..584428f` shows only the resolver
token), and (b) the intentional replacement of 1.8p's inline `fflush` map
with the shared `translate_bionic_file()` helper, which is the C5
generalization this phase exists to make. `__strlen_chk` likewise keeps its
host-`strlen` delegation and only changes the resolver token/comment.

## 2. Scope, order, and why this is a class fix

1.8p fixed one instance of one class: the stub's `fflush(FILE*)` forwarded a
bionic `__sF` pointer into glibc. 1.8q fixes the class in this order:

1. **C2 infrastructure first:** one `resolve_real()` resolver, then a
   mechanical replacement of every `dlsym(RTLD_DEFAULT, ...)` use.
2. **C5 handle translation:** one `translate_bionic_file()` helper, then every
   stdio entry point; shrink `__sF` to the real LP64 bionic stride.
3. **C1/C3/C4:** constant maps, full vararg forwarding, and 64-bit/pointer
   signatures.
4. Probe, classify, and gate.

This ordering matters because a partial C2 leaves forwarders that self-resolve
to the stub, and a partial C5 leaves paths that hand bionic bytes to glibc.

## 3. Baseline wall (1.8p) and the class it represents

1.8p ended inside glibc `fwrite` at offset `+76` with
`rbx = __sF + 0x130`, `rdi = 0` (the 1.8p gate records the full register
dump). The stub had translated `fflush` only;
`fwrite` still passed `__sF + 0x130` straight to glibc. The same defect existed
in `fputs`, `fputc`, `fprintf`, `fread`, `fgets`, `fclose`, `feof`, `ferror`,
`clearerr`, `fscanf`, and the wide-character wrappers. 1.8q closes all of them
through one helper and fixes the `__sF` stride that produced the offsets.

## 4. C2 infrastructure: `resolve_real()` and dlsym elimination

`src/android_stubs/libc_provider_host.h` adds a single resolver:
```cpp
static inline void* resolve_real(const char* name) {
    Dl_info self_info;
    void* self_base = 0;
    if (dladdr(reinterpret_cast<void*>(&resolve_real), &self_info)) {
        self_base = self_info.dli_fbase;
    }

    void* p = dlsym(RTLD_NEXT, name);
    if (p != 0) {
        Dl_info hit;
        if (dladdr(p, &hit) &&
            (hit.dli_fbase == self_base ||
             rbx_stub_detail::is_stub_module(hit.dli_fname))) {
            p = 0;
        }
        if (p != 0) return p;
    }

    p = dlsym(reinterpret_cast<void*>(0), name);  // RTLD_DEFAULT
    if (p != 0) {
        Dl_info hit;
        if (dladdr(p, &hit) &&
            (hit.dli_fbase == self_base ||
             rbx_stub_detail::is_stub_module(hit.dli_fname))) {
            p = 0;
        }
        if (p != 0) return p;
    }
    return 0;
}
```
`RTLD_NEXT` cannot see glibc when glibc was loaded before the provider, so the
raw-handle fallback is the normal path; both candidates are rejected when
`dladdr()` attributes them to this module or to `android_stubs`.
Bionic-only names are implemented locally or delegated in the same sweep:
`__strlen_chk`, `__strchr_chk`, `__strncpy_chk2`, `__gnu_strerror_r`, and
`atexit`; `strerror_r` binds the POSIX `__xpg_strerror_r` form.
Scan result: **0** `dlsym(RTLD_DEFAULT` occurrences, and all **365**
`resolve_real` targets exist in host libc/libm/libdl/libpthread
(`missing from host = []`). The full scan is §5.

## 5. Class scans 5.1–5.5

The following is the complete post-fix scan output, generated against the
binary in §1. Every named address carries a `=== 1_8q`-tagged source line or
symbol line.

```text
=== 1_8q POST-FIX SCAN 2026-12-05T01:16:51Z ===
=== HEAD ===
584428fe48e94f315ace7b701f0128e5e1e78eac
=== LAUNCHER SHA ===
2e20e1ea20d1d3b08be090eccb20428d52d812118449cae3d5f41c60c148f52e  build/src/rbx_launcher

=== 1_8q 5.1 CLASS 1: bionic->host constant maps ===
src/android_stubs/libc_provider.cpp:793:static unsigned long translate_ioctl_request(unsigned long request) {
src/android_stubs/libc_provider.cpp:800:    return g(fd, translate_ioctl_request(request), argp);
src/android_stubs/libc_provider_extra.cpp:60:static int translate_open_flags(int f) {
src/android_stubs/libc_provider_extra.cpp:86:static int translate_fcntl_cmd(int cmd) {
src/android_stubs/libc_provider_extra.cpp:99:static int translate_signal(int sig) {
src/android_stubs/libc_provider_extra.cpp:116:    const int tf = translate_open_flags(flags);
src/android_stubs/libc_provider_extra.cpp:126:    const int tf = translate_open_flags(flags);
src/android_stubs/libc_provider_extra.cpp:177:    const int tcmd = translate_fcntl_cmd(cmd);
src/android_stubs/libc_provider_extra.cpp:316:    return g(translate_signal(sig));
src/android_stubs/libc_provider_extra.cpp:321:    return g(pid, translate_signal(sig));
--- C1 entry points ---
src/android_stubs/libc_provider.cpp:797:int ioctl(int fd, unsigned long request, ...) {
src/android_stubs/libc_provider_extra.cpp:114:int open(const char* path, int flags, ...) {
src/android_stubs/libc_provider_extra.cpp:124:int openat(int dirfd, const char* path, int flags, ...) {
src/android_stubs/libc_provider_extra.cpp:175:int fcntl(int fd, int cmd, ...) {
src/android_stubs/libc_provider_extra.cpp:314:int raise(int sig) {
src/android_stubs/libc_provider_extra.cpp:319:int kill(int pid, int sig) {

=== 1_8q 5.2 CLASS 2: dlsym(RTLD_DEFAULT) elimination / self-resolution ===
grep -c 'dlsym(RTLD_DEFAULT' src/android_stubs/libc_provider.cpp      = 0
grep -c 'dlsym(RTLD_DEFAULT' src/android_stubs/libc_provider_extra.cpp = 0
grep -c 'dlsym(RTLD_DEFAULT' src/android_stubs/libc_provider_host.h   = 0
--- resolve_real host-missing check ---
code resolve_real targets = 365
missing from host          = []

=== 1_8q 5.3 CLASS 3: variadic forwarding ===
src/android_stubs/libc_provider.cpp:393:int fprintf(FILE* f, const char* fmt, ...) {
src/android_stubs/libc_provider.cpp:401:int snprintf(char* buf, size_t n, const char* fmt, ...) {
src/android_stubs/libc_provider.cpp:413:int printf(const char* fmt, ...) {
src/android_stubs/libc_provider.cpp:421:int sprintf(char* buf, const char* fmt, ...) {
src/android_stubs/libc_provider.cpp:598:long syscall(long n, ...) {
src/android_stubs/libc_provider.cpp:797:int ioctl(int fd, unsigned long request, ...) {
src/android_stubs/libc_provider_extra.cpp:114:int open(const char* path, int flags, ...) {
src/android_stubs/libc_provider_extra.cpp:124:int openat(int dirfd, const char* path, int flags, ...) {
src/android_stubs/libc_provider_extra.cpp:175:int fcntl(int fd, int cmd, ...) {
src/android_stubs/libc_provider_extra.cpp:233:void* mremap(void* oldAddr, size_t oldSize, size_t newSize, int flags, ...) {
src/android_stubs/libc_provider_extra.cpp:361:void syslog(int pri, const char* fmt, ...) {
src/android_stubs/libc_provider_extra.cpp:697:int fscanf(void* stream, const char* fmt, ...) {
src/android_stubs/libc_provider_extra.cpp:705:int sscanf(const char* s, const char* fmt, ...) {

=== 1_8q 5.4 CLASS 4: 64-bit/pointer return and argument types ===
src/android_stubs/libc_provider.cpp:185:int pthread_create(unsigned long* t, const void* a, void* (*f)(void*), void* arg) {
src/android_stubs/libc_provider.cpp:190:int pthread_join(unsigned long t, void** r) {
src/android_stubs/libc_provider.cpp:231:void* pthread_getspecific(void* k) {
src/android_stubs/libc_provider.cpp:241:unsigned long pthread_self(void) {
src/android_stubs/libc_provider.cpp:335:ssize_t readlink(const char* path, char* buf, size_t n) { static ssize_t (*g)(const char*, char*, size_t) = (ssize_t (*)(const char*, char*, size_t))resolve_real("readlink"); return g(path, buf, n); }
src/android_stubs/libc_provider.cpp:598:long syscall(long n, ...) {
src/android_stubs/libc_provider.cpp:651:int pthread_getschedparam(unsigned long t, int* policy, void* param) { static int (*g)(unsigned long, int*, void*) = (int (*)(unsigned long, int*, void*))resolve_real("pthread_getschedparam"); return g(t, policy, param); }
src/android_stubs/libc_provider.cpp:653:int pthread_setschedparam(unsigned long t, int policy, const void* param) { static int (*g)(unsigned long, int, const void*) = (int (*)(unsigned long, int, const void*))resolve_real("pthread_setschedparam"); return g(t, policy, param); }
src/android_stubs/libc_provider.cpp:656:int pthread_setname_np(unsigned long t, const char* n) { static int (*g)(unsigned long, const char*) = (int (*)(unsigned long, const char*))resolve_real("pthread_setname_np"); return g(t, n); }
src/android_stubs/libc_provider.cpp:658:int pthread_getname_np(unsigned long t, char* b, size_t l) { static int (*g)(unsigned long, char*, size_t) = (int (*)(unsigned long, char*, size_t))resolve_real("pthread_getname_np"); return g(t, b, l); }
src/android_stubs/libc_provider.cpp:684:int gethostname(char* n, size_t l) { static int (*g)(char*, size_t) = (int (*)(char*, size_t))resolve_real("gethostname"); return g(n, l); }
src/android_stubs/libc_provider.cpp:686:void* getservbyname(const char* n, const char* p) { static void* (*g)(const char*, const char*) = (void* (*)(const char*, const char*))resolve_real("getservbyname"); return g(n, p); }
src/android_stubs/libc_provider.cpp:688:void* getservbyport(int p, const char* n) { static void* (*g)(int, const char*) = (void* (*)(int, const char*))resolve_real("getservbyport"); return g(p, n); }
src/android_stubs/libc_provider.cpp:690:void* getnetbyname(const char* n) { static void* (*g)(const char*) = (void* (*)(const char*))resolve_real("getnetbyname"); return g(n); }
src/android_stubs/libc_provider.cpp:692:void* getnetbyaddr(unsigned int n, int t) { static void* (*g)(unsigned int, int) = (void* (*)(unsigned int, int))resolve_real("getnetbyaddr"); return g(n, t); }
src/android_stubs/libc_provider.cpp:696:void* gethostbyaddr(const void* n, unsigned int t, int type) { static void* (*g)(const void*, unsigned int, int) = (void* (*)(const void*, unsigned int, int))resolve_real("gethostbyaddr"); return g(n, t, type); }
src/android_stubs/libc_provider.cpp:698:void* gethostbyname(const char* n) { static void* (*g)(const char*) = (void* (*)(const char*))resolve_real("gethostbyname"); return g(n); }
src/android_stubs/libc_provider.cpp:704:void* getprotobyname(const char* n) { static void* (*g)(const char*) = (void* (*)(const char*))resolve_real("getprotobyname"); return g(n); }
src/android_stubs/libc_provider.cpp:706:void* getprotobynumber(int p) { static void* (*g)(int) = (void* (*)(int))resolve_real("getprotobynumber"); return g(p); }
src/android_stubs/libc_provider.cpp:754:time_t mktime(struct tm* tm) { static time_t (*g)(struct tm*) = (time_t (*)(struct tm*))resolve_real("mktime"); return g(tm); }
src/android_stubs/libc_provider.cpp:778:ssize_t send(int fd, const void* buf, size_t len, int flags) { static ssize_t (*g)(int, const void*, size_t, int) = (ssize_t (*)(int, const void*, size_t, int))resolve_real("send"); return g(fd, buf, len, flags); }
src/android_stubs/libc_provider.cpp:780:ssize_t recv(int fd, void* buf, size_t len, int flags) { static ssize_t (*g)(int, void*, size_t, int) = (ssize_t (*)(int, void*, size_t, int))resolve_real("recv"); return g(fd, buf, len, flags); }
src/android_stubs/libc_provider.cpp:782:ssize_t sendto(int fd, const void* buf, size_t len, int flags, const struct sockaddr* addr, unsigned int addrlen) { static ssize_t (*g)(int, const void*, size_t, int, const struct sockaddr*, unsigned int) = (ssize_t (*)(int, const void*, size_t, int, const struct sockaddr*, unsigned int))resolve_real("sendto"); return g(fd, buf, len, flags, addr, addrlen); }
src/android_stubs/libc_provider.cpp:784:ssize_t recvfrom(int fd, void* buf, size_t len, int flags, struct sockaddr* addr, unsigned int* addrlen) { static ssize_t (*g)(int, void*, size_t, int, struct sockaddr*, unsigned int*) = (ssize_t (*)(int, void*, size_t, int, struct sockaddr*, unsigned int*))resolve_real("recvfrom"); return g(fd, buf, len, flags, addr, addrlen); }
src/android_stubs/libc_provider_extra.cpp:134:long lseek(int fd, long off, int whence) {
src/android_stubs/libc_provider_extra.cpp:139:long pread(int fd, void* buf, size_t n, long off) {
src/android_stubs/libc_provider_extra.cpp:155:long pwrite(int fd, const void* buf, size_t n, long off) {
src/android_stubs/libc_provider_extra.cpp:294:unsigned long getauxval(unsigned long type) {

=== 1_8q 5.5 CLASS 5: FILE*/handle/struct translation ===
src/android_stubs/libc_provider.cpp:396:    int r = g(translate_bionic_file(f), fmt, ap);
src/android_stubs/libc_provider.cpp:409:int vfprintf(FILE* f, const char* fmt, va_list ap) { static int (*g)(FILE*, const char*, va_list) = (int (*)(FILE*, const char*, va_list))resolve_real("vfprintf"); return g(translate_bionic_file(f), fmt, ap); }
src/android_stubs/libc_provider.cpp:435:int fputs(const char* s, FILE* f) { static int (*g)(const char*, FILE*) = (int (*)(const char*, FILE*))resolve_real("fputs"); return g(s, translate_bionic_file(f)); }
src/android_stubs/libc_provider.cpp:437:int fputc(int c, FILE* f) { static int (*g)(int, FILE*) = (int (*)(int, FILE*))resolve_real("fputc"); return g(c, translate_bionic_file(f)); }
src/android_stubs/libc_provider.cpp:439:int getc(FILE* f) { static int (*g)(FILE*) = (int (*)(FILE*))resolve_real("getc"); return g(translate_bionic_file(f)); }
src/android_stubs/libc_provider.cpp:441:int fgetc(FILE* f) { static int (*g)(FILE*) = (int (*)(FILE*))resolve_real("fgetc"); return g(translate_bionic_file(f)); }
src/android_stubs/libc_provider.cpp:443:int ungetc(int c, FILE* f) { static int (*g)(int, FILE*) = (int (*)(int, FILE*))resolve_real("ungetc"); return g(c, translate_bionic_file(f)); }
src/android_stubs/libc_provider.cpp:449:// storage. translate_bionic_file() maps the three standard streams onto the
src/android_stubs/libc_provider.cpp:453:extern "C" FILE* translate_bionic_file(FILE* f) {
src/android_stubs/libc_provider.cpp:468:    return g(translate_bionic_file(f));
src/android_stubs/libc_provider.cpp:471:int feof(FILE* f) { static int (*g)(FILE*) = (int (*)(FILE*))resolve_real("feof"); return g(translate_bionic_file(f)); }
src/android_stubs/libc_provider.cpp:473:int ferror(FILE* f) { static int (*g)(FILE*) = (int (*)(FILE*))resolve_real("ferror"); return g(translate_bionic_file(f)); }
src/android_stubs/libc_provider.cpp:475:int fseek(FILE* f, long o, int w) { static int (*g)(FILE*, long, int) = (int (*)(FILE*, long, int))resolve_real("fseek"); return g(translate_bionic_file(f), o, w); }
src/android_stubs/libc_provider.cpp:477:long ftell(FILE* f) { static long (*g)(FILE*) = (long (*)(FILE*))resolve_real("ftell"); return g(translate_bionic_file(f)); }
src/android_stubs/libc_provider.cpp:479:int fileno(FILE* f) { static int (*g)(FILE*) = (int (*)(FILE*))resolve_real("fileno"); return g(translate_bionic_file(f)); }
src/android_stubs/libc_provider.cpp:483:int fclose(FILE* f) { static int (*g)(FILE*) = (int (*)(FILE*))resolve_real("fclose"); return g(translate_bionic_file(f)); }
src/android_stubs/libc_provider.cpp:485:size_t fread(void* b, size_t s, size_t n, FILE* f) { static size_t (*g)(void*, size_t, size_t, FILE*) = (size_t (*)(void*, size_t, size_t, FILE*))resolve_real("fread"); return g(b, s, n, translate_bionic_file(f)); }
src/android_stubs/libc_provider.cpp:487:size_t fwrite(const void* b, size_t s, size_t n, FILE* f) { static size_t (*g)(const void*, size_t, size_t, FILE*) = (size_t (*)(const void*, size_t, size_t, FILE*))resolve_real("fwrite"); return g(b, s, n, translate_bionic_file(f)); }
src/android_stubs/libc_provider.cpp:489:char* fgets(char* b, int n, FILE* f) { static char* (*g)(char*, int, FILE*) = (char* (*)(char*, int, FILE*))resolve_real("fgets"); return g(b, n, translate_bionic_file(f)); }
src/android_stubs/libc_provider.cpp:491:int fseeko(FILE* f, off_t o, int w) { static int (*g)(FILE*, off_t, int) = (int (*)(FILE*, off_t, int))resolve_real("fseeko"); return g(translate_bionic_file(f), o, w); }
src/android_stubs/libc_provider.cpp:493:off_t ftello(FILE* f) { static off_t (*g)(FILE*) = (off_t (*)(FILE*))resolve_real("ftello"); return g(translate_bionic_file(f)); }
src/android_stubs/libc_provider.cpp:505:int setvbuf(FILE* f, char* b, int mode, size_t s) { static int (*g)(FILE*, char*, int, size_t) = (int (*)(FILE*, char*, int, size_t))resolve_real("setvbuf"); return g(translate_bionic_file(f), b, mode, s); }
src/android_stubs/libc_provider_extra.cpp:689:    g((void*)translate_bionic_file((FILE*)stream));
src/android_stubs/libc_provider_extra.cpp:700:    int r = g ? g((void*)translate_bionic_file((FILE*)stream), fmt, ap) : -1;
src/android_stubs/libc_provider_extra.cpp:735:    return g(wc, (void*)translate_bionic_file((FILE*)stream));
src/android_stubs/libc_provider_extra.cpp:740:    return g((void*)translate_bionic_file((FILE*)stream));
src/android_stubs/libc_provider_extra.cpp:745:    return g(wc, (void*)translate_bionic_file((FILE*)stream));
--- defer candidates (struct/handle class) ---
src/android_stubs/libc_provider.cpp:236:int pthread_sigmask(int how, const void* s, void* o) {
src/android_stubs/libc_provider.cpp:339:int stat(const char* path, void* buf) { static int (*g)(const char*, void*) = (int (*)(const char*, void*))resolve_real("stat"); return g(path, buf); }
src/android_stubs/libc_provider.cpp:341:int lstat(const char* path, void* buf) { static int (*g)(const char*, void*) = (int (*)(const char*, void*))resolve_real("lstat"); return g(path, buf); }
src/android_stubs/libc_provider.cpp:343:int fstat(int fd, void* buf) { static int (*g)(int, void*) = (int (*)(int, void*))resolve_real("fstat"); return g(fd, buf); }
src/android_stubs/libc_provider.cpp:349:int setjmp(void* env, int save) {
src/android_stubs/libc_provider.cpp:354:void longjmp(void* env, int val) {
src/android_stubs/libc_provider.cpp:359:int _setjmp(void* env, int save) {
src/android_stubs/libc_provider.cpp:364:void _longjmp(void* env, int val) {
src/android_stubs/libc_provider_extra.cpp:336:void* opendir(const char* name) {
src/android_stubs/libc_provider_extra.cpp:341:void* readdir(void* dir) {
src/android_stubs/libc_provider_extra.cpp:346:int closedir(void* dir) {
src/android_stubs/libc_provider_extra.cpp:425:int select(int nfds, void* rd, void* wr, void* ex, void* timeout) {
src/android_stubs/libc_provider_extra.cpp:432:int sigaction(int sig, const void* act, void* old) {
src/android_stubs/libc_provider_extra.cpp:442:int sigemptyset(void* set) {
src/android_stubs/libc_provider_extra.cpp:447:int sigfillset(void* set) {

=== 1_8q 5.6 __sF layout ===
   901: 0000000000032ec0   456 OBJECT  GLOBAL DEFAULT   25 __sF
   984: 0000000000032070     8 OBJECT  GLOBAL DEFAULT   24 stdin
  1060: 0000000000032068     8 OBJECT  GLOBAL DEFAULT   24 stdout
  1082: 0000000000032060     8 OBJECT  GLOBAL DEFAULT   24 stderr
0000000000031fc0  0000014c00000006 R_X86_64_GLOB_DAT      0000000000032ec0 __sF@@LIBC + 0
0000000000032060  0000014c00000001 R_X86_64_64            0000000000032ec0 __sF@@LIBC + 130
0000000000032068  0000014c00000001 R_X86_64_64            0000000000032ec0 __sF@@LIBC + 98
0000000000032070  0000014c00000001 R_X86_64_64            0000000000032ec0 __sF@@LIBC + 0

=== 1_8q 5.7 modified-symbol offsets ===
000000000000c190 T __strlen_chk
000000000000c500 T __strchr_chk
000000000000c7e0 T __strncpy_chk2
000000000000e380 T pthread_create
000000000000eb20 T pthread_once
0000000000011c10 T readlink
00000000000137e0 t translate_bionic_file
0000000000013ad0 T fprintf
0000000000013c70 T fputs
0000000000013cf0 T fputc
0000000000013ed0 T fflush
0000000000014190 T fopen
00000000000144d0 T fwrite
0000000000015050 T setvbuf
00000000000175e0 T syscall
0000000000017ee0 T pthread_attr_setschedparam
000000000001cbc0 T ioctl
000000000001e150 T open
000000000001f630 T fcntl
000000000002bb40 T clearerr
000000000002bfb0 T fscanf
000000000002cd00 T strerror_r
000000000002cdb0 T __gnu_strerror_r
0000000000032ec0 B __sF

=== 1_8q 5.8 libroblox stream offsets (__sF stride 0x98) ===
0000000002c2b000 <Java_com_google_androidgamesdk_GameActivity_initializeNativeCode@@LIBROBLOX+0x2d2b0>:
 2c2b000:	bc a7 ff ff 48       	mov    $0x48ffffa7,%esp
 2c2b005:	c7 83 98 00 00 00 00 	movl   $0x0,0x98(%rbx)
 2c2b00c:	00 00 00 
 2c2b00f:	c7 83 a0 00 00 00 ff 	movl   $0xffffffff,0xa0(%rbx)
 2c2b016:	ff ff ff 
 2c2b019:	be 98 00 00 00       	mov    $0x98,%esi
 2c2b01e:	48 03 35 3b b4 3c 04 	add    0x43cb43b(%rip),%rsi        # 6ff6460 <strncat@plt+0x534d00>
 2c2b025:	4c 8d 2d 04 4c 4c 04 	lea    0x44c4c04(%rip),%r13        # 70efc30 <__stop_ls_rbx_dyninit5@@Base+0x1e878>
 2c2b02c:	48 8d 15 5d 4c 4c 04 	lea    0x44c4c5d(%rip),%rdx        # 70efc90 <__stop_ls_rbx_dyninit5@@Base+0x1e8d8>
 2c2b033:	4c 89 ef             	mov    %r13,%rdi
 2c2b036:	e8 d5 03 00 00       	call   2c2b410 <Java_com_google_androidgamesdk_GameActivity_initializeNativeCode@@LIBROBLOX+0x2d6c0>
 2c2b03b:	4c 8d 25 b6 47 4c 04 	lea    0x44c47b6(%rip),%r12        # 70ef7f8 <__stop_ls_rbx_dyninit5@@Base+0x1e440>
 2c2b042:	49 c7 44 24 38 00 00 	movq   $0x0,0x38(%r12)
 2c2b049:	00 00 
 2c2b04b:	4c 8d 3d 16 6c f1 03 	lea    0x3f16c16(%rip),%r15        # 6b41c68 <strncat@plt+0x80508>
 2c2b052:	49 8d 5f 18          	lea    0x18(%r15),%rbx
 2c2b056:	49 89 1c 24          	mov    %rbx,(%r12)
 2c2b05a:	49 83 c7 40          	add    $0x40,%r15
 2c2b05e:	4d 89 7c 24 08       	mov    %r15,0x8(%r12)
 2c2b063:	4d 8d 74 24 08       	lea    0x8(%r12),%r14
 2c2b068:	4c 89 f7             	mov    %r14,%rdi
 2c2b06b:	4c 89 ee             	mov    %r13,%rsi
 2c2b06e:	e8 4d a7 ff ff       	call   2c257c0 <Java_com_google_androidgamesdk_GameActivity_initializeNativeCode@@LIBROBLOX+0x27a70>
 2c2b073:	49 c7 84 24 90 00 00 	movq   $0x0,0x90(%r12)
 2c2b07a:	00 00 00 00 00 
 2c2b07f:	41 c7 84 24 98 00 00 	movl   $0xffffffff,0x98(%r12)
 2c2b086:	00 ff ff ff ff 
 2c2b08b:	be 30 01 00 00       	mov    $0x130,%esi
 2c2b090:	48 03 35 c9 b3 3c 04 	add    0x43cb3c9(%rip),%rsi        # 6ff6460 <strncat@plt+0x534d00>
 2c2b097:	4c 8d 2d fa 4b 4c 04 	lea    0x44c4bfa(%rip),%r13        # 70efc98 <__stop_ls_rbx_dyninit5@@Base+0x1e8e0>
 2c2b09e:	48                   	rex.W
 2c2b09f:	8d                   	.byte 0x8d

=== 1_8q 5.9 deferred candidates imported by libroblox ===
pthread_mutex_lock             IMPORTED
pthread_cond_wait              IMPORTED
pthread_cond_timedwait         IMPORTED
pthread_attr_getstack          IMPORTED
pthread_attr_setschedparam     IMPORTED
stat                           IMPORTED
lstat                          IMPORTED
fstat                          IMPORTED
select                         IMPORTED
sigaction                      IMPORTED
sigemptyset                    IMPORTED
sigfillset                     IMPORTED
opendir                        IMPORTED
readdir                        IMPORTED
closedir                       IMPORTED
setjmp                         IMPORTED
longjmp                        IMPORTED
syscall                        IMPORTED

=== 1_8q 5.10 openat/kill exported offsets ===
0000000000022990 T kill
000000000001e2b0 T openat
```

## 6. Classification and dispositions

Legend: **FIXED** = code changed and built into the §1 binary; **DEFERRED** =
known bionic/glibc layout or handle mismatch, scheduled for 1.8r with a
reason; **NOT-APPLICABLE** = scan candidate with no defect (already correct,
ABI-identical, or not imported).

### 6.1 Class 1 — bionic→host constant maps

- `open`, `openat`, `fcntl`, `ioctl`, `kill`, `raise` — **FIXED**. Explicit
  `translate_open_flags`, `translate_fcntl_cmd`, `translate_ioctl_request`,
  `translate_signal`; on Linux generic x86_64 these are identities, but the
  boundary is now one auditable place. Entry points are at
  `libc_provider.cpp:797` and `libc_provider_extra.cpp:114/124/175/314/319`.
  `kill` and `openat` are exported at `0x22990` and `0x1e2b0` (§5.7).

### 6.2 Class 2 — self-resolution / dlsym

- Every `dlsym(RTLD_DEFAULT, "X")` — **FIXED**. Counts are `0/0/0` for the
  two TUs and the header; 365 targets, 0 missing on the host (§5.2).
- `__strlen_chk` — **FIXED**; still delegates to host `strlen` (`0xc190`).
- `__strchr_chk` — **FIXED**; delegates to host `strchr` (`0xc500`).
- `__strncpy_chk2` — **FIXED**; delegates to host `__strncpy_chk` (`0xc7e0`).
- `__gnu_strerror_r` — **FIXED**; copies host `strerror` text (`0x2cdb0`).
- `strerror_r` — **FIXED**; binds `__xpg_strerror_r` (`0x2cd00`).
- `atexit` — **FIXED**; registers through host `__cxa_atexit`.
- `getprotbynumber` — **NOT-APPLICABLE**; misspelled alias of
  `getprotobynumber`, not imported by libroblox.

### 6.3 Class 3 — variadic forwarding

- `open`, `openat`, `fcntl`, `ioctl` — **FIXED**; forward the optional
  mode/argument only for commands that carry one (`F_GETFD/F_GETFL/F_GETOWN/
  `F_GETSIG` skip it).
- `syscall` — **FIXED**; `long` number/return and six forwarded `long` args.
  Runtime evidence: the only call is `syscall(0xba)` = `SYS_gettid`
  (`rdi=0xba`, no other live argument), §6.7.
- `execl*` — **NOT-APPLICABLE**; not imported by libroblox.
- `fprintf`/`snprintf`/`printf`/`sprintf`/`fscanf`/`sscanf` —
  **NOT-APPLICABLE**; already `va_list`-bridged by 1.8m and unchanged.
- `syslog` — **NOT-APPLICABLE**; forwards `va_list` to host `vsyslog`.
- `mremap` — **NOT-APPLICABLE**; already forwards the optional new address.

### 6.4 Class 4 — width/pointer types

- `pthread_create` — **FIXED**; four arguments (`start_routine`, `arg`) and
  `pthread_t*`. `pthread_join/detach/equal` take `unsigned long`;
  `pthread_self` returns `unsigned long`; `pthread_exit` is `noreturn`.
- `pthread_once` — **FIXED**; two arguments (`init_routine`).
- `pthread_getspecific` — **FIXED**; returns `void*`.
- `pthread_getschedparam/setschedparam`, `pthread_setname_np/getname_np` —
  **FIXED**; `pthread_t` is `unsigned long`.
- `pthread_attr_setschedparam` — **FIXED**; bionic takes two arguments
  (`attr`, `const struct sched_param*`), not three.
- `pthread_getattr_np` — **FIXED** (1.8o); 64-bit `pthread_t` preserved.
- `getauxval` — **FIXED**; `unsigned long` return (`0x294` extra TU).
- `mktime` — **FIXED**; `time_t` return.
- `gethostname` — **FIXED**; `size_t` length.
- `gethostbyaddr/byname`, `getservbyname/byport`, `getnetbyname/byaddr`,
  `getprotobyname/number` — **FIXED**; pointer returns and 64-bit fields.
- `readlink`, `send`, `recv` — **FIXED**; `ssize_t`; `sendto`, `recvfrom`,
  `pread`, `pwrite`, `lseek`, `read`, `write` already use `ssize_t`/`long`.
- `bind`, `accept`, `connect`, `getsockname`, `getpeername` —
  **NOT-APPLICABLE**; `socklen_t` is `unsigned int` on LP64 and ABI-identical.

### 6.5 Class 5 — `FILE*` and struct/handle translation

- `translate_bionic_file()` — **FIXED**; maps `__sF+0x000/0x098/0x130` to
  host `stdin/stdout/stderr`, passes every other pointer through.
- `fwrite`, `fflush`, `fputs`, `fputc`, `fprintf`, `vfprintf`, `fread`,
  `fgets`, `fgetc`, `getc`, `ungetc`, `feof`, `ferror`, `fseek`, `ftell`,
  `fileno`, `fclose`, `fseeko`, `ftello`, `setvbuf`, `clearerr`, `fscanf`,
  `fputwc`, `getwc`, `ungetwc` — **FIXED**; all translate their `FILE*`.
- `fopen`/`fdopen` — **NOT-APPLICABLE**; they *return* host `FILE*` values
  and must not translate them.
- `__sF` layout — **FIXED**; `readelf -sW` reports size `456` (`0x1c8`) and
  rela entries at `+0x0`, `+0x98`, `+0x130`; libroblox itself builds streams
  with `mov $0x98,%esi` and `mov $0x130,%esi` (§5.8).
- `pthread_mutex_lock/unlock/trylock/destroy/init` — **DEFERRED to 1.8r**:
  bionic `pthread_mutex_t` is a 4-byte atomic word; glibc reads
  `__lock/__count/__owner/__kind` across 40 bytes. The diagnostic run
  recorded one call (`rdi=0x7ffff5c97110`) that survived on zero state, but
  safety is not established. (§6.7)
- `pthread_cond_wait/timedwait/signal/broadcast/init/destroy` — **DEFERRED**:
  bionic 4-byte cond vs glibc 48-byte object; same class.
- `pthread_attr_*` — **DEFERRED**: attribute-object layout/clock fields not
  yet reconciled (the two-argument `setschedparam` arity itself is fixed).
- `stat`, `lstat`, `fstat` — **DEFERRED**: `struct stat` field offsets and
  `st_atim/st_mtim` representation differ; forwarding into a bionic buffer
  would write beyond/at wrong offsets.
- `opendir`, `readdir`, `closedir` — **DEFERRED**: `struct dirent`
  (`d_type`, `d_off`, name location) differs.
- `sigaction`, `sigemptyset`, `sigfillset`, `pthread_sigmask` —
  **DEFERRED**: `sigset_t`/`struct sigaction` contract must be reconciled.
- `select` — **DEFERRED**: `fd_set` size/bit layout contract.
- `setjmp`, `longjmp` — **DEFERRED to 1.8r** (newly found by the broadened
  scan): bionic LP64 `jmp_buf` is `long[11]` (88 bytes) with mangled
  registers plus cookie/checksum; glibc's `jmp_buf` is 200 bytes. The
  current passthrough would write 200 bytes into an 88-byte caller buffer.
  The diagnostic run recorded **zero** `setjmp`/`longjmp` hits before the
  HardAssert, so it is latent, not the active wall. (§6.7)

### 6.6 Status

C1–C4 are fixed. C5's `FILE*` half is fixed; C5's struct/handle half is
deferred. Therefore the stop-rule verdict is **PARTIAL (candidate)**:
`NEXT-WALL = OTHER`, six tests pass, but a scoped part of C5 remains for
1.8r. The builder does not stamp PASSED.

### 6.7 Runtime diagnostic for deferred/non-obvious candidates

`recon/logs/diag_1_8q.gdb` places capped entry breakpoints on the candidates
and stops at the same `int3`. Of the mutex/cond family only
`pthread_mutex_lock` is entered (once); `setjmp`/`longjmp`, the
stat/dirent/sigset/fd_set candidates, and `pthread_attr_setschedparam` are
never entered before the JNI wall.

```text
=== 1_8q DIAG stub_base=0x7fffeeb47000
=== 1_8q DIAG HIT pthread_mutex_lock           rdi=0x7ffff5c97110
=== 1_8q DIAG HIT syscall                      rdi=0xba rsi=0x5550 rdx=0x3 rcx=0x47 r8=0x7ffff7fb9000 r9=0x7ffff7fb9010
```

## 7. Fix details and machine evidence

### 7.1 `translate_bionic_file` and the stdio call sites

Source (`libc_provider.cpp`):
```cpp
extern "C" FILE* translate_bionic_file(FILE* f) {
    unsigned char* p = (unsigned char*)f;
    if (p == 0) return f;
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
```
`fwrite` calls the helper at `0x144f8` and tail-jumps to host glibc:
```text
=== 1_8q OBJDUMP fwrite (build/android_stubs/libc.so) ===
00000000000144d0 <fwrite>:
   144d0:	41 55                	push   %r13
   144d2:	49 89 d5             	mov    %rdx,%r13
   144d5:	41 54                	push   %r12
   144d7:	49 89 f4             	mov    %rsi,%r12
   144da:	55                   	push   %rbp
   144db:	48 89 fd             	mov    %rdi,%rbp
   144de:	53                   	push   %rbx
   144df:	48 83 ec 18          	sub    $0x18,%rsp
   144e3:	0f b6 05 ee e3 01 00 	movzbl 0x1e3ee(%rip),%eax        # 328d8 <_ZGVZ6fwriteE1g>
   144ea:	84 c0                	test   %al,%al
   144ec:	74 32                	je     14520 <fwrite+0x50>
   144ee:	48 8b 1d eb e3 01 00 	mov    0x1e3eb(%rip),%rbx        # 328e0 <_ZZ6fwriteE1g>
   144f5:	48 89 cf             	mov    %rcx,%rdi
   144f8:	e8 e3 f2 ff ff       	call   137e0 <translate_bionic_file>
   144fd:	48 83 c4 18          	add    $0x18,%rsp
   14501:	4c 89 ea             	mov    %r13,%rdx
   14504:	4c 89 e6             	mov    %r12,%rsi
   14507:	48 89 c1             	mov    %rax,%rcx
   1450a:	48 89 ef             	mov    %rbp,%rdi
   1450d:	48 89 d8             	mov    %rbx,%rax
   14510:	5b                   	pop    %rbx
   14511:	5d                   	pop    %rbp
   14512:	41 5c                	pop    %r12
   14514:	41 5d                	pop    %r13
```
`fflush` does the same at `0x13eed` (the old `+0x100`/`+0x200` clauses are
gone):
```text
=== 1_8q OBJDUMP fflush (build/android_stubs/libc.so) ===
0000000000013ed0 <fflush>:
   13ed0:	53                   	push   %rbx
   13ed1:	48 89 fa             	mov    %rdi,%rdx
   13ed4:	48 83 ec 10          	sub    $0x10,%rsp
   13ed8:	0f b6 05 89 ea 01 00 	movzbl 0x1ea89(%rip),%eax        # 32968 <_ZGVZ6fflushE1g>
   13edf:	84 c0                	test   %al,%al
   13ee1:	74 1d                	je     13f00 <fflush+0x30>
   13ee3:	48 8b 1d 86 ea 01 00 	mov    0x1ea86(%rip),%rbx        # 32970 <_ZZ6fflushE1g>
   13eea:	48 89 d7             	mov    %rdx,%rdi
   13eed:	e8 ee f8 ff ff       	call   137e0 <translate_bionic_file>
   13ef2:	48 83 c4 10          	add    $0x10,%rsp
   13ef6:	48 89 c7             	mov    %rax,%rdi
   13ef9:	48 89 d8             	mov    %rbx,%rax
   13efc:	5b                   	pop    %rbx
   13efd:	ff e0                	jmp    *%rax
   13eff:	90                   	nop
   13f00:	48 89 7c 24 08       	mov    %rdi,0x8(%rsp)
   13f05:	48 8d 3d 5c ea 01 00 	lea    0x1ea5c(%rip),%rdi        # 32968 <_ZGVZ6fflushE1g>
   13f0c:	e8 8f 71 ff ff       	call   b0a0 <__cxa_guard_acquire@plt>
   13f11:	48 8b 54 24 08       	mov    0x8(%rsp),%rdx
   13f16:	85 c0                	test   %eax,%eax
   13f18:	74 c9                	je     13ee3 <fflush+0x13>
   13f1a:	48 8d 3d 55 0f ff ff 	lea    -0xf0ab(%rip),%rdi        # 4e76 <LIBC+0x4e76>
```
### 7.2 `__sF` layout

```text
=== 1_8q READELF __sF
   901: 0000000000032ec0   456 OBJECT  GLOBAL DEFAULT   25 __sF

=== 1_8q RELOCATIONS (`readelf -rW … | grep __sF`)
0000000000031fc0  0000014c00000006 R_X86_64_GLOB_DAT      0000000000032ec0 __sF@@LIBC + 0
0000000000032060  0000014c00000001 R_X86_64_64            0000000000032ec0 __sF@@LIBC + 130
0000000000032068  0000014c00000001 R_X86_64_64            0000000000032ec0 __sF@@LIBC + 98
0000000000032070  0000014c00000001 R_X86_64_64            0000000000032ec0 __sF@@LIBC + 0
```

The three `R_X86_64_64` slots at `0x32060`/`0x32068`/`0x32070` initialize the
exported `stderr`/`stdout`/`stdin` objects to `__sF + 0x130`/`+0x98`/`+0x0`,
matching the `nm` symbol order in §5.6.
libroblox builds the same two offsets from the `__sF` GOT at `0x6ff6460`:
```text
=== 1_8q OBJDUMP libroblox __sF stream construction (0x2c2b019 / 0x2c2b08b) ===
 2c2b019:	be 98 00 00 00       	mov    $0x98,%esi
 2c2b01e:	48 03 35 3b b4 3c 04 	add    0x43cb43b(%rip),%rsi        # 6ff6460 <strncat@plt+0x534d00>
 2c2b025:	4c 8d 2d 04 4c 4c 04 	lea    0x44c4c04(%rip),%r13        # 70efc30 <__stop_ls_rbx_dyninit5@@Base+0x1e878>
 2c2b08b:	be 30 01 00 00       	mov    $0x130,%esi
 2c2b090:	48 03 35 c9 b3 3c 04 	add    0x43cb3c9(%rip),%rsi        # 6ff6460 <strncat@plt+0x534d00>
 2c2b097:	4c                   	rex.WR
```
### 7.3 C1/C3/C4 code and disassembly

```cpp
int open(const char* path, int flags, ...) {
    static int (*g)(const char*, int, ...) = (int (*)(const char*, int, ...))resolve_real("open");
    const int tf = translate_open_flags(flags);
    if ((tf & (0000100 | 020200000)) != 0) {  // O_CREAT | O_TMPFILE
        va_list ap; va_start(ap, flags); int mode = va_arg(ap, int); va_end(ap);
        return g(path, tf, mode);
    }
    return g(path, tf);
}

int fcntl(int fd, int cmd, ...) {
    static int (*g)(int, int, ...) = (int (*)(int, int, ...))resolve_real("fcntl");
    const int tcmd = translate_fcntl_cmd(cmd);
    if (cmd == 1 || cmd == 3 || cmd == 9 || cmd == 11) return g(fd, tcmd);
    va_list ap; va_start(ap, cmd); long arg = va_arg(ap, long); va_end(ap);
    return g(fd, tcmd, arg);
}

long syscall(long n, ...) {
    static long (*g)(long, ...) = (long (*)(long, ...))resolve_real("syscall");
    va_list ap; va_start(ap, n);
    long a1 = va_arg(ap, long); long a2 = va_arg(ap, long);
    long a3 = va_arg(ap, long); long a4 = va_arg(ap, long);
    long a5 = va_arg(ap, long); long a6 = va_arg(ap, long);
    va_end(ap);
    return g(n, a1, a2, a3, a4, a5, a6);
}
```
`syscall` saves six argument registers before the resolver call:
```text
=== 1_8q OBJDUMP syscall (build/android_stubs/libc.so) ===
00000000000175e0 <syscall>:
   175e0:	48 83 ec 68          	sub    $0x68,%rsp
   175e4:	49 89 fa             	mov    %rdi,%r10
   175e7:	48 89 74 24 38       	mov    %rsi,0x38(%rsp)
   175ec:	48 89 54 24 40       	mov    %rdx,0x40(%rsp)
   175f1:	48 89 4c 24 48       	mov    %rcx,0x48(%rsp)
   175f6:	4c 89 44 24 50       	mov    %r8,0x50(%rsp)
   175fb:	4c 89 4c 24 58       	mov    %r9,0x58(%rsp)
   17600:	0f b6 05 71 b0 01 00 	movzbl 0x1b071(%rip),%eax        # 32678 <_ZGVZ7syscallE1g>
   17607:	84 c0                	test   %al,%al
   17609:	74 55                	je     17660 <syscall+0x80>
   1760b:	48 8d 44 24 70       	lea    0x70(%rsp),%rax
   17610:	c7 44 24 18 08 00 00 	movl   $0x8,0x18(%rsp)
   17617:	00 
   17618:	4c 89 d7             	mov    %r10,%rdi
   1761b:	48 89 44 24 20       	mov    %rax,0x20(%rsp)
   17620:	48 8d 44 24 30       	lea    0x30(%rsp),%rax
   17625:	48 83 ec 08          	sub    $0x8,%rsp
   17629:	48 89 44 24 30       	mov    %rax,0x30(%rsp)
```
`pthread_create` takes four arguments; `pthread_attr_setschedparam` takes two:
```text
=== 1_8q OBJDUMP pthread_create (build/android_stubs/libc.so) ===
000000000000e380 <pthread_create>:
    e380:	0f b6 05 61 49 02 00 	movzbl 0x24961(%rip),%eax        # 32ce8 <_ZGVZ14pthread_createE1g>
    e387:	84 c0                	test   %al,%al
    e389:	74 0d                	je     e398 <pthread_create+0x18>
    e38b:	ff 25 5f 49 02 00    	jmp    *0x2495f(%rip)        # 32cf0 <_ZZ14pthread_createE1g>
    e391:	0f 1f 80 00 00 00 00 	nopl   0x0(%rax)
    e398:	48 83 ec 28          	sub    $0x28,%rsp
    e39c:	48 89 3c 24          	mov    %rdi,(%rsp)
    e3a0:	48 8d 3d 41 49 02 00 	lea    0x24941(%rip),%rdi        # 32ce8 <_ZGVZ14pthread_createE1g>
    e3a7:	48 89 4c 24 18       	mov    %rcx,0x18(%rsp)
    e3ac:	48 89 54 24 10       	mov    %rdx,0x10(%rsp)
    e3b1:	48 89 74 24 08       	mov    %rsi,0x8(%rsp)
    e3b6:	e8 e5 cc ff ff       	call   b0a0 <__cxa_guard_acquire@plt>
    e3bb:	4c 8b 04 24          	mov    (%rsp),%r8
    e3bf:	48 8b 74 24 08       	mov    0x8(%rsp),%rsi
```
```text
=== 1_8q OBJDUMP pthread_attr_setschedparam (build/android_stubs/libc.so) ===
0000000000017ee0 <pthread_attr_setschedparam>:
   17ee0:	0f b6 05 01 a7 01 00 	movzbl 0x1a701(%rip),%eax        # 325e8 <_ZGVZ26pthread_attr_setschedparamE1g>
   17ee7:	84 c0                	test   %al,%al
   17ee9:	74 0d                	je     17ef8 <pthread_attr_setschedparam+0x18>
   17eeb:	ff 25 ff a6 01 00    	jmp    *0x1a6ff(%rip)        # 325f0 <_ZZ26pthread_attr_setschedparamE1g>
   17ef1:	0f 1f 80 00 00 00 00 	nopl   0x0(%rax)
   17ef8:	48 83 ec 18          	sub    $0x18,%rsp
   17efc:	48 89 3c 24          	mov    %rdi,(%rsp)
   17f00:	48 8d 3d e1 a6 01 00 	lea    0x1a6e1(%rip),%rdi        # 325e8 <_ZGVZ26pthread_attr_setschedparamE1g>
   17f07:	48 89 74 24 08       	mov    %rsi,0x8(%rsp)
   17f0c:	e8 8f 31 ff ff       	call   b0a0 <__cxa_guard_acquire@plt>
   17f11:	48 8b 14 24          	mov    (%rsp),%rdx
   17f15:	48 8b 74 24 08       	mov    0x8(%rsp),%rsi
   17f1a:	85 c0                	test   %eax,%eax
   17f1c:	75 12                	jne    17f30 <pthread_attr_setschedparam+0x50>
   17f1e:	48 89 d7             	mov    %rdx,%rdi
   17f21:	48 83 c4 18          	add    $0x18,%rsp
   17f25:	ff 25 c5 a6 01 00    	jmp    *0x1a6c5(%rip)        # 325f0 <_ZZ26pthread_attr_setschedparamE1g>
   17f2b:	0f 1f 44 00 00       	nopl   0x0(%rax,%rax,1)
```
### 7.4 Bionic-only helpers

`__strlen_chk` still tail-jumps to the host `strlen` pointer:
```text
=== 1_8q OBJDUMP __strlen_chk (build/android_stubs/libc.so) ===
000000000000c190 <__strlen_chk>:
    c190:	48 83 ec 68          	sub    $0x68,%rsp
    c194:	48 89 5c 24 58       	mov    %rbx,0x58(%rsp)
    c199:	0f b6 05 98 6c 02 00 	movzbl 0x26c98(%rip),%eax        # 32e38 <_ZGVZ12__strlen_chkE1g>
    c1a0:	48 89 fb             	mov    %rdi,%rbx
    c1a3:	84 c0                	test   %al,%al
    c1a5:	74 19                	je     c1c0 <__strlen_chk+0x30>
    c1a7:	48 89 df             	mov    %rbx,%rdi
    c1aa:	48 8b 5c 24 58       	mov    0x58(%rsp),%rbx
    c1af:	48 83 c4 68          	add    $0x68,%rsp
    c1b3:	ff 25 87 6c 02 00    	jmp    *0x26c87(%rip)        # 32e40 <_ZZ12__strlen_chkE1g>
    c1b9:	0f 1f 80 00 00 00 00 	nopl   0x0(%rax)
    c1c0:	48 8d 3d 71 6c 02 00 	lea    0x26c71(%rip),%rdi        # 32e38 <_ZGVZ12__strlen_chkE1g>
```
`__strchr_chk` and `__strncpy_chk2` resolve host string routines:
```text
=== 1_8q OBJDUMP __strchr_chk (build/android_stubs/libc.so) ===
000000000000c500 <__strchr_chk>:
    c500:	48 83 ec 68          	sub    $0x68,%rsp
    c504:	48 89 5c 24 50       	mov    %rbx,0x50(%rsp)
    c509:	48 89 fb             	mov    %rdi,%rbx
    c50c:	48 89 6c 24 58       	mov    %rbp,0x58(%rsp)
    c511:	0f b6 05 f0 68 02 00 	movzbl 0x268f0(%rip),%eax        # 32e08 <_ZGVZ12__strchr_chkE1g>
    c518:	89 f5                	mov    %esi,%ebp
    c51a:	84 c0                	test   %al,%al
    c51c:	74 22                	je     c540 <__strchr_chk+0x40>
    c51e:	89 ee                	mov    %ebp,%esi
    c520:	48 89 df             	mov    %rbx,%rdi
    c523:	48 8b 6c 24 58       	mov    0x58(%rsp),%rbp
    c528:	48 8b 5c 24 50       	mov    0x50(%rsp),%rbx
```
```text
=== 1_8q OBJDUMP __strncpy_chk2 (build/android_stubs/libc.so) ===
000000000000c7e0 <__strncpy_chk2>:
    c7e0:	0f b6 05 01 66 02 00 	movzbl 0x26601(%rip),%eax        # 32de8 <_ZGVZ14__strncpy_chk2E1g>
    c7e7:	84 c0                	test   %al,%al
    c7e9:	74 0d                	je     c7f8 <__strncpy_chk2+0x18>
    c7eb:	ff 25 ff 65 02 00    	jmp    *0x265ff(%rip)        # 32df0 <_ZZ14__strncpy_chk2E1g>
    c7f1:	0f 1f 80 00 00 00 00 	nopl   0x0(%rax)
    c7f8:	48 83 ec 28          	sub    $0x28,%rsp
    c7fc:	48 89 3c 24          	mov    %rdi,(%rsp)
    c800:	48 8d 3d e1 65 02 00 	lea    0x265e1(%rip),%rdi        # 32de8 <_ZGVZ14__strncpy_chk2E1g>
    c807:	48 89 4c 24 18       	mov    %rcx,0x18(%rsp)
    c80c:	48 89 54 24 10       	mov    %rdx,0x10(%rsp)
```
`strerror_r` binds `__xpg_strerror_r`; `__gnu_strerror_r` copies host text:
```text
=== 1_8q OBJDUMP strerror_r (build/android_stubs/libc.so) ===
000000000002cd00 <strerror_r>:
   2cd00:	0f b6 05 91 65 00 00 	movzbl 0x6591(%rip),%eax        # 33298 <_ZGVZ10strerror_rE1g>
   2cd07:	84 c0                	test   %al,%al
   2cd09:	74 15                	je     2cd20 <strerror_r+0x20>
   2cd0b:	48 8b 05 8e 65 00 00 	mov    0x658e(%rip),%rax        # 332a0 <_ZZ10strerror_rE1g>
   2cd12:	48 85 c0             	test   %rax,%rax
   2cd15:	0f 84 7c 00 00 00    	je     2cd97 <strerror_r+0x97>
   2cd1b:	ff e0                	jmp    *%rax
   2cd1d:	0f 1f 00             	nopl   (%rax)
   2cd20:	48 83 ec 28          	sub    $0x28,%rsp
   2cd24:	89 7c 24 0c          	mov    %edi,0xc(%rsp)
   2cd28:	48 8d 3d 69 65 00 00 	lea    0x6569(%rip),%rdi        # 33298 <_ZGVZ10strerror_rE1g>
   2cd2f:	48 89 54 24 18       	mov    %rdx,0x18(%rsp)
   2cd34:	48 89 74 24 10       	mov    %rsi,0x10(%rsp)
   2cd39:	e8 62 e3 fd ff       	call   b0a0 <__cxa_guard_acquire@plt>
```
```text
=== 1_8q OBJDUMP __gnu_strerror_r (build/android_stubs/libc.so) ===
000000000002cdb0 <__gnu_strerror_r>:
   2cdb0:	41 54                	push   %r12
   2cdb2:	89 f9                	mov    %edi,%ecx
   2cdb4:	49 89 f4             	mov    %rsi,%r12
   2cdb7:	55                   	push   %rbp
   2cdb8:	53                   	push   %rbx
   2cdb9:	48 89 d3             	mov    %rdx,%rbx
   2cdbc:	48 83 ec 10          	sub    $0x10,%rsp
   2cdc0:	0f b6 05 c1 64 00 00 	movzbl 0x64c1(%rip),%eax        # 33288 <_ZGVZ16__gnu_strerror_rE1g>
   2cdc7:	84 c0                	test   %al,%al
   2cdc9:	0f 84 81 00 00 00    	je     2ce50 <__gnu_strerror_r+0xa0>
   2cdcf:	4d 85 e4             	test   %r12,%r12
   2cdd2:	48 8b 05 b7 64 00 00 	mov    0x64b7(%rip),%rax        # 33290 <_ZZ16__gnu_strerror_rE1g>
   2cdd9:	40 0f 95 c5          	setne  %bpl
   2cddd:	48 85 db             	test   %rbx,%rbx
```
### 7.5 Diffstat

```text
$ git diff --stat 8b9213d..584428f
 src/android_stubs/libc_provider.cpp       | 567 ++++++++++++++++--------------
 src/android_stubs/libc_provider.map       |   2 +
 src/android_stubs/libc_provider_extra.cpp | 424 +++++++++++++---------
 src/android_stubs/libc_provider_host.h    |  98 ++++++
 4 files changed, 663 insertions(+), 428 deletions(-)
```

## 8. Build and tests inside `rbx-dev`

Clean build (`cmake --build build --clean-first -j$(nproc)`), tail:
```text
[ 79%] Built target provider_libm
[ 82%] Building CXX object src/android_stubs/CMakeFiles/stub_roblox.dir/roblox_stub.cpp.o
[ 84%] Linking CXX shared library ../../android_stubs/libroblox.so
[ 87%] Building CXX object src/CMakeFiles/rbx_launcher.dir/loader/main.cpp.o
[ 87%] Built target stub_roblox
[ 89%] Linking CXX executable rbx_launcher
[ 89%] Built target rbx_launcher
[ 92%] Linking CXX static library librbx_offsets_core.a
[ 92%] Built target rbx_offsets_core
[ 94%] Building CXX object src/offsets/CMakeFiles/dump_offsets.dir/dump_offsets.cpp.o
[ 97%] Linking CXX shared library ../../android_stubs/libc.so
[ 97%] Built target provider_libc
[100%] Linking CXX executable dump_offsets
[100%] Built target dump_offsets
```
Full `ctest --output-on-failure`:
```text
Test project /var/home/xvolfic/roblox-android-executor/build
    Start 1: extract_recon_selftest
1/6 Test #1: extract_recon_selftest ...........   Passed    0.18 sec
    Start 2: launcher_smoke_test
2/6 Test #2: launcher_smoke_test ..............   Passed    0.94 sec
    Start 3: offset_dumper_smoke_test
3/6 Test #3: offset_dumper_smoke_test .........   Passed    0.42 sec
    Start 4: gles_stub_test
4/6 Test #4: gles_stub_test ...................   Passed    0.16 sec
    Start 5: unpack_relocs_test
5/6 Test #5: unpack_relocs_test ...............   Passed    5.92 sec
    Start 6: flags_check
6/6 Test #6: flags_check ......................   Passed    0.24 sec

100% tests passed out of 6

Total Test time (real) =   7.87 sec
```
The required line is present: **`100% tests passed out of 6`**.

## 9. Mega-probe design

`recon/logs/probe_1_8q.gdb`:
- catches the load of `libroblox.unpacked.so`;
- computes `$b` from the exported anchor `0x1b121f0` and prints
  `=== 1_8q BASE` **before** `continue`;
- prints `=== 1_8q SOLIB stub_base=... glibc_base=...`;
- reads the symbol table of the *loaded* stub with `nm` and derives every
  breakpoint address at runtime, printing `=== 1_8q BP-SYM <name>` so a
  rebuild cannot silently invalidate a hardcoded offset;
- places capped entry breakpoints on every modified function and prints
  `=== 1_8q FN-ENTRY <name>` plus the argument register and whether it
  points into `__sF`;
- also breaks on host glibc `fwrite`/`fflush` and resolves the translated
  `_IO_FILE*` with `info symbol`;
- at the stop prints `x/8i $rip-24`, `info registers`, `bt 12`, and
  classifies `NEXT-WALL = <class 1|2|3|4|5|OTHER>`.

Full script:

```gdb
shell echo "=== 1_8q HEAD $(git rev-parse HEAD) LAUNCHER $(sha256sum build/src/rbx_launcher | cut -d' ' -f1)"

set pagination off
set confirm off
set width 0
set debuginfod enabled off
set breakpoint pending on
set env LD_LIBRARY_PATH=build/android_stubs
handle SIGSEGV stop print nopass
handle SIGABRT stop print nopass
handle SIGTRAP stop print nopass

# Catch the load of the published library, then compute $b from the exported
# anchor (file vaddr 0x1b121f0).  $b is printed BEFORE continue.
catch load libroblox.unpacked
run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so

set $b = (unsigned long)&Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent - 0x1b121f0
printf "=== 1_8q BASE = 0x%lx\n", $b

python
import gdb
import subprocess

out = gdb.execute("info sharedlibrary", to_string=True)
stub = glibc = stub_end = None
for line in out.splitlines():
    t = line.rstrip()
    if t.endswith("build/android_stubs/libc.so"):
        parts = t.split()
        stub = int(parts[0], 16)
        try:
            stub_end = int(parts[1], 16)
        except Exception:
            stub_end = stub + 0x40000
    elif t.endswith("/usr/lib64/libc.so.6"):
        glibc = int(t.split()[0], 16)
print("=== 1_8q SOLIB stub_base=0x%x glibc_base=0x%x" % (stub, glibc))
gdb.execute("set $stub_base = 0x%x" % stub)
gdb.execute("set $stub_end = 0x%x" % (stub_end or (stub + 0x40000)))
gdb.execute("set $glibc_base = 0x%x" % glibc)

def symtab(so, dynamic=False):
    args = ["nm"] + (["-D"] if dynamic else []) + [so]
    raw = subprocess.check_output(args, text=True)
    offs = {}
    for line in raw.splitlines():
        p = line.split()
        if len(p) >= 3 and p[1] in ("T", "t", "W", "w", "B", "b", "D", "d", "R", "r"):
            offs.setdefault(p[2].split("@")[0], int(p[0], 16))
    return offs

stub_syms = symtab("build/android_stubs/libc.so")
glibc_syms = symtab("/lib64/libc.so.6", dynamic=True)
gdb.execute("set $sF = 0x%x" % (stub + stub_syms["__sF"]))
print("=== 1_8q __sF = 0x%x (stub + 0x%x)" % (stub + stub_syms["__sF"], stub_syms["__sF"]))

hits = {}

class EntryBP(gdb.Breakpoint):
    def __init__(self, addr, name, reg, cap, host=False):
        super().__init__("*0x%x" % addr, gdb.BP_BREAKPOINT, internal=True)
        self.name = name
        self.reg = reg
        self.cap = cap
        self.host = host
        self.n = 0

    def stop(self):
        if self.n >= self.cap:
            return False
        self.n += 1
        val = int(gdb.parse_and_eval("$" + self.reg)) & 0xffffffffffffffff
        sF = int(gdb.parse_and_eval("$sF"))
        if sF <= val < sF + 0x1c8:
            kind = "bionic=__sF+0x%x" % (val - sF)
        else:
            kind = "host/other"
        print("=== 1_8q FN-ENTRY %-22s #%d %s=0x%lx %s"
              % (self.name, self.n, self.reg, val, kind))
        if self.host and self.n <= 3:
            try:
                print("=== 1_8q   " + gdb.execute("info symbol 0x%x" % val, to_string=True).strip())
            except gdb.error:
                pass
        return False

# name, FILE*/argument register, hit cap
stub_targets = [
    ("translate_bionic_file", "rdi", 8),
    ("fwrite", "rcx", 3),
    ("fflush", "rdi", 3),
    ("fputs", "rsi", 2),
    ("fputc", "rsi", 2),
    ("fprintf", "rdi", 2),
    ("fopen", "rdi", 2),
    ("fscanf", "rdi", 2),
    ("clearerr", "rdi", 2),
    ("setvbuf", "rdi", 2),
    ("pthread_create", "rdi", 2),
    ("pthread_once", "rdi", 2),
    ("open", "rdi", 2),
    ("fcntl", "rdi", 2),
    ("ioctl", "rdi", 2),
    ("syscall", "rdi", 2),
    ("readlink", "rdi", 2),
    ("pthread_attr_setschedparam", "rdi", 2),
    ("__strlen_chk", "rdi", 2),
    ("__strchr_chk", "rdi", 2),
    ("__strncpy_chk2", "rdi", 2),
    ("__gnu_strerror_r", "rdi", 2),
]
for name, reg, cap in stub_targets:
    off = stub_syms.get(name)
    if off is None:
        print("=== 1_8q BP-MISSING %s" % name)
        continue
    print("=== 1_8q BP-SYM %-24s stub+0x%-6x = 0x%x" % (name, off, stub + off))
    EntryBP(stub + off, name, reg, cap)

# Host glibc entry points: show that bionic FILE* values were translated to
# real _IO_FILE* objects before the host implementation is called.
for name, reg, cap in [("fwrite", "rcx", 3), ("fflush", "rdi", 3)]:
    off = glibc_syms[name]
    print("=== 1_8q BP-SYM glibc_%-18s glibc+0x%-6x = 0x%x" % (name, off, glibc + off))
    EntryBP(glibc + off, "glibc_" + name, reg, cap, host=True)
end

continue

printf "=== 1_8q AT-STOP ===\n"
printf "=== 1_8q RIP = 0x%lx RIP-BASE = 0x%lx RIP-GLIBC = 0x%lx\n", $rip, $rip - $b, $rip - $glibc_base
printf "=== 1_8q rdi=0x%lx rsi=0x%lx rdx=0x%lx rcx=0x%lx rbx=0x%lx r12=0x%lx\n", $rdi, $rsi, $rdx, $rcx, $rbx, $r12
printf "=== 1_8q stub_base=0x%lx glibc_base=0x%lx\n", $stub_base, $glibc_base
printf "=== 1_8q x/8i rip-24 ===\n"
x/8i $rip - 24
printf "=== 1_8q REGS ===\n"
info registers
printf "=== 1_8q BT ===\n"
bt 12

python
import gdb

rip = int(gdb.parse_and_eval("$rip")) & 0xffffffffffffffff
b = int(gdb.parse_and_eval("$b")) & 0xffffffffffffffff
stub = int(gdb.parse_and_eval("$stub_base")) & 0xffffffffffffffff
stub_end = int(gdb.parse_and_eval("$stub_end")) & 0xffffffffffffffff

signo = 0
try:
    signo = int(gdb.parse_and_eval("$_siginfo.si_signo"))
except Exception:
    try:
        if int(gdb.parse_and_eval("*(unsigned char*)($rip - 1)")) == 0xcc:
            signo = 5
    except Exception:
        pass

try:
    sym = gdb.execute("info symbol 0x%x" % rip, to_string=True).strip()
except gdb.error:
    sym = "<unknown>"

stdio = ("fwrite", "fflush", "fputs", "fputc", "fread", "fgets",
         "fclose", "fprintf", "fscanf", "feof", "ferror", "clearerr",
         "vfprintf")

cls = "OTHER"
reason = "unclassified stop"
if signo == 5:
    cls = "OTHER"
    reason = "SIGTRAP (deliberate int3 / HardAssert), not a libc ABI fault"
elif signo == 6:
    cls = "OTHER"
    reason = "SIGABRT outside the known libc ABI classes"
elif signo == 11:
    if any(n in sym for n in stdio):
        cls = "5"
        reason = "SIGSEGV in glibc stdio: bionic FILE*/struct-layout class"
    elif stub <= rip < stub_end:
        cls = "2"
        reason = "SIGSEGV inside the bionic stub: self-resolution/forwarding class"
    else:
        cls = "OTHER"
        reason = "SIGSEGV outside the known libc/fd classes"
else:
    reason = "signal %d at %s" % (signo, sym)

print("=== 1_8q STOP-SIGNAL = %d" % signo)
print("=== 1_8q STOP-SYMBOL = %s" % sym)
print("=== 1_8q NEXT-WALL = %s" % cls)
print("=== 1_8q CLASS-REASON = %s" % reason)
end
```

## 10. Builder post-fix probe output

Full log from `gdb -q -batch -x recon/logs/probe_1_8q.gdb ./build/src/rbx_launcher`:
```text

This GDB supports auto-downloading debuginfo from the following URLs:
  <ima:enforcing>
  <https://debuginfod.fedoraproject.org/>
  <ima:ignore>
Enable debuginfod for this session? (y or [n]) [answered N; input not from terminal]
Debuginfod has been disabled.
To make this setting permanent, add 'set debuginfod enabled off' to .gdbinit.
=== 1_8q HEAD 584428fe48e94f315ace7b701f0128e5e1e78eac LAUNCHER 2e20e1ea20d1d3b08be090eccb20428d52d812118449cae3d5f41c60c148f52e
Catchpoint 1 (load)
/usr/share/gdb/auto-load/usr/lib64/libstdc++.so.6.0.36-gdb.py:39: DeprecationWarning: os.path.commonprefix() is deprecated. Use os.path.commonpath() for longest path prefix.
  prefix = os.path.commonprefix ([libdir, pythondir])
[Thread debugging using libthread_db enabled]
Using host libthread_db library "/usr/lib64/libthread_db.so.1".

Catchpoint 1
  Inferior loaded recon/tmp/lib/x86_64/libroblox.unpacked.so
    build/android_stubs/libandroid.so
    build/android_stubs/liblog.so
    build/android_stubs/libOpenMAXAL.so
    build/android_stubs/libmediandk.so
    build/android_stubs/libGLESv2.so
    build/android_stubs/libEGL.so
    build/android_stubs/libOpenSLES.so
    build/android_stubs/libdl.so
    build/android_stubs/libm.so
    build/android_stubs/libc.so
dl_open_worker_begin (a=0x7fffffffd0f0) at dl-open.c:733
warning: 733	dl-open.c: No such file or directory
=== 1_8q BASE = 0x7fffeeba8000
=== 1_8q SOLIB stub_base=0x7fffeeb47000 glibc_base=0x7ffff79a0000
=== 1_8q __sF = 0x7fffeeb79ec0 (stub + 0x32ec0)
=== 1_8q BP-SYM translate_bionic_file    stub+0x137e0  = 0x7fffeeb5a7e0
=== 1_8q BP-SYM fwrite                   stub+0x144d0  = 0x7fffeeb5b4d0
=== 1_8q BP-SYM fflush                   stub+0x13ed0  = 0x7fffeeb5aed0
=== 1_8q BP-SYM fputs                    stub+0x13c70  = 0x7fffeeb5ac70
=== 1_8q BP-SYM fputc                    stub+0x13cf0  = 0x7fffeeb5acf0
=== 1_8q BP-SYM fprintf                  stub+0x13ad0  = 0x7fffeeb5aad0
=== 1_8q BP-SYM fopen                    stub+0x14190  = 0x7fffeeb5b190
=== 1_8q BP-SYM fscanf                   stub+0x2bfb0  = 0x7fffeeb72fb0
=== 1_8q BP-SYM clearerr                 stub+0x2bb40  = 0x7fffeeb72b40
=== 1_8q BP-SYM setvbuf                  stub+0x15050  = 0x7fffeeb5c050
=== 1_8q BP-SYM pthread_create           stub+0xe380   = 0x7fffeeb55380
=== 1_8q BP-SYM pthread_once             stub+0xeb20   = 0x7fffeeb55b20
=== 1_8q BP-SYM open                     stub+0x1e150  = 0x7fffeeb65150
=== 1_8q BP-SYM fcntl                    stub+0x1f630  = 0x7fffeeb66630
=== 1_8q BP-SYM ioctl                    stub+0x1cbc0  = 0x7fffeeb63bc0
=== 1_8q BP-SYM syscall                  stub+0x175e0  = 0x7fffeeb5e5e0
=== 1_8q BP-SYM readlink                 stub+0x11c10  = 0x7fffeeb58c10
=== 1_8q BP-SYM pthread_attr_setschedparam stub+0x17ee0  = 0x7fffeeb5eee0
=== 1_8q BP-SYM __strlen_chk             stub+0xc190   = 0x7fffeeb53190
=== 1_8q BP-SYM __strchr_chk             stub+0xc500   = 0x7fffeeb53500
=== 1_8q BP-SYM __strncpy_chk2           stub+0xc7e0   = 0x7fffeeb537e0
=== 1_8q BP-SYM __gnu_strerror_r         stub+0x2cdb0  = 0x7fffeeb73db0
=== 1_8q BP-SYM glibc_fwrite             glibc+0xd8590  = 0x7ffff7a78590
=== 1_8q BP-SYM glibc_fflush             glibc+0xd7480  = 0x7ffff7a77480
=== 1_8q FN-ENTRY open                   #1 rdi=0x7fffffffccf9 host/other
=== 1_8q FN-ENTRY fopen                  #1 rdi=0x7fffef0886fe host/other
=== 1_8q FN-ENTRY translate_bionic_file  #1 rdi=0x41d8b0 host/other
=== 1_8q FN-ENTRY translate_bionic_file  #2 rdi=0x41d8b0 host/other
=== 1_8q FN-ENTRY translate_bionic_file  #3 rdi=0x41d8b0 host/other
=== 1_8q FN-ENTRY translate_bionic_file  #4 rdi=0x41d8b0 host/other
=== 1_8q FN-ENTRY translate_bionic_file  #5 rdi=0x41d8b0 host/other
=== 1_8q FN-ENTRY translate_bionic_file  #6 rdi=0x41d8b0 host/other
=== 1_8q FN-ENTRY translate_bionic_file  #7 rdi=0x41d8b0 host/other
=== 1_8q FN-ENTRY translate_bionic_file  #8 rdi=0x41d8b0 host/other
=== 1_8q FN-ENTRY fopen                  #2 rdi=0x7fffeee65d36 host/other
=== 1_8q FN-ENTRY pthread_once           #1 rdi=0x7ffff5c98f28 host/other
=== 1_8q FN-ENTRY pthread_once           #2 rdi=0x7ffff5c98f28 host/other
=== 1_8q FN-ENTRY syscall                #1 rdi=0xba host/other
=== 1_8q FN-ENTRY __strlen_chk           #1 rdi=0x7fffffffcbf0 host/other
=== 1_8q FN-ENTRY __strlen_chk           #2 rdi=0x7fffffffcbf0 host/other
=== 1_8q FN-ENTRY fscanf                 #1 rdi=0x41d8b0 host/other
=== 1_8q FN-ENTRY fscanf                 #2 rdi=0x41d8b0 host/other
=== 1_8q FN-ENTRY open                   #2 rdi=0x7fffffffcd29 host/other
[liblog] W JNIMain: Failed to find LoggingProtocol class, process timestamps will be inaccurate. Check proguard config.
[liblog] W JNIMain: DeviceStaticParams is null.
[liblog] E rbx.jni: cant find class com/roblox/engine/jni/video/MediaCodecInfoUtils
=== 1_8q FN-ENTRY fwrite                 #1 rcx=0x7fffeeb79f58 bionic=__sF+0x98
=== 1_8q FN-ENTRY glibc_fwrite           #1 rcx=0x7ffff7b95580 host/other
=== 1_8q   _IO_2_1_stdout_ in section .data of /usr/lib64/libc.so.6
=== 1_8q FN-ENTRY fflush                 #1 rdi=0x7fffeeb79f58 bionic=__sF+0x98
=== 1_8q FN-ENTRY glibc_fflush           #1 rdi=0x7ffff7b95580 host/other
=== 1_8q   _IO_2_1_stdout_ in section .data of /usr/lib64/libc.so.6
=== 1_8q FN-ENTRY fwrite                 #2 rcx=0x7fffeeb79ff0 bionic=__sF+0x130
=== 1_8q FN-ENTRY glibc_fwrite           #2 rcx=0x7ffff7b954a0 host/other
=== 1_8q   _IO_2_1_stderr_ in section .data of /usr/lib64/libc.so.6
RBXCRASH: HardAssert (Failed to get a class loader from Java class com/roblox/engine/jni/NativeGLJavaInterface, because the class itself cannot be found.)
=== 1_8q FN-ENTRY fwrite                 #3 rcx=0x7fffeeb79ff0 bionic=__sF+0x130
=== 1_8q FN-ENTRY glibc_fwrite           #3 rcx=0x7ffff7b954a0 host/other
=== 1_8q   _IO_2_1_stderr_ in section .data of /usr/lib64/libc.so.6
=== 1_8q FN-ENTRY fflush                 #2 rdi=0x7fffeeb79ff0 bionic=__sF+0x130
=== 1_8q FN-ENTRY glibc_fflush           #2 rdi=0x7ffff7b954a0 host/other
=== 1_8q   _IO_2_1_stderr_ in section .data of /usr/lib64/libc.so.6

Program received signal SIGTRAP, Trace/breakpoint trap.
0x00007ffff55fbeb5 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
=== 1_8q AT-STOP ===
=== 1_8q RIP = 0x7ffff55fbeb5 RIP-BASE = 0x6a53eb5 RIP-GLIBC = 0xfffffffffdc5beb5
=== 1_8q rdi=0xfffffc01 rsi=0x0 rdx=0x0 rcx=0xc000000000000000 rbx=0x7fffffffd2e0 r12=0x7fffeeb79050
=== 1_8q stub_base=0x7fffeeb47000 glibc_base=0x7ffff79a0000
=== 1_8q x/8i rip-24 ===
   0x7ffff55fbe9d:	cmpb   $0x0,0xce5fe4(%rip)        # 0x7ffff62e1e88
   0x7ffff55fbea4:	je     0x7ffff55fbeb4
   0x7ffff55fbea6:	cmpb   $0x0,0x658e23(%rip)        # 0x7ffff5c54cd0
   0x7ffff55fbead:	je     0x7ffff55fbeb4
   0x7ffff55fbeaf:	call   0x7ffff5667830 <abort@plt>
   0x7ffff55fbeb4:	int3
=> 0x7ffff55fbeb5:	mov    %eax,%eax
   0x7ffff55fbeb7:	call   0x7ffff5667830 <abort@plt>
=== 1_8q REGS ===
rax            0x0                 0
rbx            0x7fffffffd2e0      140737488343776
rcx            0xc000000000000000  -4611686018427387904
rdx            0x0                 0
rsi            0x0                 0
rdi            0xfffffc01          4294966273
rbp            0x7fffffffd340      0x7fffffffd340
rsp            0x7fffffffd2e0      0x7fffffffd2e0
r8             0x7ffff7a3abe0      140737348086752
r9             0x7ffff79a650c      140737347478796
r10            0x7ffff79b4d40      140737347538240
r11            0xffff800008659b48  -140737347478712
r12            0x7fffeeb79050      140737198395472
r13            0x7fffffffd601      140737488344577
r14            0x7fffae090440      140736113214528
r15            0x7fffeefa0f13      140737202753299
rip            0x7ffff55fbeb5      0x7ffff55fbeb5
eflags         0x246               [ PF ZF IF ]
cs             0x33                51
ss             0x2b                43
ds             0x0                 0
es             0x0                 0
fs             0x0                 0
gs             0x0                 0
fs_base        0x7ffff799b780      140737347434368
gs_base        0x0                 0
=== 1_8q BT ===
#0  0x00007ffff55fbeb5 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#1  0x00007ffff55fbcca in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#2  0x00007ffff0b61f8f in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#3  0x00007ffff0b508ac in JNI_OnLoad () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#4  0x000000000040245a in main ()
=== 1_8q STOP-SIGNAL = 5
=== 1_8q STOP-SYMBOL = No symbol matches 0x7ffff55fbeb5.
=== 1_8q NEXT-WALL = OTHER
=== 1_8q CLASS-REASON = SIGTRAP (deliberate int3 / HardAssert), not a libc ABI fault
```

Key observations:
- `BASE = 0x7fffeeba8000`, `stub_base = 0x7fffeeb47000`,
  `glibc_base = 0x7ffff79a0000`.
- `fwrite`/`fflush` enter with `__sF+0x98` and `__sF+0x130`; the glibc
  entries receive `0x7ffff7b95580` (`_IO_2_1_stdout_`) and
  `0x7ffff7b954a0` (`_IO_2_1_stderr_`). C5 translation is exercised.
- `syscall` enters with `rdi=0xba` (`SYS_gettid`).
- Stop: `SIGTRAP`, RIP `0x7ffff55fbeb5` = libroblox + `0x6a53eb5`, with
  `int3` then `call abort@plt`; backtrace `#3 JNI_OnLoad`.
- `=== 1_8q NEXT-WALL = OTHER` and
  `CLASS-REASON = SIGTRAP (deliberate int3 / HardAssert), not a libc ABI fault`.

## 11. Verifier reprobe (must be completed by the verifier)

- [ ] verifier reran `recon/logs/probe_1_8q.gdb` against a fresh build and
  confirmed `=== 1_8q NEXT-WALL = OTHER`, not class 1–5.
- [ ] verifier confirmed the `FN-ENTRY` series shows bionic `__sF+0x98` /
  `+0x130` translated to `_IO_2_1_stdout_` / `_IO_2_1_stderr_`.
- [ ] verifier confirmed `readelf -sW build/android_stubs/libc.so` reports
  `__sF` size `456` and `grep -c 'dlsym(RTLD_DEFAULT'` is `0`.
- [ ] verifier confirmed `100% tests passed out of 6`.
- [ ] verifier recorded the verdict (PASSED only if it accepts the scoped
  1.8r C5 defers; otherwise PARTIAL).

## 12. Deliverables, artifacts, and next phase

- [x] §1 provenance: `git rev-parse HEAD`, launcher/stub/libroblox hashes,
  manifest, and 1.8k–1.8p commit log.
- [x] §4–§5: `resolve_real` source, zero `dlsym(RTLD_DEFAULT`, 365/365 host
  targets, and complete 5.1–5.5 scan.
- [x] §6: every scan candidate classified FIXED / DEFERRED / NOT-APPLICABLE
  with reasons.
- [x] §7: `translate_bionic_file`, stdio wiring, `__sF` size/offsets, C1/C3/C4
  code and object-code evidence.
- [x] §8: clean build and `100% tests passed out of 6`.
- [x] §9–§10: probe script and full builder output; `NEXT-WALL = OTHER`.
- [ ] §11 verifier reprobe (left unchecked for the verifier).
- [ ] 1.8r: pthread mutex/cond/attr, `struct stat`, `struct dirent`,
  `sigset_t`, `fd_set`, and `jmp_buf` translation.
- [ ] 1.9 not started; 2b remains blocked on the four manual signatures.

Artifacts committed with this document:
- `recon/logs/scan_1_8q_post.txt`
- `recon/logs/objdump_1_8q.txt`
- `recon/logs/probe_1_8q.gdb`, `recon/logs/probe_1_8q.log`
- `recon/logs/diag_1_8q.gdb`, `recon/logs/diag_1_8q.log`
- `recon/logs/build_1_8q.log`, `recon/logs/ctest_1_8q.log`

