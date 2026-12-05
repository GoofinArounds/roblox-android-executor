# Phase 1.8r+s+t Gate: C5 struct/handle pass, HardAssert classification, 1.9 kickoff

**Builder classification: `TRACK-A = COMPLETE/PARTIAL`, `TRACK-B = B2`, `NEXT-WALL = B2-HARDASSERT`.**

This pass closes the C5 struct/handle sweep from the 1.8q deferral list. Seven
of the eight families are settled by machine evidence: six are byte-compatible
pass-throughs on x86_64, and `sigset_t`/`sigaction` is translated. The eighth,
`jmp_buf`, is **BLOCKED** and is not forwarded. The `int3` that follows is
classified **B2** (a missing Android Java/class-loader capability), so Track C
does not fire and Track D's `1.9 KICKOFF` is written in §11. All six tests pass.
The verifier rerun in §16 is left unchecked and the builder does **not** stamp
PASSED.

The allocation-site disassembly changed the pre-work strategy table: the
working hypothesis was T3 pointer→slot pools for `pthread_mutex_t`/`cond_t`/
`attr_t` and field translation for `struct stat`, but the disassembly proves
those bionic LP64 objects occupy the same bytes as glibc and are only ever
touched through forwarded calls. They are therefore T1 pass-throughs. Only the
signal types genuinely differ in width/layout, and only those are translated.

---

## 1. Pre-run provenance

Source and logs were produced at the fix commit itself. The probes print the
same `HEAD` and launcher hash in their first line. The gate document and logs
are committed separately as the evidence commit; the source fix they record is
`a6ea6ae`.

```text
=== 1_8rst HEAD a6ea6ae7a5e2b04ca42dc2cd82b0b48dc9a2cd72 LAUNCHER 2e20e1ea20d1d3b08be090eccb20428d52d812118449cae3d5f41c60c148f52e
=== 1_8rst BASE = 0x7fffeeba8000
=== 1_8rst SOLIB stub_base=0x7fffeeb46000 glibc_base=0x7ffff79a0000 liblog_base=0x7fffeeb9e000
```

`$b` is the libroblox load base; `RIP-BASE` is measured against it:

```text
=== 1_8rst RIP = 0x7ffff55fbeb5 RIP-BASE = 0x6a53eb5 RIP-GLIBC = 0xfffffffffdc5beb5
=== 1_8rst stub_base=0x7fffeeb46000 glibc_base=0x7ffff79a0000
```

```text
$ git rev-parse HEAD
a6ea6ae7a5e2b04ca42dc2cd82b0b48dc9a2cd72

$ sha256sum build/src/rbx_launcher build/android_stubs/libc.so recon/tmp/lib/x86_64/libroblox.unpacked.so
2e20e1ea20d1d3b08be090eccb20428d52d812118449cae3d5f41c60c148f52e  build/src/rbx_launcher
f05136b0151dcc7e74894dbc78aea552d47e0868a5f93d5128afc0287349a7d9  build/android_stubs/libc.so
8711043e42fcd1380d681fecd3719488f9164aaece18b82f78460dc8cdc07a9b  recon/tmp/lib/x86_64/libroblox.unpacked.so

$ git log --oneline -3
a6ea6ae 1.8rst: translate bionic sigset_t/sigaction to host widths
f5b221e Phase 1.8q evidence: NEXT-WALL=OTHER (JNI HardAssert); C1-C4 and C5 FILE* fixed
584428f 1.8q: settle host-symbol resolution and bionic ABI forwarding
```

The 1.8q source commits `584428f` and `f5b221e` are untouched. `git diff
f5b221e..a6ea6ae` contains only the two files named in §10; C1–C4 and the C5
`FILE*` half are frozen.

## 2. Scope and pre-flight import scan

Track A must account for the eight deferred families. Every one is imported by
`libroblox.unpacked.so`; `fd_set` is a type, so `select` is the observable
symbol.

```text
=== 1_8rst PREFLIGHT IMPORTS 2026-12-05T01:43:56Z HEAD a6ea6ae7a5e2b04ca42dc2cd82b0b48dc9a2cd72 ===
total unique UND syms: 582
--- pthread ---
pthread_attr_destroy
pthread_attr_getstack
pthread_attr_init
pthread_attr_setdetachstate
pthread_attr_setschedparam
pthread_attr_setstacksize
pthread_cond_broadcast
pthread_cond_destroy
pthread_cond_init
pthread_cond_signal
pthread_cond_timedwait
pthread_cond_wait
pthread_mutex_destroy
pthread_mutex_init
pthread_mutex_lock
pthread_mutex_trylock
pthread_mutex_unlock
--- stat/dir/select ---
closedir
fstat
lstat
opendir
readdir
select
stat
--- signal ---
pthread_sigmask
sigaction
sigemptyset
sigfillset
--- jump ---
longjmp
setjmp
(fd_set is a type; select is the imported symbol)
```

`clearerr` and `fscanf` were already covered by 1.8q and are not re-opened.

## 3. Track A strategy table and the two layout oracles

Two independent oracles are used:

* **bionic oracle** — verbatim definitions from `android14-release` headers,
  compiled into a model (`/tmp/c5_bionic_model.c`) to print real LP64 sizes.
* **glibc oracle** — a native `sizeof`/`offsetof` probe (`/tmp/c5_sizes.c`,
  `/tmp/c5_sizes2.c`) on the build host's glibc 2.44.

```text
=== GLIBC SIZES ===
pthread_mutex_t 40
pthread_cond_t 48
pthread_attr_t 56
pthread_rwlock_t 56
pthread_mutexattr_t 4
pthread_condattr_t 4
struct stat 144
stat.st_dev 0 st_ino 8 st_mode 24 st_nlink 16
stat.st_uid 28 st_gid 32 st_rdev 40 st_size 48
stat.st_blksize 56 st_blocks 64 st_atim 72 st_mtim 88 st_ctim 104
struct dirent 280 d_name 19 d_type 18 d_reclen 16 d_off 8 d_ino 0
sigset_t 128
fd_set 128
jmp_buf 200

=== GLIBC SIGACTION ===
struct sigaction 152
sa_handler 0 sa_mask 8 sa_flags 136 sa_restorer 144
sigset_t 128 fd_set 128

=== BIONIC LP64 MODEL (headers: android14-release) ===
bionic sigset_t 8
bionic struct sigaction 32 sa_flags 0 sa_handler 8 sa_mask 16 sa_restorer 24
bionic struct stat 144 st_dev 0 st_ino 8 st_nlink 16 st_mode 24 st_size 48 st_atim 72 st_ctim 104
bionic struct dirent 280 d_name 19 d_type 18 d_reclen 16 d_off 8 d_ino 0
bionic fd_set 128
```

bionic header source (`libc/include/bits/pthread_types.h`, LP64 branches):

```c
typedef struct {
  uint32_t flags; void* stack_base; size_t stack_size; size_t guard_size;
  int32_t sched_policy; int32_t sched_priority;
#ifdef __LP64__
  char __reserved[16];
#endif
} pthread_attr_t;                       /* 56 bytes on LP64 */

typedef struct { int32_t __private[12]; } pthread_cond_t;   /* 48 bytes */
typedef struct { int32_t __private[10]; } pthread_mutex_t;  /* 40 bytes */
typedef struct { int32_t __private[14]; } pthread_rwlock_t; /* 56 bytes */
```

bionic `struct stat` (`libc/include/sys/stat.h`, `__x86_64__` branch):

```c
#define __STAT64_BODY \
  dev_t st_dev; ino_t st_ino; unsigned long st_nlink; mode_t st_mode; \
  uid_t st_uid; gid_t st_gid; unsigned int __pad0; dev_t st_rdev; \
  off_t st_size; long st_blksize; long st_blocks; \
  struct timespec st_atim; struct timespec st_mtim; struct timespec st_ctim; \
  long __pad3[3];
```

bionic LP64 `sigset_t`/`sigaction` (`libc/include/bits/signal_types.h`):

```c
#if defined(__LP64__)
#define __SIGACTION_BODY \
  int sa_flags; \
  union { sighandler_t sa_handler; void (*sa_sigaction)(int, struct siginfo*, void*); }; \
  sigset_t sa_mask; \
  void (*sa_restorer)(void);
struct sigaction { __SIGACTION_BODY };  /* 32 bytes; sigset_t is one word */
#endif
```

bionic `jmp_buf` (`libc/include/setjmp.h`):

```c
#elif defined(__x86_64__)
/** The size in words of an x86-64 jmp_buf. Inherited from OpenBSD. */
#define _JBLEN 11
...
typedef long jmp_buf[_JBLEN];           /* 11 * 8 = 88 bytes */
```

**Final strategy table**

| # | Family | bionic (LP64) | glibc | Strategy | Why |
|---|--------|---------------|-------|----------|-----|
| A1 | `pthread_mutex_t` | 40 B | 40 B | **T1** pass-through | all ops forwarded; storage matches |
| A2 | `pthread_cond_t` | 48 B | 48 B | **T1** pass-through | all ops forwarded; storage matches |
| A3 | `pthread_attr_t` | 56 B | 56 B | **T1** pass-through | all ops forwarded; storage matches |
| A4 | `stat`/`lstat`/`fstat` | 144 B, same offsets | 144 B | **T1** pass-through | field-for-field identical |
| A5 | `dirent` family | 280 B, `d_name`@19 | 280 B | **T1** pass-through | identical; `DIR*` is opaque |
| A6 | `fd_set`/`select` | 128 B | 128 B | **T1** pass-through | identical bit array |
| A7 | `sigset_t`/`sigaction` | 8 B / 32 B | 128 B / 152 B | **T2** field translation | genuine width mismatch |
| A8 | `jmp_buf`/`setjmp`/`longjmp` | 88 B | 200 B | **BLOCKED** | return frame would be the stub's |

T1 = transparent pass-through. T2 = scalar/field translation into a host-width
temporary. T3 = opaque pointer→slot pool (not needed; no T3 entry survives the
evidence).

> Excerpt convention: the per-item allocation blocks below use a normalized
> header, `=== 1_8rst ALLOC <function> callsite N ===`. The instruction lines
> under each header are copied verbatim from
> `recon/logs/alloc_1_8rst.txt`; only the header text is normalized. Likewise,
> `=== 1_8rst STUB DISASM ...` headers in §10 label verbatim output from
> `recon/logs/stub_disasm_1_8rst.txt`.

## 4. A1 — `pthread_mutex_t` (T1 pass-through)

**bionic/glibc sizes.** bionic LP64 `int32_t __private[10]` = 40 B; glibc
`pthread_mutex_t` = 40 B (§3). bionic `pthread_mutexattr_t` is a `long` (8 B)
versus glibc's 4 B, so bionic's storage is *larger*; a forwarded
`pthread_mutexattr_init` can never overrun it.

**Allocation-site disassembly.** The first `pthread_mutex_init` callsite
allocates 56 B and places `pthread_mutexattr_t` at `+0x28`, proving the mutex
occupies exactly `0x28` = 40 B:

```text
=== 1_8rst ALLOC pthread_mutex_init callsite 1 ===
 1f337e7:	mov    $0x38,%edi                        ; 56-byte object
 1f337ec:	call   ... <operator new>
 1f337f1:	mov    %rax,(%rbx)
 1f337f4:	lea    0x28(%rax),%rdi                  ; attr starts at +40
 1f337f8:	call   6abfd40 <pthread_mutexattr_init@plt>
 1f337fd:	mov    (%rbx),%rdi
 1f33800:	add    $0x28,%rdi
 1f33804:	mov    $0x1,%esi
 1f33809:	call   6abfd50 <pthread_mutexattr_settype@plt>
 1f3380e:	mov    (%rbx),%rdi
 1f33811:	lea    0x28(%rdi),%rsi
 1f33815:	call   6abf960 <pthread_mutex_init@plt>
```

A second callsite allocates 0xa8 B and initialises the mutex at `+0x10`, again
8-byte aligned:

```text
=== 1_8rst ALLOC pthread_mutex_init callsite 2 ===
 1ff7ab1:	mov    $0xa8,%esi
 1ff7ab6:	call   *(%rax)
 1ff7b12:	mov    %r12,%rdi
 1ff7b15:	add    $0x10,%rdi
 1ff7b19:	xor    %esi,%esi
 1ff7b1b:	call   6abf960 <pthread_mutex_init@plt>
```

**Strategy.** T1. The caller treats the object as opaque storage; every
operation (`init/lock/unlock/trylock/destroy` and the mutexattr calls) is
forwarded to glibc, so glibc writes and reads its own 40-byte layout inside the
bionic-sized buffer. Static initializers are all-zero in both libcs. No pool is
needed.

**Diff.** None. The existing forwarders remain unchanged.

**Residual risk (documented, not exercised before the B2 wall).** bionic's
*normal* static initializer is all-zero (`PTHREAD_MUTEX_INITIALIZER` expands to
`((PTHREAD_MUTEX_NORMAL & 3) << 14)` = 0), and glibc's normal initializer is
also all-zero, so ordinary static mutexes are compatible. bionic's
*recursive/errorcheck/adaptive* initializers encode the kind in word 0
(`1<<14`, `2<<14`, `3<<14`), whereas glibc encodes kind in word 4. A static
bionic recursive mutex would therefore be misread if it exists. All observed
startup initialisation uses `pthread_mutex_init` (§4 callsites), and the global
lock-call scan did not isolate a bionic-shaped static initializer; the
byte-pattern scan is inconclusive because the 40-byte pattern is common in code.
This is a genuine residual risk for a later phase, not a fault reached before
the B2 class-loader wall. Dynamic mutexes are T1-verified.

**Post-fix reprobe.** The runtime probe breaks on the stub's
`pthread_mutex_init`/`pthread_mutex_lock` and observes real calls before the
wall:

```text
=== 1_8rst RT-BP pthread_mutex_lock     stub+0xd160   = 0x7fffeeb53160
=== 1_8rst RT-BP pthread_mutex_init     stub+0xda60   = 0x7fffeeb53a60
=== 1_8rst RT-HITS pthread_mutex_init     3
=== 1_8rst RT-HITS pthread_mutex_lock     73
```

No `SIGSEGV`/abort on the pthread path, and the wall remains the B2 assert (§14).

## 5. A2 — `pthread_cond_t` (T1 pass-through)

**bionic/glibc sizes.** bionic LP64 `int32_t __private[12]` = 48 B; glibc
`pthread_cond_t` = 48 B (§3).

**Allocation-site disassembly.** A cond object is initialised at `+0x28` after
a mutex at `+0`, and a standalone cond is allocated at exactly 0x30 = 48 B:

```text
=== 1_8rst ALLOC pthread_cond_init callsite 1 ===
 201660a:	xor    %esi,%esi
 201660c:	call   6abf960 <pthread_mutex_init@plt>   ; mutex @ +0
 2016615:	lea    0x28(%rbx),%rdi                    ; cond @ +0x28
 2016619:	xor    %esi,%esi
 201661b:	call   6abf970 <pthread_cond_init@plt>

=== 1_8rst ALLOC pthread_cond_init callsite 4 ===
 2a6515d:	mov    $0x30,%edi                        ; 48-byte cond object
 2a65167:	call   ... <operator new>
 2a65171:	mov    %rax,%rbx
 2a65174:	mov    %rax,%rdi
 2a65177:	xor    %esi,%esi
 2a65179:	call   6abf970 <pthread_cond_init@plt>
```

A larger structure uses three mutexes at `+0x30`, `+0x58`, `+0xb0` and conds at
`+0x80`, `+0xd8`, all 8-byte aligned and inside the 0x108-byte allocation:

```text
=== 1_8rst ALLOC pthread_cond_init callsite 2 ===
 27d9da2:	mov    $0x108,%edi
 27d9dc1:	lea    0x30(%rax),%rdi
 27d9dc7:	call   6abf960 <pthread_mutex_init@plt>
 27d9dcc:	lea    0xb0(%rbx),%rdi
 27d9dd5:	call   6abf960 <pthread_mutex_init@plt>
 27d9dda:	lea    0x58(%rbx),%rdi
 27d9de0:	call   6abf960 <pthread_mutex_init@plt>
 27d9de5:	lea    0xd8(%rbx),%rdi
 27d9dee:	call   6abf970 <pthread_cond_init@plt>
 27d9df3:	mov    %rbx,%rdi
 27d9df6:	sub    $0xffffffffffffff80,%rdi
 27d9dfc:	call   6abf970 <pthread_cond_init@plt>
```

**Strategy.** T1, by the same opaque-host-storage argument as A1.

**Diff.** None.

**Post-fix reprobe.** Stub export present; the cond callsites are not reached
before the B2 assert, so runtime evidence is deferred. The layout proof above
is complete.

```text
=== 1_8rst POST-FIX STUB SYMBOLS ===
000000000000e2e0 T pthread_cond_init
```

## 6. A3 — `pthread_attr_t` (T1 pass-through)

**bionic/glibc sizes.** bionic LP64 `pthread_attr_t` = 4 + pad + 8 + 8 + 8 +
4 + 4 + `char[16]` = 56 B; glibc = 56 B (§3). The bionic definition is quoted in
§3.

**Allocation-site disassembly.** All attr objects are stack locals whose
frames reserve at least 56 B; the first is at `-0x58(%rbp)` after `sub $0x40`:

```text
=== 1_8rst ALLOC pthread_attr_init callsite 1 ===
 2a64e8b:	sub    $0x40,%rsp
 2a64eb0:	lea    -0x58(%rbp),%rdi
 2a64eb4:	call   6abfd00 <pthread_attr_init@plt>

=== 1_8rst ALLOC pthread_attr_init callsite 3 ===
 2c02edb:	sub    $0x50,%rsp
 2c02f1b:	lea    -0x68(%rbp),%r14
 2c02f1f:	mov    %r14,%rdi
 2c02f22:	call   6abfd00 <pthread_attr_init@plt>
 2c02f27:	mov    $0x200000,%esi
 2c02f2c:	mov    %r14,%rdi
 2c02f2f:	call   6abfd20 <pthread_attr_setstacksize@plt>
```

**Strategy.** T1. `pthread_attr_getstack` is the only reader and is forwarded;
`pthread_getattr_np` already fills a glibc attr and `pthread_attr_destroy`
frees it.

**Diff.** None.

**Post-fix reprobe.** The runtime probe hits `pthread_attr_getstack` and sees no
fault:

```text
=== 1_8rst RT-BP pthread_attr_getstack  stub+0x17c30  = 0x7fffeeb5dc30
=== 1_8rst RT-HITS pthread_attr_getstack  1
```

## 7. A4 — `stat` / `lstat` / `fstat` (T1 pass-through)

**bionic/glibc sizes and offsets.** Both are 144 B and field-for-field
identical: `st_dev@0`, `st_ino@8`, `st_nlink@16`, `st_mode@24`, `st_uid@28`,
`st_gid@32`, `__pad0@36`, `st_rdev@40`, `st_size@48`, `st_blksize@56`,
`st_blocks@64`, `st_atim@72`, `st_mtim@88`, `st_ctim@104`, reserved `@120`.
The bionic definition is quoted in §3; the model in §3 prints the same offsets
for both libcs.

**Allocation-site disassembly.** The decisive callsite zero-fills exactly
`0x90` = 144 B before `fstat`, which is a direct compile-time statement of the
bionic `struct stat` size:

```text
=== 1_8rst ALLOC fstat callsite 2 ===
 21efc26:	lea    -0xc0(%rbp),%rbx
 21efc2d:	mov    $0x90,%edx                        ; 144 = sizeof(struct stat)
 21efc32:	mov    %rbx,%rdi
 21efc35:	xor    %esi,%esi
 21efc37:	call   6abfeb0 <memset@plt>
 21efc3c:	mov    %r15d,%edi
 21efc3f:	mov    %rbx,%rsi
 21efc42:	call   6ac0210 <fstat@plt>
```

A second site reserves a 0x90-byte frame and passes its base to `fstat`:

```text
=== 1_8rst ALLOC fstat callsite 3 ===
 282e444:	sub    $0x90,%rsp
 282e456:	lea    -0x90(%rbp),%rsi
 282e45d:	call   6ac0210 <fstat@plt>
```

`stat` and `lstat` use the same 144-byte local at `-0xc0(%rbp)`:

```text
=== 1_8rst ALLOC stat callsite 1 ===
 1fcf22f:	sub    $0xb8,%rsp
 1fcf25a:	lea    -0xc0(%rbp),%rsi
 1fcf261:	call   6ac01c0 <stat@plt>

=== 1_8rst ALLOC lstat callsite 1 ===
 20f7d88:	sub    $0xb8,%rsp
 20f7db3:	lea    -0xc0(%rbp),%rsi
 20f7dba:	call   6ac03f0 <lstat@plt>
```

**Strategy.** T1. glibc writes its 144-byte struct into the caller's 144-byte
buffer and the field offsets match, so no translation is required.

**Diff.** None.

**Post-fix reprobe.** Stub exports present; the callsites are not reached before
the B2 assert, so runtime evidence is deferred to a phase that gets past the
class-loader wall.

```text
=== 1_8rst POST-FIX STUB SYMBOLS ===
0000000000011fa0 T stat
00000000000121e0 T lstat
0000000000012420 T fstat
```

## 8. A5 — `dirent` / `opendir` / `readdir` / `closedir` (T1 pass-through)

**bionic/glibc sizes and offsets.** Both `struct dirent` are 280 B with
`d_ino@0`, `d_off@8`, `d_reclen@16`, `d_type@18`, `d_name@19` (256-byte name).
bionic `dirent.h` defines `d_ino`/`d_off`/`d_reclen`/`d_type`/`d_name` in that
order; the model in §3 prints identical offsets for both.

**Allocation-site disassembly.** `DIR*` is opaque and never dereferenced by
libroblox; the only field access is `d_name` at `+0x13` = 19, which matches both
layouts:

```text
=== 1_8rst ALLOC readdir callsite 1 ===
 20884c0:	mov    0x28(%r12),%rdi
 20884de:	movl   $0x0,(%r14)
 20884e5:	call   6ac01f0 <readdir@plt>
 20884ea:	test   %rax,%rax
 20884ed:	je     ...
 20884ef:	lea    0x13(%r15),%r13                 ; d_name at offset 19
```

`opendir` results are stored as an opaque pointer (`mov %rax,0x28(%rbx)`); no
caller indexes the returned buffer by stride:

```text
=== 1_8rst ALLOC opendir callsite 1 ===
 2088065:	call   6ac01e0 <opendir@plt>
 208806a:	mov    %rax,0x28(%rbx)
 208806e:	test   %rax,%rax
```

**Strategy.** T1. The `dirent` returned by glibc `readdir` has the same layout;
`closedir` must receive the `DIR*` glibc handed back, which it does.

**Diff.** None.

**Post-fix reprobe.** Stub exports present; callsites not reached pre-wall.

```text
=== 1_8rst POST-FIX STUB SYMBOLS ===
00000000000230f0 T opendir
0000000000023320 T readdir
0000000000023550 T closedir
```

## 9. A6 — `fd_set` / `select` (T1 pass-through)

**bionic/glibc sizes.** Both are 128 B: `FD_SETSIZE=1024`, `fd_mask` is
`unsigned long`, `1024/(8*8) * 8 = 128`. bionic `sys/select.h` uses
`fd_mask fds_bits[FD_SETSIZE/NFDBITS]`; the glibc probe prints `fd_set 128`.

**Allocation-site disassembly.** The fortify path passes `0x80` = 128 as the
object size, and a second site zeroes exactly eight 16-byte vectors = 128 B
before `select`:

```text
=== 1_8rst ALLOC select callsite 2 ===
 42f4678:	mov    $0x80,%edx
 42f4680:	mov    %r15,%rsi
 42f4683:	call   6ac0520 <__FD_SET_chk@plt>

=== 1_8rst ALLOC select callsite 3 ===
 4bff7ea:	movaps %xmm0,-0x40(%rbp)
 4bff7ee:	movaps %xmm0,-0x50(%rbp)
 4bff7f2:	movaps %xmm0,-0x60(%rbp)
 4bff7f6:	movaps %xmm0,-0x70(%rbp)
 4bff7fa:	movaps %xmm0,-0x80(%rbp)
 4bff7fe:	movaps %xmm0,-0x90(%rbp)
 4bff805:	movaps %xmm0,-0xa0(%rbp)
 4bff80c:	movaps %xmm0,-0xb0(%rbp)
 4bff813:	mov    $0x80,%edx
 4bff831:	xor    %ecx,%ecx
 4bff833:	lea    -0xd8(%rbp),%r8
 4bff83a:	call   6ac0540 <select@plt>
```

**Strategy.** T1. The three bit arrays and the timeout `timeval` are identical
between libcs.

**Diff.** None.

**Post-fix reprobe.** Stub export present; callsites not reached pre-wall.

```text
=== 1_8rst POST-FIX STUB SYMBOLS ===
00000000000255b0 T select
```

## 10. A7 — `sigset_t` / `sigaction` (T2 translation) and A8 — `jmp_buf` (BLOCKED)

### A7: genuine width mismatch, translated

**bionic/glibc sizes.** bionic LP64 `sigset_t` is one `unsigned long` = 8 B;
glibc is 128 B. bionic LP64 `struct sigaction` is 32 B with `sa_flags@0`,
union handler `@8`, `sa_mask@16` (8 B), `sa_restorer@24`; glibc is 152 B with
`sa_handler@0`, `sa_mask@8` (128 B), `sa_flags@136`, `sa_restorer@144`. The
bionic `__SIGACTION_BODY` is quoted in §3 and the model in §3 prints both.

**Allocation-site disassembly.** The first `sigaction` callsite reads exactly
two 16-byte vectors back from the 32-byte object, then writes `SIG_IGN` at
`+0x8` and clears the low flag byte — proving the bionic field order:

```text
=== 1_8rst ALLOC sigaction callsite 1 ===
 1fdb0f4:	lea    -0x70(%rbp),%rbx
 1fdb0f8:	mov    $0xd,%edi
 1fdb0fd:	xor    %esi,%esi
 1fdb0ff:	mov    %rbx,%rdx
 1fdb102:	call   6ac02a0 <sigaction@plt>
 1fdb107:	movups (%rbx),%xmm0                  ; bytes 0..15
 1fdb10a:	movups 0x10(%rbx),%xmm1              ; bytes 16..31
 1fdb10e:	lea    -0x40(%rbp),%rsi
 1fdb112:	movaps %xmm0,(%rsi)
 1fdb115:	movaps %xmm1,0x10(%rsi)
 1fdb119:	movq   $0x1,0x8(%rsi)                 ; handler = SIG_IGN @ +8
 1fdb121:	andb   $0xfb,(%rsi)                   ; sa_flags @ +0
 1fdb124:	mov    $0xd,%edi
 1fdb129:	xor    %edx,%edx
 1fdb12b:	call   6ac02a0 <sigaction@plt>
```

`sigemptyset` receives a pointer to an 8-byte word; the fortify/stack layout
places it as a single 64-bit object. The `sigempty*` callsites are consistent
with an 8-byte set, and the glibc oracle prints `sigset_t 128`:

```text
=== 1_8rst ALLOC sigemptyset callsite 1 ===
 2be58b0:	push   %rbp
 2be58b1:	mov    %rsp,%rbp
 2be58bb:	sub    $0x160,%rsp
 2be58da:	lea    -0x168(%rbp),%rdi
 2be58e1:	call   6ac11a0 <sigemptyset@plt>
```

**Strategy.** T2. `sigaction` is field-translated between the 32-byte bionic
struct and the 152-byte glibc struct; the 8-byte bionic mask is copied into the
low word of the 128-byte glibc mask and back. `sigemptyset`/`sigfillset`
operate directly on the 8-byte bionic object instead of forwarding (a
forwarded glibc `sigemptyset` would memset 128 B and overrun the caller).
`pthread_sigmask` translates the set in both directions.

**Diff.**

```diff
--- a/src/android_stubs/libc_provider.cpp
+++ b/src/android_stubs/libc_provider.cpp
@@
 int pthread_sigmask(int how, const void* s, void* o) {
+    // bionic LP64 sigset_t is 8 bytes; glibc reads/writes 128. Translate in
+    // both directions so a caller's 8-byte object is never overrun.
     static int (*g)(int, const void*, void*) = (int (*)(int, const void*, void*))resolve_real("pthread_sigmask");
-    return g(how, s, o);
+    unsigned long hs[16] = {0};
+    unsigned long ho[16] = {0};
+    if (s) hs[0] = *(const unsigned long*)s;
+    const int r = g(how, s ? (const void*)hs : 0, o ? (void*)ho : 0);
+    if (r == 0 && o) *(unsigned long*)o = ho[0];
+    return r;
 }
```

```diff
--- a/src/android_stubs/libc_provider_extra.cpp
+++ b/src/android_stubs/libc_provider_extra.cpp
@@
+union sigaction_handler_1_8rst {
+    void (*sa_handler)(int);
+    void (*sa_sigaction)(int, void*, void*);
+};
+
+struct bionic_sigaction_1_8rst {
+    int sa_flags;
+    sigaction_handler_1_8rst handler;
+    unsigned long sa_mask;      // bionic LP64 sigset_t (8 bytes)
+    void (*sa_restorer)(void);
+};
+
+struct host_sigaction_1_8rst {
+    sigaction_handler_1_8rst handler;
+    unsigned long sa_mask[16];  // glibc sigset_t (128 bytes)
+    int sa_flags;
+    int __pad;
+    void (*sa_restorer)(void);
+};
+
+static_assert(sizeof(bionic_sigaction_1_8rst) == 32, "bionic sigaction is 32 bytes");
+static_assert(sizeof(host_sigaction_1_8rst) == 152, "glibc sigaction is 152 bytes");
+
 int sigaction(int sig, const void* act, void* old) {
     static int (*g)(int, const void*, void*) = (int (*)(int, const void*, void*))resolve_real("sigaction");
-    return g(sig, act, old);
+    const bionic_sigaction_1_8rst* b = (const bionic_sigaction_1_8rst*)act;
+    bionic_sigaction_1_8rst* bo = (bionic_sigaction_1_8rst*)old;
+    host_sigaction_1_8rst h;
+    host_sigaction_1_8rst ho;
+    if (b) {
+        h.handler = b->handler;
+        h.sa_flags = b->sa_flags;
+        h.sa_restorer = b->sa_restorer;
+        for (int i = 0; i < 16; ++i) h.sa_mask[i] = 0;
+        h.sa_mask[0] = b->sa_mask;
+    }
+    const int r = g(sig, b ? &h : 0, bo ? &ho : 0);
+    if (r == 0 && bo) {
+        bo->handler = ho.handler;
+        bo->sa_flags = ho.sa_flags;
+        bo->sa_restorer = ho.sa_restorer;
+        bo->sa_mask = ho.sa_mask[0];
+    }
+    return r;
 }
@@
 int sigemptyset(void* set) {
-    static int (*g)(void*) = (int (*)(void*))resolve_real("sigemptyset");
-    return g(set);
+    // bionic LP64 sigset_t is one 8-byte word; glibc's is 128 bytes.
+    if (set) *(unsigned long*)set = 0UL;
+    return 0;
 }
 
 int sigfillset(void* set) {
-    static int (*g)(void*) = (int (*)(void*))resolve_real("sigfillset");
-    return g(set);
+    if (set) *(unsigned long*)set = ~0UL;
+    return 0;
 }
```

**Post-fix reprobe.** The compiled stub contains the translation; the static
asserts fired at build time, and the disassembly shows the 8-byte mask write and
the 32→152 copy. The signal callsites are not reached before the B2 class-loader
assert, so runtime exercise is deferred.

```text
=== 1_8rst POST-FIX STUB SYMBOLS ===
0000000000025670 T sigaction
0000000000025a20 T sigemptyset
0000000000025a30 T sigfillset
000000000000f640 T pthread_sigmask
```

```text
=== 1_8rst STUB DISASM sigemptyset ===
address    bytes                 insn
25a20:	48 85 ff             	test   %rdi,%rdi
25a23:	74 07                	je     25a2c
25a25:	48 c7 07 00 00 00 00 	movq   $0x0,(%rdi)     ; 8-byte clear
25a2c:	31 c0                	xor    %eax,%eax
25a2e:	c3                   	ret

=== 1_8rst STUB DISASM sigaction ===
 25673:	48 89 d3             	mov    %rdx,%rbx
 25676:	48 81 ec 50 01 00 00 	sub    $0x150,%rsp          ; 32 + 152 temporaries
 2569c:	48 8b 56 08          	mov    0x8(%rsi),%rdx       ; bionic handler @+8
 256ba:	8b 16                	mov    (%rsi),%edx          ; bionic sa_flags @+0
 256d9:	48 8b 56 10          	mov    0x10(%rsi),%rdx      ; bionic mask @+16
 256c8:	48 8b 56 18          	mov    0x18(%rsi),%rdx      ; bionic restorer @+24
```

### A8: `jmp_buf` — BLOCKED

**bionic/glibc sizes.** bionic x86_64 `jmp_buf` is `long[11]` = 88 B
(`_JBLEN 11`, quoted in §3); glibc `jmp_buf` is 200 B (`/tmp/c5_sizes`).

**Allocation-site disassembly.** libroblox reserves a local jmp_buf and calls
`setjmp` on it; the buffer is smaller than glibc's and, critically, the second
return from a `longjmp` would land in the stub forwarder's frame, not
libroblox's:

```text
=== 1_8rst ALLOC setjmp callsite 1 ===
 21e988d:	lea    -0xa8(%rbp),%rdi
 21e9894:	call   6ac0700 <setjmp@plt>
 21e9899:	test   %eax,%eax
 21e989b:	jne    21e98bb
```

```text
=== 1_8rst ALLOC setjmp callsite 4 ===
 304c9b9:	mov    %rax,-0xc0(%rbp)
 304c9c9:	mov    %rax,%rdi
 304c9cc:	call   6ac0700 <setjmp@plt>
 304c9d1:	test   %eax,%eax
 304c9d3:	jne    304ce69
```

**Strategy.** **BLOCKED.** A forwarder cannot fix this: `setjmp` must save the
*caller's* context, and translating an 88-byte bionic buffer to a 200-byte glibc
buffer only moves the problem — the return address glibc restores would be in
the stub's frame, and the 88-byte caller storage cannot hold a glibc
`jmp_buf` anyway. This needs a bionic-compatible `setjmp`/`longjmp`
implementation or a libroblox-side hook; it is explicitly out of scope here.

**Diff.** None. `jmp_buf` is not forwarded or translated.

**Post-fix reprobe.** The runtime probe still installs breakpoints on the stub
`setjmp`/`longjmp`, but the process stops at B2 before either family is reached;
no translation is attempted.

```text
=== 1_8rst RT-BP setjmp                 stub+0x128a0  = 0x7fffeeb588a0
=== 1_8rst RT-BP longjmp                stub+0x12ae0  = 0x7fffeeb58ae0
```

## 11. 1.9 KICKOFF

**`1.9 KICKOFF`** — 1.8rst confirms the next wall is the JNI class-loader
HardAssert (**B2**), not a libc/ABI defect: `host_native_FindClass` returns
`nullptr` for every Roblox Java class, so libroblox cannot obtain a class loader
and `RBXCRASH: HardAssert` fires inside `JNI_OnLoad`. Phase 1.9 should
therefore implement an Android Java/class-provider capability for the JNI shim —
either a minimal ART-like `FindClass`/`GetMethodID`/`GetStaticMethodID` path
backed by the APK's classes (dex/oat or a generated class table) or a synthetic
class-loader object plus the small set of Roblox interfaces the startup path
probes — and make `FindClass` return a real class token instead of null. This
must be a capability, not a per-class hardcode: the probe saw 13 `FindClass`
calls covering engine, locale, user, logging, Djinni, reporter, FMOD, and
MediaCodec classes, so 1.9 needs a general loader plus a documented fallback for
classes the APK genuinely does not ship. The `jmp_buf` BLOCKED item (§10) also
moves to 1.9 as a bionic-compatible `setjmp`/`longjmp` implementation, and the
C5 runtime reprobe of the T1/T2 paths (mutex/cond/attr/stat/dirent/select/
sigset/sigaction) resumes once startup passes the class-loader gate. Do not
re-open C1–C4, the 1.8q `FILE*` work, or the 2b offset signatures here.

## 12. Track B — the `int3` is B2

The assert probe breaks on the JNI `FindClass` shim, logs every class name,
then stops on the deliberate `int3`. The shim is a two-instruction null return:

```text
=== 1_8rst FINDCLASS-SHIM = 0x402e60
=== 1_8rst FINDCLASS-DISASM ===
   0x402e60 <_ZN2ls12_GLOBAL__N_1L21host_native_FindClassEP7JNIEnv_PKc>:	xor    %eax,%eax
   0x402e62 <_ZN2ls12_GLOBAL__N_1L21host_native_FindClassEP7JNIEnv_PKc+2>:	ret
```

The probe records 13 class requests, including the one named in the crash
message:

```text
=== 1_8rst FINDCLASS #1 0x7fffef02a312:	"com/roblox/engine/jni/locale/NativeLocaleJavaInterface"
=== 1_8rst FINDCLASS #2 0x7fffef04706c:	"com/roblox/engine/jni/user/NativeUserJavaInterface"
=== 1_8rst FINDCLASS #3 0x7fffef100396:	"com/roblox/universalapp/logging/LoggingProtocol"
=== 1_8rst FINDCLASS #4 0x7fffeefa0f13:	"com/roblox/engine/jni/NativeGLJavaInterface"
=== 1_8rst FINDCLASS #5 0x7fffeef0fc67:	"com/snapchat/djinni/NativeObjectManager"
=== 1_8rst FINDCLASS #6 0x7fffef06df5c:	"java/lang/ClassLoader"
=== 1_8rst FINDCLASS #7 0x7fffef017e6a:	"com/roblox/engine/jni/reporter/SessionReporterJavaInterface"
=== 1_8rst FINDCLASS #11 0x7fffeef10401:	"org/fmod/AudioDevice"
=== 1_8rst FINDCLASS #12 0x7fffeee09d8d:	"com/roblox/engine/jni/video/MediaCodecInfoUtils"
=== 1_8rst FINDCLASS #13 0x7fffeefa0f13:	"com/roblox/engine/jni/NativeGLJavaInterface"
RBXCRASH: HardAssert (Failed to get a class loader from Java class com/roblox/engine/jni/NativeGLJavaInterface, because the class itself cannot be found.)
```

The stop is a `SIGTRAP` on an `int3` byte, not a libc fault:

```text
=== 1_8rst RIP = 0x7ffff55fbeb5 RIP-BASE = 0x6a53eb5 RIP-GLIBC = 0xfffffffffdc5beb5
=== 1_8rst int3 byte at RIP-1 ===
0x7ffff55fbeb4:	0xcc
=== 1_8rst x/10i RIP-10 ===
   0x7ffff55fbeb4:	int3
=> 0x7ffff55fbeb5:	mov    %eax,%eax
   0x7ffff55fbeb7:	call   0x7ffff5667830 <abort@plt>
=== 1_8rst STOP-SIGNAL = 5
=== 1_8rst STOP-BYTE-RIP-1 = 0xcc
=== 1_8rst CLASS = B2
=== 1_8rst CLASS-REASON = JNI FindClass shim returns null (no ART/APK class loader); libroblox HardAsserts before any libc struct consumer is reached
```

**Classification: B2.** The assertion names a missing Android Java/class-loader
capability (`java/lang/ClassLoader` plus the Roblox app classes). It is not a
libc/thread/stdio condition produced by the stub, and no C5 struct consumer is
reached before the trap. `jmp_buf` remains a separate BLOCKED item, not this
wall.

## 13. Track C — not fired

Track C was conditional on **B1** (a small stub bug at the assert site). The
evidence in §12 is **B2**: `FindClass` returns null because there is no ART/APK
class provider, not because a stub forwarder mis-handled an argument. Therefore
Track C does not fire and no code was changed in the JNI shim. Implementing the
class provider is 1.9 work (§11), not a 1.8rst fix.

## 14. Post-fix runtime/wall reprobe

Both probes run against the fix commit `a6ea6ae` and the rebuilt stub; neither
introduces a new wall. The runtime probe first shows the stub entry points it
instruments, then the same B2 stop:

```text
=== 1_8rst RT-BP pthread_mutex_lock     stub+0xd160   = 0x7fffeeb53160
=== 1_8rst RT-BP sigaction              stub+0x25670  = 0x7fffeeb6b670
=== 1_8rst RT-BP stat                   stub+0x11fa0  = 0x7fffeeb57fa0
=== 1_8rst RT-BP select                 stub+0x255b0  = 0x7fffeeb6b5b0
=== 1_8rst RT-RIP = 0x7ffff55fbeb5 RIP-BASE = 0x6a53eb5
=== 1_8rst RT-SIGNAL = 5
=== 1_8rst RT-NEXT-WALL = B2-HARDASSERT
```

```text
=== 1_8rst WALL-RIP = 0x7ffff55fbeb5 RIP-BASE = 0x6a53eb5
=== 1_8rst WALL-SIGNAL = 5
=== 1_8rst WALL-STOP-BYTE-RIP-1 = 0xcc
=== 1_8rst WALL = B2-HARDASSERT
```

Track A did not move the wall: it is the same `int3` at `$b + 0x6a53eb4`
(`RIP = +0x6a53eb5` after the trap) with a `0xcc` byte at `RIP-1`.

## 15. Build and tests inside `rbx-dev`

Clean build and full test run at the fix commit:

```text
[ 97%] Linking CXX shared library ../../android_stubs/libc.so
[ 97%] Built target provider_libc
[100%] Linking CXX executable dump_offsets
[100%] Built target dump_offsets
```

```text
Test project /var/home/xvolfic/roblox-android-executor/build
    Start 1: extract_recon_selftest
1/6 Test #1: extract_recon_selftest ...........   Passed    0.17 sec
    Start 2: launcher_smoke_test
2/6 Test #2: launcher_smoke_test ..............   Passed    0.93 sec
    Start 3: offset_dumper_smoke_test
3/6 Test #3: offset_dumper_smoke_test .........   Passed    0.31 sec
    Start 4: gles_stub_test
4/6 Test #4: gles_stub_test ...................   Passed    0.16 sec
    Start 5: unpack_relocs_test
5/6 Test #5: unpack_relocs_test ...............   Passed    5.83 sec
    Start 6: flags_check
6/6 Test #6: flags_check ......................   Passed    0.24 sec

100% tests passed out of 6

Total Test time (real) =   7.65 sec
```

This is the saved rerun in `recon/logs/ctest_1_8rst.log`; the earlier
`--clean-first` run reported the same `100% tests passed out of 6`.

## 16. Verifier rerun (must be completed by the verifier)

- [ ] `git rev-parse HEAD` is the evidence commit containing this document, and
      `git status` is clean. The source fix it records is `a6ea6ae`.
- [ ] `sha256sum build/src/rbx_launcher` is
      `2e20e1ea20d1d3b08be090eccb20428d52d812118449cae3d5f41c60c148f52e`.
- [ ] `sha256sum build/android_stubs/libc.so` is
      `f05136b0151dcc7e74894dbc78aea552d47e0868a5f93d5128afc0287349a7d9`.
- [ ] `ctest --output-on-failure` prints `100% tests passed out of 6`.
- [ ] `probe_1_8rst_assert.gdb` reproduces `CLASS = B2` and the 13 `FindClass`
      calls.
- [ ] `probe_1_8rst_runtime.gdb` reproduces `RT-NEXT-WALL = B2-HARDASSERT`.
- [ ] `probe_1_8rst_wall.gdb` reproduces `WALL = B2-HARDASSERT` with
      `RIP-BASE = 0x6a53eb5` and `RIP-1 = 0xcc`.
- [ ] §11 `1.9 KICKOFF` is acknowledged as the next phase; 1.9 is not started.

The builder leaves this section unchecked and does not stamp PASSED.

## 17. Artifacts

| Artifact | Purpose |
|----------|---------|
| `src/android_stubs/libc_provider.cpp` | `pthread_sigmask` 8↔128-byte set translation |
| `src/android_stubs/libc_provider_extra.cpp` | `sigaction` 32↔152-byte translation; 8-byte `sigemptyset`/`sigfillset` |
| `recon/logs/probe_1_8rst_assert.gdb` / `.log` | Track B class-loader probe (B2) |
| `recon/logs/probe_1_8rst_runtime.gdb` / `.log` | stub entry-point hits + wall classification |
| `recon/logs/probe_1_8rst_wall.gdb` / `.log` | register/byte-level wall reproduction |
| `recon/logs/alloc_1_8rst.txt` | allocation-site disassembly for all 8 families |
| `recon/logs/layout_1_8rst.txt` | glibc/bionic model sizes and offsets |
| `recon/logs/preflight_1_8rst.txt` | import scan for the 8 families |
| `recon/logs/stub_disasm_1_8rst.txt` | post-fix stub symbols and translation disassembly |
| `recon/logs/build_1_8rst.log` / `ctest_1_8rst.log` | clean build and 6/6 tests |

## 18. Phase disposition

- **Track A:** COMPLETE/PARTIAL. Seven families are settled with machine
  evidence: A1–A6 are T1 pass-throughs and A7 is a T2 translation. A8
  (`jmp_buf`) is **BLOCKED** and explicitly not forwarded. A1/A2 carry one
  documented residual risk (bionic static recursive/errorcheck mutex
  initializers encode kind bits differently); dynamic initialisation and all
  observed startup paths are T1-verified, and the risk is not reached before
  the B2 wall.
- **Track B:** COMPLETE. The `int3` is **B2** (missing Android Java/class-loader
  capability), supported by the null `FindClass` shim, 13 class requests, the
  `RBXCRASH` message, and the `0xcc`/`SIGTRAP` register dump.
- **Track C:** NOT FIRED (B2, not B1).
- **Track D:** FIRED. §11 contains the `1.9 KICKOFF` paragraph; 1.9 was not
  implemented.
- **§15:** PASS — `100% tests passed out of 6`.
- **§16:** LEFT UNCHECKED for the verifier.
- **Phase result:** Track A complete-or-partial, Track B complete, §15 passes,
  and §16 reproduces at least Track B's classification. The builder does **not**
  stamp PASSED.

