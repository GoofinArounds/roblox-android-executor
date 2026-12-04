# Phase 1.8p Gate: SIGSEGV in glibc `fflush+167`

**Classification: `H1-CONFIRMED`.** The stub's `fflush(FILE*)` forwarded a
bionic `__sF[]` `FILE*` (`&__sF[1]`, i.e. `__sF + 0x98`) verbatim to glibc's
`fflush`. glibc interpreted that pointer as a `_IO_FILE*`, read its `_lock`
field at `+0x88` (zero in the stub's zero-filled bionic storage), and faulted
at `fflush+167` on `mov 0x8(%rdi),%rax` with `rdi = 0`.

This document is written by the builder. The builder's post-fix probe is in
§8.5; the verifier must rerun `recon/logs/probe_1_8p.gdb` and paste its own
output. This document does **not** stamp PASSED.

---

## 1. Pre-run provenance

```text
$ git rev-parse HEAD
04734cf5c41e7cc0afba1455ddeab1678487e0f3

$ git rev-parse 8ddfeca
8ddfecaec2caec202b1ac410d8516e8bc75b30e3

$ sha256sum build/src/rbx_launcher
2e20e1ea20d1d3b08be090eccb20428d52d812118449cae3d5f41c60c148f52e  build/src/rbx_launcher

$ sha256sum recon/tmp/lib/x86_64/libroblox.so recon/tmp/lib/x86_64/libroblox.unpacked.so
ca6822c705888047e066bb9cfbb883cf316cc75a324680aff0cbd2b554771ab4  recon/tmp/lib/x86_64/libroblox.so
8711043e42fcd1380d681fecd3719488f9164aaece18b82f78460dc8cdc07a9b  recon/tmp/lib/x86_64/libroblox.unpacked.so
```

Manifest values (`versions/ca6822c705888047e066bb9cfbb883cf316cc75a324680aff0cbd2b554771ab4.json`):

```text
manifest_version_name = 2.748.1527
libroblox_sha256     = ca6822c705888047e066bb9cfbb883cf316cc75a324680aff0cbd2b554771ab4
repack_byte_identical = true
derived.sha256       = 8711043e42fcd1380d681fecd3719488f9164aaece18b82f78460dc8cdc07a9b
```

The pre-fix probe log was captured against the unmodified
`src/android_stubs/libc_provider.cpp` at git `04734cf` (the same tree that
produced `build/src/rbx_launcher` above). The fix and the post-fix probe were
produced after that capture.

---

## 2. Probe design: full script and full pre-fix log

`recon/logs/probe_1_8p.gdb` catches the load of `libroblox.unpacked.so`,
computes `$b` from the exported anchor (`0x1b121f0`), and prints
`=== 1_8p BASE` **before** `continue`. It then resolves the stub and glibc
load bases from `info sharedlibrary`, places pre-call hooks on the stub's and
glibc's `fflush`, and at SIGSEGV dumps registers, the faulting instruction,
and a 15-frame backtrace. The hit counter is capped at 10.

Full script (`recon/logs/probe_1_8p.gdb`):

```gdb
shell echo "=== 1_8p HEAD $(git rev-parse HEAD) LAUNCHER $(sha256sum build/src/rbx_launcher | cut -d' ' -f1)"

set pagination off
set confirm off
set width 0
set debuginfod enabled off
set breakpoint pending on
set env LD_LIBRARY_PATH=build/android_stubs
handle SIGSEGV stop print nopass
handle SIGABRT stop print nopass

# Catch the load of the published library, then compute $b from the exported
# anchor (file vaddr 0x1b121f0). $b is printed BEFORE continue.
catch load libroblox.unpacked
run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so

set $b = (unsigned long)&Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent - 0x1b121f0
printf "=== 1_8p BASE = 0x%lx\n", $b

# Resolve stub/glibc load bases from the loader (do not assume ASLR layout).
# The prompt's suggested `fflush - 0xd7527` uses the crash offset; the symbol
# is at glibc vaddr 0xd7480, so the true base is cross-checked from
# info sharedlibrary and from `fflush - 0xd7480`.
python
import gdb

out = gdb.execute("info sharedlibrary", to_string=True)
stub = glibc = None
for line in out.splitlines():
    t = line.rstrip()
    if t.endswith("build/android_stubs/libc.so"):
        stub = int(t.split()[0], 16)
    elif t.endswith("/usr/lib64/libc.so.6"):
        glibc = int(t.split()[0], 16)
print("=== 1_8p SOLIB stub_base=0x%x glibc_base=0x%x" % (stub, glibc))
gdb.execute("set $stub_base = 0x%x" % stub)
gdb.execute("set $glibc_base = 0x%x" % glibc)

hits = {"n": 0}

class FflushBP(gdb.Breakpoint):
    def __init__(self, addr, tag):
        super().__init__("*0x%x" % addr, gdb.BP_BREAKPOINT, internal=True)
        self.tag = tag

    def stop(self):
        if hits["n"] >= 10:
            return False
        hits["n"] += 1
        rdi = int(gdb.parse_and_eval("$rdi")) & 0xffffffffffffffff
        bt0 = int(gdb.parse_and_eval("*(unsigned long*)$rsp")) & 0xffffffffffffffff
        print("=== 1_8p FFLUSH-ENTRY #%d rdi=0x%lx bt0=0x%lx tag=%s"
              % (hits["n"], rdi, bt0, self.tag))
        if hits["n"] <= 3:
            gdb.execute("bt 5")
            try:
                gdb.execute("x/s 0x%x" % rdi)
            except gdb.error:
                pass
            gdb.execute("x/4gx 0x%x" % rdi)
        return False

FflushBP(stub + 0xd4f0, "stub")
FflushBP(glibc + 0xd7480, "glibc")
end

continue

printf "=== 1_8p AT-STOP ===\n"
printf "=== 1_8p RIP = 0x%lx RIP-BASE = 0x%lx RIP-GLIBC = 0x%lx\n", $rip, $rip - $b, $rip - $glibc_base
printf "=== 1_8p rdi=0x%lx rsi=0x%lx rax=0x%lx rbx=0x%lx r12=0x%lx r13=0x%lx r14=0x%lx r15=0x%lx\n", $rdi, $rsi, $rax, $rbx, $r12, $r13, $r14, $r15
printf "=== 1_8p stub_base=0x%lx glibc_base=0x%lx\n", $stub_base, $glibc_base
printf "=== 1_8p x/12i rip-24 ===\n"
x/12i $rip - 24
printf "=== 1_8p REGS ===\n"
info registers
printf "=== 1_8p BT ===\n"
bt 15
```

Full pre-fix log (`recon/logs/probe_1_8p.log`):

```text

This GDB supports auto-downloading debuginfo from the following URLs:
  <ima:enforcing>
  <https://debuginfod.fedoraproject.org/>
  <ima:ignore>
Enable debuginfod for this session? (y or [n]) [answered N; input not from terminal]
Debuginfod has been disabled.
To make this setting permanent, add 'set debuginfod enabled off' to .gdbinit.
=== 1_8p HEAD 04734cf5c41e7cc0afba1455ddeab1678487e0f3 LAUNCHER 2e20e1ea20d1d3b08be090eccb20428d52d812118449cae3d5f41c60c148f52e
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
dl_open_worker_begin (a=0x7fffffffd120) at dl-open.c:733
warning: 733	dl-open.c: No such file or directory
=== 1_8p BASE = 0x7fffeeba8000
=== 1_8p SOLIB stub_base=0x7fffeeb60000 glibc_base=0x7ffff79a0000
[liblog] W JNIMain: Failed to find LoggingProtocol class, process timestamps will be inaccurate. Check proguard config.
[liblog] W JNIMain: DeviceStaticParams is null.
[liblog] E rbx.jni: cant find class com/roblox/engine/jni/video/MediaCodecInfoUtils
=== 1_8p FFLUSH-ENTRY #1 rdi=0x7fffeeb79f58 bt0=0x7ffff17d39d8 tag=stub
#0  0x00007fffeeb6d4f0 in fflush () from build/android_stubs/libc.so
#1  0x00007ffff17d39d8 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#2  0x00007ffff17cdf71 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#3  0x00007ffff17cf114 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#4  0x00007ffff0bdb738 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
0x7fffeeb79f58 <__sF+152>:	""
0x7fffeeb79f58 <__sF+152>:	0x0000000000000000	0x0000000000000000
0x7fffeeb79f68 <__sF+168>:	0x0000000000000000	0x0000000000000000
=== 1_8p FFLUSH-ENTRY #2 rdi=0x7fffeeb79f58 bt0=0x7ffff17d39d8 tag=glibc
#0  0x00007ffff7a77480 in fflush () from /usr/lib64/libc.so.6
#1  0x00007ffff17d39d8 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#2  0x00007ffff17cdf71 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#3  0x00007ffff17cf114 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#4  0x00007ffff0bdb738 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
0x7fffeeb79f58 <__sF+152>:	""
0x7fffeeb79f58 <__sF+152>:	0x0000000000000000	0x0000000000000000
0x7fffeeb79f68 <__sF+168>:	0x0000000000000000	0x0000000000000000

Program received signal SIGSEGV, Segmentation fault.
0x00007ffff7a77527 in fflush () from /usr/lib64/libc.so.6
=== 1_8p AT-STOP ===
=== 1_8p RIP = 0x7ffff7a77527 RIP-BASE = 0x8ecf527 RIP-GLIBC = 0xd7527
=== 1_8p rdi=0x0 rsi=0x0 rax=0x7ffff7b9c0a0 rbx=0x7fffeeb79f58 r12=0x7fffffffd210 r13=0x3 r14=0x0 r15=0x7fffffffd208
=== 1_8p stub_base=0x7fffeeb60000 glibc_base=0x7ffff79a0000
=== 1_8p x/12i rip-24 ===
   0x7ffff7a7750f <fflush+143>:	add    %cl,-0x75(%rax)
   0x7ffff7a77512 <fflush+146>:	mov    $0x88,%edi
   0x7ffff7a77517 <fflush+151>:	cmpb   $0x0,0x124b82(%rip)        # 0x7ffff7b9c0a0 <__libc_single_threaded_internal>
   0x7ffff7a7751e <fflush+158>:	mov    %fs:0x10,%rdx
=> 0x7ffff7a77527 <fflush+167>:	mov    0x8(%rdi),%rax
   0x7ffff7a7752b <fflush+171>:	je     0x7ffff7a77532 <fflush+178>
   0x7ffff7a7752d <fflush+173>:	test   %rax,%rax
   0x7ffff7a77530 <fflush+176>:	je     0x7ffff7a775a8 <fflush+296>
   0x7ffff7a77532 <fflush+178>:	cmp    %rax,%rdx
   0x7ffff7a77535 <fflush+181>:	je     0x7ffff7a775c0 <fflush+320>
   0x7ffff7a7753b <fflush+187>:	xor    %eax,%eax
   0x7ffff7a7753d <fflush+189>:	mov    $0x1,%ecx
=== 1_8p REGS ===
rax            0x7ffff7b9c0a0      140737349533856
rbx            0x7fffeeb79f58      140737198399320
rcx            0x7fffffffd0e0      140737488343264
rdx            0x7ffff799b780      140737347434368
rsi            0x0                 0
rdi            0x0                 0
rbp            0x7fffffffd1f0      0x7fffffffd1f0
rsp            0x7fffffffd1d0      0x7fffffffd1d0
r8             0x0                 0
r9             0x0                 0
r10            0x7ffff7f9b0f0      140737353724144
r11            0x0                 0
r12            0x7fffffffd210      140737488343568
r13            0x3                 3
r14            0x0                 0
r15            0x7fffffffd208      140737488343560
rip            0x7ffff7a77527      0x7ffff7a77527 <fflush+167>
eflags         0x10202             [ IF RF ]
cs             0x33                51
ss             0x2b                43
ds             0x0                 0
es             0x0                 0
fs             0x0                 0
gs             0x0                 0
fs_base        0x7ffff799b780      140737347434368
gs_base        0x0                 0
=== 1_8p BT ===
#0  0x00007ffff7a77527 in fflush () from /usr/lib64/libc.so.6
#1  0x00007ffff17d39d8 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#2  0x00007ffff17cdf71 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#3  0x00007ffff17cf114 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#4  0x00007ffff0bdb738 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#5  0x00007ffff55fbd92 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#6  0x00007ffff55fbcca in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#7  0x00007ffff0b61f8f in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#8  0x00007ffff0b508ac in JNI_OnLoad () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#9  0x000000000040245a in main ()
```

---

## 3. BASE and runtime-to-file-vaddr reconciliation

The base line and the module bases printed by the probe:

```text
=== 1_8p BASE = 0x7fffeeba8000
=== 1_8p SOLIB stub_base=0x7fffeeb60000 glibc_base=0x7ffff79a0000
```

The crash line and the arithmetic values printed by the probe:

```text
=== 1_8p RIP = 0x7ffff7a77527 RIP-BASE = 0x8ecf527 RIP-GLIBC = 0xd7527
```

`RIP - glibc_base = 0x7ffff7a77527 - 0x7ffff79a0000 = 0xd7527`.
`nm -D /lib64/libc.so.6` puts `fflush` at `0xd7480`, so
`0xd7527 - 0xd7480 = 0xa7 = 167`; the fault is exactly `fflush+167`.
`RIP-BASE = 0x8ecf527` is only the difference from the libroblox base; the
fault is **not** in libroblox.

Reconciliation table:

| Runtime address | Module | File vaddr / meaning |
|---|---|---|
| `0x7ffff7a77527` | glibc | `0x7ffff7a77527 - 0x7ffff79a0000 = 0xd7527` (`fflush+167`) |
| `0x7ffff7a77480` | glibc | `0x7ffff7a77480 - 0x7ffff79a0000 = 0xd7480` (`fflush` entry) |
| `0x7fffeeb6d4f0` | stub `libc.so` | `0x7fffeeb6d4f0 - 0x7fffeeb60000 = 0xd4f0` (stub `fflush`) |
| `0x7fffeeb79f58` | stub `libc.so` | `0x7fffeeb79f58 - 0x7fffeeb60000 = 0x19f58` = `__sF + 0x98` |
| `0x7fffeeb79ec0` | stub `libc.so` | `0x7fffeeb79ec0 - 0x7fffeeb60000 = 0x19ec0` (`__sF`) |
| `0x7ffff17d39d8` | libroblox | `0x7ffff17d39d8 - 0x7fffeeba8000 = 0x2c2b9d8` (caller return address) |
| `0x7ffff799b780` | glibc TCB | equals `fs_base`; a sane thread pointer, not the fault |

`0x7fffeeb79f58` is the load-bearing value: it is `__sF + 0x98`, the bionic
`stdout` object, and it is the `rdi` at both the stub entry and the glibc entry.

---

## 4. Crash-site objdump

The `x/12i $rip - 24` block from the log (the first lines are decoded from a
mid-instruction start address; the aligned `objdump` below is authoritative):

```text
=== 1_8p x/12i rip-24 ===
   0x7ffff7a7750f <fflush+143>:	add    %cl,-0x75(%rax)
   0x7ffff7a77512 <fflush+146>:	mov    $0x88,%edi
   0x7ffff7a77517 <fflush+151>:	cmpb   $0x0,0x124b82(%rip)        # 0x7ffff7b9c0a0 <__libc_single_threaded_internal>
   0x7ffff7a7751e <fflush+158>:	mov    %fs:0x10,%rdx
=> 0x7ffff7a77527 <fflush+167>:	mov    0x8(%rdi),%rax
   0x7ffff7a7752b <fflush+171>:	je     0x7ffff7a77532 <fflush+178>
   0x7ffff7a7752d <fflush+173>:	test   %rax,%rax
   0x7ffff7a77530 <fflush+176>:	je     0x7ffff7a775a8 <fflush+296>
   0x7ffff7a77532 <fflush+178>:	cmp    %rax,%rdx
   0x7ffff7a77535 <fflush+181>:	je     0x7ffff7a775c0 <fflush+320>
   0x7ffff7a7753b <fflush+187>:	xor    %eax,%eax
   0x7ffff7a7753d <fflush+189>:	mov    $0x1,%ecx
```

`objdump -d /lib64/libc.so.6 --start-address=0xd7480 --stop-address=0xd7530`
(using the printed vaddr `0xd7527`) shows the real instruction boundaries:

```text
=== 1_8p glibc fflush objdump 0xd7480..0xd7530
$ objdump -d /lib64/libc.so.6 --start-address=0xd7480 --stop-address=0xd7530

/lib64/libc.so.6:     file format elf64-x86-64


Disassembly of section .text:

00000000000d7480 <_IO_fflush>:
   d7480:	f3 0f 1e fa          	endbr64
   d7484:	48 85 ff             	test   %rdi,%rdi
   d7487:	0f 84 43 01 00 00    	je     d75d0 <_IO_fflush+0x150>
   d748d:	55                   	push   %rbp
   d748e:	48 89 e5             	mov    %rsp,%rbp
   d7491:	41 56                	push   %r14
   d7493:	53                   	push   %rbx
   d7494:	48 89 fb             	mov    %rdi,%rbx
   d7497:	48 83 ec 10          	sub    $0x10,%rsp
   d749b:	f6 47 01 80          	testb  $0x80,0x1(%rdi)
   d749f:	74 6f                	je     d7510 <_IO_fflush+0x90>
   d74a1:	48 8b 83 d8 00 00 00 	mov    0xd8(%rbx),%rax
   d74a8:	48 8d 0d 11 ba 11 00 	lea    0x11ba11(%rip),%rcx        # 1f2ec0 <__io_vtables>
   d74af:	48 89 c2             	mov    %rax,%rdx
   d74b2:	48 29 ca             	sub    %rcx,%rdx
   d74b5:	48 81 fa 2f 09 00 00 	cmp    $0x92f,%rdx
   d74bc:	0f 87 16 01 00 00    	ja     d75d8 <_IO_fflush+0x158>
   d74c2:	48 89 df             	mov    %rbx,%rdi
   d74c5:	ff 50 60             	call   *0x60(%rax)
   d74c8:	f7 d8                	neg    %eax
   d74ca:	19 d2                	sbb    %edx,%edx
   d74cc:	f6 43 01 80          	testb  $0x80,0x1(%rbx)
   d74d0:	75 2c                	jne    d74fe <_IO_fflush+0x7e>
   d74d2:	48 8b 8b 88 00 00 00 	mov    0x88(%rbx),%rcx
   d74d9:	80 3d c0 4b 12 00 00 	cmpb   $0x0,0x124bc0(%rip)        # 1fc0a0 <__libc_single_threaded>
   d74e0:	8b 41 04             	mov    0x4(%rcx),%eax
   d74e3:	74 7b                	je     d7560 <_IO_fflush+0xe0>
   d74e5:	85 c0                	test   %eax,%eax
   d74e7:	75 7b                	jne    d7564 <_IO_fflush+0xe4>
   d74e9:	48 c7 41 08 00 00 00 	movq   $0x0,0x8(%rcx)
   d74f0:	00 
   d74f1:	48 8b 83 88 00 00 00 	mov    0x88(%rbx),%rax
   d74f8:	c7 00 00 00 00 00    	movl   $0x0,(%rax)
   d74fe:	48 83 c4 10          	add    $0x10,%rsp
   d7502:	89 d0                	mov    %edx,%eax
   d7504:	5b                   	pop    %rbx
   d7505:	41 5e                	pop    %r14
   d7507:	5d                   	pop    %rbp
   d7508:	c3                   	ret
   d7509:	0f 1f 80 00 00 00 00 	nopl   0x0(%rax)
   d7510:	48 8b bf 88 00 00 00 	mov    0x88(%rdi),%rdi
   d7517:	80 3d 82 4b 12 00 00 	cmpb   $0x0,0x124b82(%rip)        # 1fc0a0 <__libc_single_threaded>
   d751e:	64 48 8b 14 25 10 00 	mov    %fs:0x10,%rdx
   d7525:	00 00 
   d7527:	48 8b 47 08          	mov    0x8(%rdi),%rax
   d752b:	74 05                	je     d7532 <_IO_fflush+0xb2>
   d752d:	48 85 c0             	test   %rax,%rax
```

The chain is:

1. Entry `rdi = 0x7fffeeb79f58` (`__sF + 0x98`), saved to `rbx` at `d7494`.
2. `d749b: testb $0x80,0x1(%rdi)` reads `__sF+0x99 = 0`, so it branches to
   `d7510`.
3. `d7510: mov 0x88(%rdi),%rdi` reads the glibc `_IO_FILE._lock` slot at
   `__sF + 0x98 + 0x88 = __sF + 0x120`, which is zero in the stub's bionic
   storage, so `rdi = 0`.
4. `d7527: mov 0x8(%rdi),%rax` then dereferences `0x8(0)` and faults.

The register dump from the log confirms the values at the fault:

```text
=== 1_8p rdi=0x0 rsi=0x0 rax=0x7ffff7b9c0a0 rbx=0x7fffeeb79f58 r12=0x7fffffffd210 r13=0x3 r14=0x0 r15=0x7fffffffd208
```

`rbx = 0x7fffeeb79f58` is the untouched bionic `stdout` pointer; `rdi = 0` is
the zero `_lock` value that glibc loaded from it.

---

## 5. Stub source, bionic `__sF` layout, and glibc `FILE` mismatch

The stub's stdio storage is defined in `src/android_stubs/libc_provider_extra.cpp`:

```cpp
// ABI-RISK: opaque bionic FILE storage backing stdin/stdout/stderr.
unsigned char __sF[3 * 256];
void* stdin = (void*)&__sF[0];
void* stdout = (void*)&__sF[256];
void* stderr = (void*)&__sF[512];
```

The stub's exported symbols and relocations:

```text
=== 1_8p stub nm stdio
$ nm -D build/android_stubs/libc.so | grep -E 'fflush|stdout|stderr|stdin|__sF'
0000000000019ec0 B __sF@@LIBC
000000000000d4f0 T fflush@@LIBC
0000000000019060 D stderr@@LIBC
0000000000019070 D stdin@@LIBC
0000000000019068 D stdout@@LIBC

=== 1_8p stub readelf relocs stdio
$ readelf -rW build/android_stubs/libc.so | grep -E '19060|19068|19070'
0000000000019060  0000014900000001 R_X86_64_64            0000000000019ec0 __sF@@LIBC + 200
0000000000019068  0000014900000001 R_X86_64_64            0000000000019ec0 __sF@@LIBC + 100
0000000000019070  0000014900000001 R_X86_64_64            0000000000019ec0 __sF@@LIBC + 0
```

`readelf` prints the addends in hex: `stdout = __sF + 0x100`,
`stderr = __sF + 0x200`, `stdin = __sF + 0`. Those are the stub's own
256-byte-stride objects.

libroblox does **not** use the stub's `stdout` variable for this call. It
computes bionic's standard-stream addresses directly from the imported `__sF`
GOT slot (`readelf -rW` shows `__sF@LIBC` as a `GLOB_DAT` relocation at
`0x6ff6460`). The initialization code proves the LP64 bionic stride is `0x98`:

```text
=== 1_8p libroblox __sF stride 0x98/0x130
$ objdump -d recon/tmp/lib/x86_64/libroblox.unpacked.so --start-address=0x2c2b019 --stop-address=0x2c2b026
 2c2b019:	be 98 00 00 00       	mov    $0x98,%esi
 2c2b01e:	48 03 35 3b b4 3c 04 	add    0x43cb43b(%rip),%rsi        # 6ff6460 <strncat@plt+0x534d00>

=== 1_8p libroblox __sF stride 0x130
$ objdump -d recon/tmp/lib/x86_64/libroblox.unpacked.so --start-address=0x2c2b08b --stop-address=0x2c2b097
 2c2b08b:	be 30 01 00 00       	mov    $0x130,%esi
 2c2b090:	48 03 35 c9 b3 3c 04 	add    0x43cb3c9(%rip),%rsi        # 6ff6460 <strncat@plt+0x534d00>
```

So libroblox's `stdout` is `__sF + 0x98` and its `stderr` is `__sF + 0x130`
(`0x130 = 2 * 0x98`), which is exactly the `rdi = __sF + 0x98` seen at the
stub entry. glibc's `_IO_FILE` instead stores `_lock` at `+0x88`; the bionic
object at `__sF + 0x98` has zeros there, so glibc reads `rdi = 0` and faults.

The pre-fix stub forwarder (from `git show HEAD:src/android_stubs/libc_provider.cpp`)
was a blind pass-through:

```cpp
int fflush(FILE* f) { static int (*g)(FILE*) = (int (*)(FILE*))dlsym(RTLD_DEFAULT, "fflush"); return g(f); }
```

It forwarded the bionic `FILE*` without translation, which is the defect.

---

## 6. Pre-call `FFLUSH-ENTRY` marker series

The pre-fix marker series from the log:

```text
=== 1_8p FFLUSH-ENTRY #1 rdi=0x7fffeeb79f58 bt0=0x7ffff17d39d8 tag=stub
#0  0x00007fffeeb6d4f0 in fflush () from build/android_stubs/libc.so
#1  0x00007ffff17d39d8 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#2  0x00007ffff17cdf71 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#3  0x00007ffff17cf114 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#4  0x00007ffff0bdb738 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
0x7fffeeb79f58 <__sF+152>:	""
0x7fffeeb79f58 <__sF+152>:	0x0000000000000000	0x0000000000000000
0x7fffeeb79f68 <__sF+168>:	0x0000000000000000	0x0000000000000000
=== 1_8p FFLUSH-ENTRY #2 rdi=0x7fffeeb79f58 bt0=0x7ffff17d39d8 tag=glibc
#0  0x00007ffff7a77480 in fflush () from /usr/lib64/libc.so.6
#1  0x00007ffff17d39d8 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#2  0x00007ffff17cdf71 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#3  0x00007ffff17cf114 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#4  0x00007ffff0bdb738 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
0x7fffeeb79f58 <__sF+152>:	""
0x7fffeeb79f58 <__sF+152>:	0x0000000000000000	0x0000000000000000
0x7fffeeb79f68 <__sF+168>:	0x0000000000000000	0x0000000000000000
```

The entry `rdi` is the load-bearing value:

- Stub entry (`0x7fffeeb6d4f0`) receives `rdi = 0x7fffeeb79f58 = __sF + 0x98`.
- glibc entry (`0x7ffff7a77480`) receives the **same** `rdi = 0x7fffeeb79f58`,
  because the stub forwarded it unchanged.
- The pointer is non-NULL and points inside the stub's `__sF`, so it is a
  valid bionic `FILE*`, not a wild pointer.

The caller is libroblox file vaddr `0x2c2b9d8`
(`0x7ffff17d39d8 - 0x7fffeeba8000`), and the call site is:

```text
=== 1_8p libroblox fflush call site
$ objdump -d recon/tmp/lib/x86_64/libroblox.unpacked.so --start-address=0x2c2b9cf --stop-address=0x2c2b9d8

recon/tmp/lib/x86_64/libroblox.unpacked.so:     file format elf64-x86-64


Disassembly of section .text:

0000000002c2b9cf <Java_com_google_androidgamesdk_GameActivity_initializeNativeCode@@LIBROBLOX+0x2dc7f>:
 2c2b9cf:	48 8b 7b 40          	mov    0x40(%rbx),%rdi
 2c2b9d3:	e8 58 42 e9 03       	call   6abfc30 <fflush@plt>
```

`0x40(%rbx)` holds the bionic `__sF + 0x98` pointer.

---

## 7. Classification

Hypotheses:

- **H1** — the stub's `fflush` forwards a bionic `__sF[]` `FILE*` to glibc,
  which misinterprets the bionic layout and faults.
- **H2** — libroblox passes a NULL or wild `FILE*` to `fflush`.
- **H3** — the stub's `stdout`/`stderr`/`stdin` data objects are misinitialized,
  so the `FILE*` is invalid even for bionic.
- **H4** — thread/stack corruption or a different libc entry point causes the
  fault.

**`H1-CONFIRMED`.** The stub entry receives `rdi = __sF + 0x98` and the glibc
entry receives the same pointer. glibc's `fflush` reads `_lock` at `+0x88`
from that bionic object, gets zero, and faults on `mov 0x8(%rdi),%rax` with
`rdi = 0` (§4). The fix at the stub `fflush` translates the three bionic
streams and removes the fault (§8.5).

**H2 refuted:** the entry `rdi = 0x7fffeeb79f58` is a valid pointer into the
stub's `__sF` (offset `0x19f58 - 0x19ec0 = 0x98`), not NULL or wild (§6).

**H3 refuted as the primary cause:** the stub's own `stdout` variable is at
`__sF + 0x100`, but libroblox does not use it here; it computes bionic's
`&__sF[1] = __sF + 0x98` directly (§5). Even if the stub's variables were
made 0x98-stride, glibc would still misread the bionic object. The 0x100/0x200
stride is a latent inconsistency, not the faulting mechanism.

**H4 refuted:** `fs_base = 0x7ffff799b780` is a sane TCB, `rbx` holds the same
`FILE*`, and the backtrace is a straight call chain through libroblox's
`JNI_OnLoad` (§2, §4). There is no stack or thread corruption at the fault.

---

## 8. Proposed fix, tests, and post-fix probe

### 8.1 Fix location

**Fix location (exactly one file, one function):**
`src/android_stubs/libc_provider.cpp` — `fflush`.

The forwarder now recognizes the three bionic `__sF[]` standard streams
(`__sF + 0x98` = stdout, `__sF + 0x130` = stderr, `__sF + 0` = stdin) plus the
stub's own `0x100`/`0x200` offsets, and forwards the corresponding host glibc
stream instead of the bionic object. No other stub is changed.

### 8.2 Diff

```diff
diff --git a/src/android_stubs/libc_provider.cpp b/src/android_stubs/libc_provider.cpp
index 7ab3330..322f3bc 100644
--- a/src/android_stubs/libc_provider.cpp
+++ b/src/android_stubs/libc_provider.cpp
@@ -435,7 +435,26 @@ int fgetc(FILE* f) { static int (*g)(FILE*) = (int (*)(FILE*))dlsym(RTLD_DEFAULT
 
 int ungetc(int c, FILE* f) { static int (*g)(int, FILE*) = (int (*)(int, FILE*))dlsym(RTLD_DEFAULT, "ungetc"); return g(c, f); }
 
-int fflush(FILE* f) { static int (*g)(FILE*) = (int (*)(FILE*))dlsym(RTLD_DEFAULT, "fflush"); return g(f); }
+// bionic exposes stdin/stdout/stderr as FILE objects embedded in __sF[]
+// (LP64 stride 0x98) and libroblox passes those bionic FILE* values straight
+// to fflush. glibc's fflush interprets the argument as a _IO_FILE* and reads
+// its _lock field at +0x88, which faults on the zero-filled bionic storage.
+// Translate the three bionic standard streams to the host glibc streams.
+extern unsigned char __sF[];
+
+int fflush(FILE* f) {
+    static int (*g)(FILE*) = (int (*)(FILE*))dlsym(RTLD_DEFAULT, "fflush");
+    unsigned char* p = (unsigned char*)f;
+    const char* host = 0;
+    if (p == __sF + 0x098 || p == __sF + 0x100) host = "stdout";
+    else if (p == __sF + 0x130 || p == __sF + 0x200) host = "stderr";
+    else if (p == __sF + 0x000) host = "stdin";
+    if (host) {
+        FILE** real = (FILE**)dlsym(RTLD_DEFAULT, host);
+        if (real && *real) return g(*real);
+    }
+    return g(f);
+}
 
 int feof(FILE* f) { static int (*g)(FILE*) = (int (*)(FILE*))dlsym(RTLD_DEFAULT, "feof"); return g(f); }
 
```

The post-fix stub `fflush` disassembly confirms the comparisons against
`__sF + 0x98`, `__sF + 0x100`, `__sF + 0x130`, `__sF + 0x200`, and `__sF`:

```text
=== 1_8p stub fflush post-fix objdump
$ objdump -d build/android_stubs/libc.so --start-address=0xd4f0 --stop-address=0xd5d0

build/android_stubs/libc.so:     file format elf64-x86-64


Disassembly of section .text:

000000000000d4f0 <fflush>:
    d4f0:	53                   	push   %rbx
    d4f1:	0f b6 05 80 c4 00 00 	movzbl 0xc480(%rip),%eax        # 19978 <_ZGVZ6fflushE1g>
    d4f8:	48 89 fb             	mov    %rdi,%rbx
    d4fb:	84 c0                	test   %al,%al
    d4fd:	0f 84 85 00 00 00    	je     d588 <fflush+0x98>
    d503:	48 8b 05 b6 ba 00 00 	mov    0xbab6(%rip),%rax        # 18fc0 <__sF@@LIBC-0xf00>
    d50a:	48 8d 90 00 01 00 00 	lea    0x100(%rax),%rdx
    d511:	48 39 d3             	cmp    %rdx,%rbx
    d514:	74 62                	je     d578 <fflush+0x88>
    d516:	48 8d 90 98 00 00 00 	lea    0x98(%rax),%rdx
    d51d:	48 39 d3             	cmp    %rdx,%rbx
    d520:	74 56                	je     d578 <fflush+0x88>
    d522:	48 8d 90 00 02 00 00 	lea    0x200(%rax),%rdx
    d529:	48 39 d3             	cmp    %rdx,%rbx
    d52c:	74 22                	je     d550 <fflush+0x60>
    d52e:	48 8d 90 30 01 00 00 	lea    0x130(%rax),%rdx
    d535:	48 39 d3             	cmp    %rdx,%rbx
    d538:	74 16                	je     d550 <fflush+0x60>
    d53a:	48 8d 35 c4 78 ff ff 	lea    -0x873c(%rip),%rsi        # 4e05 <LIBC+0x4e05>
    d541:	48 39 c3             	cmp    %rax,%rbx
    d544:	74 11                	je     d557 <fflush+0x67>
    d546:	48 89 df             	mov    %rbx,%rdi
    d549:	5b                   	pop    %rbx
    d54a:	ff 25 30 c4 00 00    	jmp    *0xc430(%rip)        # 19980 <_ZZ6fflushE1g>
    d550:	48 8d 35 a0 78 ff ff 	lea    -0x8760(%rip),%rsi        # 4df7 <LIBC+0x4df7>
    d557:	31 ff                	xor    %edi,%edi
    d559:	e8 12 cb ff ff       	call   a070 <dlsym@plt>
    d55e:	48 85 c0             	test   %rax,%rax
    d561:	74 e3                	je     d546 <fflush+0x56>
    d563:	48 8b 38             	mov    (%rax),%rdi
    d566:	48 85 ff             	test   %rdi,%rdi
    d569:	74 db                	je     d546 <fflush+0x56>
    d56b:	5b                   	pop    %rbx
    d56c:	ff 25 0e c4 00 00    	jmp    *0xc40e(%rip)        # 19980 <_ZZ6fflushE1g>
    d572:	66 0f 1f 44 00 00    	nopw   0x0(%rax,%rax,1)
    d578:	48 8d 35 7f 78 ff ff 	lea    -0x8781(%rip),%rsi        # 4dfe <LIBC+0x4dfe>
    d57f:	eb d6                	jmp    d557 <fflush+0x67>
    d581:	0f 1f 80 00 00 00 00 	nopl   0x0(%rax)
    d588:	48 8d 3d e9 c3 00 00 	lea    0xc3e9(%rip),%rdi        # 19978 <_ZGVZ6fflushE1g>
    d58f:	e8 fc ca ff ff       	call   a090 <__cxa_guard_acquire@plt>
    d594:	85 c0                	test   %eax,%eax
    d596:	0f 84 67 ff ff ff    	je     d503 <fflush+0x13>
    d59c:	31 ff                	xor    %edi,%edi
    d59e:	48 8d 35 66 78 ff ff 	lea    -0x879a(%rip),%rsi        # 4e0b <LIBC+0x4e0b>
    d5a5:	e8 c6 ca ff ff       	call   a070 <dlsym@plt>
    d5aa:	48 8d 3d c7 c3 00 00 	lea    0xc3c7(%rip),%rdi        # 19978 <_ZGVZ6fflushE1g>
    d5b1:	48 89 05 c8 c3 00 00 	mov    %rax,0xc3c8(%rip)        # 19980 <_ZZ6fflushE1g>
    d5b8:	e8 83 ca ff ff       	call   a040 <__cxa_guard_release@plt>
    d5bd:	e9 41 ff ff ff       	jmp    d503 <fflush+0x13>
    d5c2:	0f 1f 00             	nopl   (%rax)
    d5c5:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
    d5cc:	00 00 00 00 
```

### 8.3 Build inside `rbx-dev`

```text
$ distrobox enter rbx-dev -- bash -lc 'cd /var/home/xvolfic/roblox-android-executor && cmake --build build --clean-first'
...
[ 58%] Building CXX object src/android_stubs/CMakeFiles/provider_libc.dir/libc_provider.cpp.o
[ 61%] Building CXX object src/android_stubs/CMakeFiles/provider_libc.dir/libc_provider_extra.cpp.o
[ 64%] Linking CXX shared library ../../android_stubs/libc.so
[ 64%] Built target provider_libc
...
[100%] Linking CXX executable dump_offsets
[100%] Built target dump_offsets
```

Full log: `recon/logs/build_1_8p.log`.

### 8.4 Tests inside `rbx-dev`

```text
$ distrobox enter rbx-dev -- bash -lc 'cd /var/home/xvolfic/roblox-android-executor/build && ctest --output-on-failure'
Test project /var/home/xvolfic/roblox-android-executor/build
    Start 1: extract_recon_selftest
1/6 Test #1: extract_recon_selftest ...........   Passed    0.29 sec
    Start 2: launcher_smoke_test
2/6 Test #2: launcher_smoke_test ..............   Passed    1.10 sec
    Start 3: offset_dumper_smoke_test
3/6 Test #3: offset_dumper_smoke_test .........   Passed    0.79 sec
    Start 4: gles_stub_test
4/6 Test #4: gles_stub_test ...................   Passed    0.20 sec
    Start 5: unpack_relocs_test
5/6 Test #5: unpack_relocs_test ...............   Passed    5.89 sec
    Start 6: flags_check
6/6 Test #6: flags_check ......................   Passed    0.26 sec

100% tests passed out of 6

Total Test time (real) =   8.53 sec
```

`100% tests passed out of 6` inside `rbx-dev`. Full log:
`recon/logs/ctest_1_8p.log`.

### 8.5 Builder post-fix probe (candidate; verifier must rerun)

`recon/logs/probe_1_8p_after.log` is the builder's rerun of the same
`recon/logs/probe_1_8p.gdb` against the fixed build. It is **not** the
verifier's reprobe and must not be treated as a PASS.

The key change is at the `fflush` entry pair:

```text
=== 1_8p FFLUSH-ENTRY #1 rdi=0x7fffeeb79f58 bt0=0x7ffff17d39d8 tag=stub
#0  0x00007fffeeb6d4f0 in fflush () from build/android_stubs/libc.so
...
=== 1_8p FFLUSH-ENTRY #2 rdi=0x7ffff7b95580 bt0=0x7ffff17d39d8 tag=glibc
#0  0x00007ffff7a77480 in fflush () from /usr/lib64/libc.so.6
...
0x7ffff7b95580 <_IO_2_1_stdout_>:	0x00000000fbad2084	0x0000000000000000
0x7ffff7b95590 <_IO_2_1_stdout_+16>:	0x0000000000000000	0x0000000000000000
```

The stub still receives the bionic pointer `rdi = __sF + 0x98`, but it now
translates it before forwarding: the glibc entry receives
`rdi = 0x7ffff7b95580`, which is `_IO_2_1_stdout_`, the real glibc stream.
The pre-fix `fflush+167` SIGSEGV no longer occurs.

The probe now advances to a **new** wall, `fwrite+76`, with the same
bionic-`FILE*` class of defect (`rbx = __sF + 0x130`, the bionic stderr):

```text
Program received signal SIGSEGV, Segmentation fault.
0x00007ffff7a785dc in fwrite () from /usr/lib64/libc.so.6
=== 1_8p AT-STOP ===
=== 1_8p RIP = 0x7ffff7a785dc RIP-BASE = 0x8ed05dc RIP-GLIBC = 0xd85dc
=== 1_8p rdi=0x0 rsi=0x7fffae1129c0 rax=0x1 rbx=0x7fffeeb79ff0 r12=0x7fffae1129c0 r13=0x0 r14=0x7fffae112a5b r15=0x9b
```

`0xd85dc - 0xd8590 = 0x4c = 76`, so this is `fwrite+76`; `rbx =
0x7fffeeb79ff0 = __sF + 0x130` is bionic stderr. That is the next phase's
wall, not a regression of the `fflush` fix: the `fflush` call completed and
the crash is in a different libc entry point reached afterward.

The `fwrite` symbol and the aligned faulting instructions:

```text
=== 1_8p glibc fwrite nm
$ nm -D /lib64/libc.so.6 | grep -E 'fwrite'
00000000000d8590 T _IO_fwrite@@GLIBC_2.2.5
00000000000d8590 W fwrite@@GLIBC_2.2.5
00000000000e38f0 T fwrite_unlocked@@GLIBC_2.2.5
```

```text
=== 1_8p glibc fwrite objdump 0xd8590..0xd85e8
$ objdump -d /lib64/libc.so.6 --start-address=0xd8590 --stop-address=0xd85e8
/lib64/libc.so.6:     file format elf64-x86-64


Disassembly of section .text:

00000000000d8590 <_IO_fwrite>:
   d8590:	f3 0f 1e fa          	endbr64
   d8594:	55                   	push   %rbp
   d8595:	48 89 e5             	mov    %rsp,%rbp
   d8598:	41 57                	push   %r15
   d859a:	41 56                	push   %r14
   d859c:	41 54                	push   %r12
   d859e:	53                   	push   %rbx
   d859f:	48 89 cb             	mov    %rcx,%rbx
   d85a2:	48 89 f1             	mov    %rsi,%rcx
   d85a5:	48 0f af ca          	imul   %rdx,%rcx
   d85a9:	48 83 ec 30          	sub    $0x30,%rsp
   d85ad:	48 85 c9             	test   %rcx,%rcx
   d85b0:	0f 84 e7 00 00 00    	je     d869d <_IO_fwrite+0x10d>
   d85b6:	49 89 f0             	mov    %rsi,%r8
   d85b9:	49 89 d1             	mov    %rdx,%r9
   d85bc:	48 89 fe             	mov    %rdi,%rsi
   d85bf:	f6 43 01 80          	testb  $0x80,0x1(%rbx)
   d85c3:	75 4d                	jne    d8612 <_IO_fwrite+0x82>
   d85c5:	48 8b bb 88 00 00 00 	mov    0x88(%rbx),%rdi
   d85cc:	80 3d cd 3a 12 00 00 	cmpb   $0x0,0x123acd(%rip)        # 1fc0a0 <__libc_single_threaded>
   d85d3:	64 48 8b 14 25 10 00 	mov    %fs:0x10,%rdx
   d85da:	00 00 
   d85dc:	48 8b 47 08          	mov    0x8(%rdi),%rax
   d85e0:	74 09                	je     d85eb <_IO_fwrite+0x5b>
   d85e2:	48 85 c0             	test   %rax,%rax
   d85e5:	0f                   	.byte 0xf
   d85e6:	84                   	.byte 0x84
   d85e7:	b5                   	.byte 0xb5
```

Full post-fix log (`recon/logs/probe_1_8p_after.log`):

```text

This GDB supports auto-downloading debuginfo from the following URLs:
  <ima:enforcing>
  <https://debuginfod.fedoraproject.org/>
  <ima:ignore>
Enable debuginfod for this session? (y or [n]) [answered N; input not from terminal]
Debuginfod has been disabled.
To make this setting permanent, add 'set debuginfod enabled off' to .gdbinit.
=== 1_8p HEAD 04734cf5c41e7cc0afba1455ddeab1678487e0f3 LAUNCHER 2e20e1ea20d1d3b08be090eccb20428d52d812118449cae3d5f41c60c148f52e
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
dl_open_worker_begin (a=0x7fffffffd120) at dl-open.c:733
warning: 733	dl-open.c: No such file or directory
=== 1_8p BASE = 0x7fffeeba8000
=== 1_8p SOLIB stub_base=0x7fffeeb60000 glibc_base=0x7ffff79a0000
[liblog] W JNIMain: Failed to find LoggingProtocol class, process timestamps will be inaccurate. Check proguard config.
[liblog] W JNIMain: DeviceStaticParams is null.
[liblog] E rbx.jni: cant find class com/roblox/engine/jni/video/MediaCodecInfoUtils
=== 1_8p FFLUSH-ENTRY #1 rdi=0x7fffeeb79f58 bt0=0x7ffff17d39d8 tag=stub
#0  0x00007fffeeb6d4f0 in fflush () from build/android_stubs/libc.so
#1  0x00007ffff17d39d8 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#2  0x00007ffff17cdf71 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#3  0x00007ffff17cf114 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#4  0x00007ffff0bdb738 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
0x7fffeeb79f58 <__sF+152>:	""
0x7fffeeb79f58 <__sF+152>:	0x0000000000000000	0x0000000000000000
0x7fffeeb79f68 <__sF+168>:	0x0000000000000000	0x0000000000000000
=== 1_8p FFLUSH-ENTRY #2 rdi=0x7ffff7b95580 bt0=0x7ffff17d39d8 tag=glibc
#0  0x00007ffff7a77480 in fflush () from /usr/lib64/libc.so.6
#1  0x00007ffff17d39d8 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#2  0x00007ffff17cdf71 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#3  0x00007ffff17cf114 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#4  0x00007ffff0bdb738 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
0x7ffff7b95580 <_IO_2_1_stdout_>:	"\204 \255", <incomplete sequence \373>
0x7ffff7b95580 <_IO_2_1_stdout_>:	0x00000000fbad2084	0x0000000000000000
0x7ffff7b95590 <_IO_2_1_stdout_+16>:	0x0000000000000000	0x0000000000000000

Program received signal SIGSEGV, Segmentation fault.
0x00007ffff7a785dc in fwrite () from /usr/lib64/libc.so.6
=== 1_8p AT-STOP ===
=== 1_8p RIP = 0x7ffff7a785dc RIP-BASE = 0x8ed05dc RIP-GLIBC = 0xd85dc
=== 1_8p rdi=0x0 rsi=0x7fffae1129c0 rax=0x1 rbx=0x7fffeeb79ff0 r12=0x7fffae1129c0 r13=0x0 r14=0x7fffae112a5b r15=0x9b
=== 1_8p stub_base=0x7fffeeb60000 glibc_base=0x7ffff79a0000
=== 1_8p x/12i rip-24 ===
   0x7ffff7a785c4 <fwrite+52>:	rex.WRB
   0x7ffff7a785c5 <fwrite+53>:	mov    0x88(%rbx),%rdi
   0x7ffff7a785cc <fwrite+60>:	cmpb   $0x0,0x123acd(%rip)        # 0x7ffff7b9c0a0 <__libc_single_threaded_internal>
   0x7ffff7a785d3 <fwrite+67>:	mov    %fs:0x10,%rdx
=> 0x7ffff7a785dc <fwrite+76>:	mov    0x8(%rdi),%rax
   0x7ffff7a785e0 <fwrite+80>:	je     0x7ffff7a785eb <fwrite+91>
   0x7ffff7a785e2 <fwrite+82>:	test   %rax,%rax
   0x7ffff7a785e5 <fwrite+85>:	je     0x7ffff7a787a0 <fwrite+528>
   0x7ffff7a785eb <fwrite+91>:	cmp    %rax,%rdx
   0x7ffff7a785ee <fwrite+94>:	je     0x7ffff7a78750 <fwrite+448>
   0x7ffff7a785f4 <fwrite+100>:	xor    %eax,%eax
   0x7ffff7a785f6 <fwrite+102>:	mov    $0x1,%r10d
=== 1_8p REGS ===
rax            0x1                 1
rbx            0x7fffeeb79ff0      140737198399472
rcx            0x9b                155
rdx            0x7ffff799b780      140737347434368
rsi            0x7fffae1129c0      140736113748416
rdi            0x0                 0
rbp            0x7fffffffd220      0x7fffffffd220
rsp            0x7fffffffd1d0      0x7fffffffd1d0
r8             0x1                 1
r9             0x9b                155
r10            0x7ffff7f9b0f0      140737353724144
r11            0x0                 0
r12            0x7fffae1129c0      140736113748416
r13            0x0                 0
r14            0x7fffae112a5b      140736113748571
r15            0x9b                155
rip            0x7ffff7a785dc      0x7ffff7a785dc <fwrite+76>
eflags         0x10202             [ IF RF ]
cs             0x33                51
ss             0x2b                43
ds             0x0                 0
es             0x0                 0
fs             0x0                 0
gs             0x0                 0
fs_base        0x7ffff799b780      140737347434368
gs_base        0x0                 0
=== 1_8p BT ===
#0  0x00007ffff7a785dc in fwrite () from /usr/lib64/libc.so.6
#1  0x00007ffff0bdb94f in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#2  0x00007ffff0bdb7d4 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#3  0x00007ffff55fbd92 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#4  0x00007ffff55fbcca in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#5  0x00007ffff0b61f8f in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#6  0x00007ffff0b508ac in JNI_OnLoad () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#7  0x000000000040245a in main ()
```

Verifier reprobe (must be completed by the verifier, not the builder):

- [ ] verifier reran `recon/logs/probe_1_8p.gdb` and confirmed no
  `fflush+167` SIGSEGV (`rdi = 0` at `mov 0x8(%rdi),%rax`), and that the
  glibc `fflush` entry now receives a real `_IO_FILE*`.

---

## 9. Deliverables checklist

- [x] provenance: `git rev-parse HEAD` + `sha256sum build/src/rbx_launcher`
- [x] full `probe_1_8p.gdb` and full `probe_1_8p.log` in §2
- [x] BASE/SOLIB and `RIP - glibc_base = 0xd7527` in §3
- [x] `x/12i` and glibc `objdump` in §4
- [x] `FFLUSH-ENTRY` series with entry `rdi` in §6
- [x] stub `fflush`/`stdout`/`stderr`/`stdin`/`__sF` evidence in §5
- [x] one classification `H1-CONFIRMED` in §7
- [x] fix names exactly one file + one function in §8.1
- [x] build + `100% tests passed out of 6` in §8.3/§8.4
- [ ] verifier reprobe (left unchecked for the verifier)
