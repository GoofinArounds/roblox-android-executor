# Phase 1.8o Gate: SIGSEGV in glibc `pthread_getattr_np`

**Classification: `H1-CONFIRMED`.** The stub's `pthread_getattr_np(int pid, void*)`
truncated the 64-bit glibc `pthread_t` to 32 bits before forwarding it, so glibc
dereferenced an unmapped address (`thid + 0x620`) and faulted at
`pthread_getattr_np+0x5b`.

This document is written by the builder. The builder's post-fix probe is in §8.5;
the verifier must rerun `recon/logs/probe_1_8o.gdb` and paste its own output. This
document does **not** stamp PASSED.

---

## 1. Pre-run provenance

The packed library and the derived image match the published build:

```text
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

The pre-fix probe log was captured against the unmodified `src/android_stubs/libc_provider.cpp`
(git `d070664`). The fix and the post-fix probe were produced after that capture.

---

## 2. Probe design: full script and full pre-fix log

`recon/logs/probe_1_8o.gdb` catches the load of `libroblox.unpacked.so`, computes
`$b` from the exported anchor (`0x1b121f0`), and prints `=== 1_8o BASE` **before**
`continue`. It then resolves the stub and glibc load bases from
`info sharedlibrary`, places pre-call hooks on the stub's and glibc's
`pthread_getattr_np`, and at SIGSEGV dumps registers, the faulting instruction,
the return address, and a 20-frame backtrace. The hit counter is capped at 10.

Full script:

```gdb
set pagination off
set confirm off
set width 0
set debuginfod enabled off
set breakpoint pending on
set env LD_LIBRARY_PATH=build/android_stubs
handle SIGSEGV stop print nopass
handle SIGABRT stop print nopass

# Catch the load of the published library, then compute the runtime base from
# the exported anchor (file vaddr 0x1b121f0). $b is printed BEFORE continue.
catch load libroblox.unpacked
run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so

set $b = (unsigned long)&Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent - 0x1b121f0
printf "=== 1_8o BASE = 0x%lx\n", $b

# Resolve the two DSO load bases without assuming ASLR layout, then place a
# pre-call hook on the stub's pthread_getattr_np and on glibc's.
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
print("=== 1_8o SOLIB stub_base=0x%x glibc_base=0x%x" % (stub, glibc))
gdb.execute("set $stub_base = 0x%x" % stub)
gdb.execute("set $glibc_base = 0x%x" % glibc)

hits = {"n": 0}

class PthreadGetattrBP(gdb.Breakpoint):
    def __init__(self, addr, tag):
        super().__init__("*0x%x" % addr, gdb.BP_BREAKPOINT, internal=True)
        self.tag = tag

    def stop(self):
        if hits["n"] >= 10:
            return False
        hits["n"] += 1
        rdi = int(gdb.parse_and_eval("$rdi")) & 0xffffffffffffffff
        rsi = int(gdb.parse_and_eval("$rsi")) & 0xffffffffffffffff
        pc = int(gdb.parse_and_eval("$pc")) & 0xffffffffffffffff
        ret = int(gdb.parse_and_eval("*(unsigned long*)$rsp")) & 0xffffffffffffffff
        print("=== 1_8o PTHREAD_GETATTR_NP from=0x%x thid=0x%lx attr=0x%lx ret=0x%lx tag=%s"
              % (pc, rdi, rsi, ret, self.tag))
        return False

PthreadGetattrBP(stub + 0xf7e0, "stub")
PthreadGetattrBP(glibc + 0xef190, "glibc")
end

continue

printf "=== 1_8o AT-STOP ===\n"
printf "=== 1_8o RIP = 0x%lx RIP-BASE = 0x%lx\n", $rip, $rip - $b
printf "=== 1_8o glibc-vaddr RIP-glibc_base = 0x%lx\n", $rip - $glibc_base
printf "=== 1_8o rdi=0x%lx rsi=0x%lx rax=0x%lx rbx=0x%lx\n", $rdi, $rsi, $rax, $rbx
printf "=== 1_8o r15(thid)=0x%lx rcx(thid+0x620)=0x%lx\n", $r15, $rcx
printf "=== 1_8o stub_base=0x%lx glibc_base=0x%lx\n", $stub_base, $glibc_base
printf "=== 1_8o RET-ADDR-at-rsp = 0x%lx\n", *(unsigned long*)$rsp
info symbol *(unsigned long*)($rsp)
printf "=== 1_8o RETURN-ADDR-at-rbp+8 = 0x%lx file=0x%lx\n", *(unsigned long*)($rbp+8), *(unsigned long*)($rbp+8) - $b
info symbol *(unsigned long*)($rbp+8)
printf "=== 1_8o x/12i rip-24 ===\n"
x/12i $rip - 24
printf "=== 1_8o REGS ===\n"
info registers
printf "=== 1_8o BT ===\n"
bt 20
```

Full pre-fix log (`recon/logs/probe_1_8o.log`):

```text

This GDB supports auto-downloading debuginfo from the following URLs:
  <ima:enforcing>
  <https://debuginfod.fedoraproject.org/>
  <ima:ignore>
Enable debuginfod for this session? (y or [n]) [answered N; input not from terminal]
Debuginfod has been disabled.
To make this setting permanent, add 'set debuginfod enabled off' to .gdbinit.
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
=== 1_8o BASE = 0x7fffeeba8000
=== 1_8o SOLIB stub_base=0x7fffeeb60000 glibc_base=0x7ffff79a0000
[liblog] W JNIMain: Failed to find LoggingProtocol class, process timestamps will be inaccurate. Check proguard config.
=== 1_8o PTHREAD_GETATTR_NP from=0x7fffeeb6f7e0 thid=0x7ffff799b780 attr=0x7fffffffce30 ret=0x7ffff5608b07 tag=stub
=== 1_8o PTHREAD_GETATTR_NP from=0x7ffff7a8f190 thid=0xf799b780 attr=0x7fffffffce30 ret=0x7ffff5608b07 tag=glibc

Program received signal SIGSEGV, Segmentation fault.
0x00007ffff7a8f1eb in pthread_getattr_np@GLIBC_2.2.5 () from /usr/lib64/libc.so.6
=== 1_8o AT-STOP ===
=== 1_8o RIP = 0x7ffff7a8f1eb RIP-BASE = 0x8ee71eb
=== 1_8o glibc-vaddr RIP-glibc_base = 0xef1eb
=== 1_8o rdi=0x7fffffffce30 rsi=0x7fffffffce30 rax=0x0 rbx=0x7fffffffcea0
=== 1_8o r15(thid)=0xf799b780 rcx(thid+0x620)=0xf799bda0
=== 1_8o stub_base=0x7fffeeb60000 glibc_base=0x7ffff79a0000
=== 1_8o RET-ADDR-at-rsp = 0xfffffffffffffffe
No symbol matches *(unsigned long*)($rsp).
=== 1_8o RETURN-ADDR-at-rbp+8 = 0x7ffff5608b07 file=0x6a60b07
No symbol matches *(unsigned long*)($rbp+8).
=== 1_8o x/12i rip-24 ===
   0x7ffff7a8f1d3 <pthread_getattr_np@GLIBC_2.2.5+67>:	add    %bh,0x1(%rdx)
   0x7ffff7a8f1d9 <pthread_getattr_np@GLIBC_2.2.5+73>:	mov    %r12,-0x20(%rbp)
   0x7ffff7a8f1dd <pthread_getattr_np@GLIBC_2.2.5+77>:	mov    %rax,-0x78(%rbp)
   0x7ffff7a8f1e1 <pthread_getattr_np@GLIBC_2.2.5+81>:	mov    %rax,%rcx
   0x7ffff7a8f1e4 <pthread_getattr_np@GLIBC_2.2.5+84>:	mov    %r8d,%eax
   0x7ffff7a8f1e7 <pthread_getattr_np@GLIBC_2.2.5+87>:	mov    %r13,-0x18(%rbp)
=> 0x7ffff7a8f1eb <pthread_getattr_np@GLIBC_2.2.5+91>:	lock cmpxchg %edx,(%rcx)
   0x7ffff7a8f1ef <pthread_getattr_np@GLIBC_2.2.5+95>:	jne    0x7ffff7a8f450 <pthread_getattr_np@GLIBC_2.2.5+704>
   0x7ffff7a8f1f5 <pthread_getattr_np@GLIBC_2.2.5+101>:	mov    0x638(%r15),%eax
   0x7ffff7a8f1fc <pthread_getattr_np@GLIBC_2.2.5+108>:	mov    %eax,(%r14)
   0x7ffff7a8f1ff <pthread_getattr_np@GLIBC_2.2.5+111>:	mov    0x63c(%r15),%eax
   0x7ffff7a8f206 <pthread_getattr_np@GLIBC_2.2.5+118>:	mov    %eax,0x4(%r14)
=== 1_8o REGS ===
rax            0x0                 0
rbx            0x7fffffffcea0      140737488342688
rcx            0xf799bda0          4154047904
rdx            0x1                 1
rsi            0x7fffffffce30      140737488342576
rdi            0x7fffffffce30      140737488342576
rbp            0x7fffffffce10      0x7fffffffce10
rsp            0x7fffffffcd80      0x7fffffffcd80
r8             0x0                 0
r9             0x0                 0
r10            0x7ffff7f9b0f0      140737353724144
r11            0x0                 0
r12            0x7fffeeb79050      140737198395472
r13            0x7ffff63ab6c0      140737324431040
r14            0x7fffffffce30      140737488342576
r15            0xf799b780          4154046336
rip            0x7ffff7a8f1eb      0x7ffff7a8f1eb <pthread_getattr_np@GLIBC_2.2.5+91>
eflags         0x10246             [ PF ZF IF RF ]
cs             0x33                51
ss             0x2b                43
ds             0x0                 0
es             0x0                 0
fs             0x0                 0
gs             0x0                 0
fs_base        0x7ffff799b780      140737347434368
gs_base        0x0                 0
=== 1_8o BT ===
#0  0x00007ffff7a8f1eb in pthread_getattr_np@GLIBC_2.2.5 () from /usr/lib64/libc.so.6
#1  0x00007ffff5608b07 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#2  0x00007ffff0b54fb9 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#3  0x00007ffff0695868 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#4  0x00007ffff0691942 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#5  0x00007ffff06915ce in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#6  0x00007ffff06914f5 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#7  0x00007ffff069c0d0 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#8  0x00007ffff0b539ad in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#9  0x00007ffff55dd812 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#10 0x00007ffff0b54f67 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#11 0x00007ffff0b53365 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#12 0x00007ffff0b507b5 in JNI_OnLoad () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#13 0x000000000040245a in main ()
```

---

## 3. BASE and runtime-to-file-vaddr reconciliation

The base line and the module bases printed by the probe:

```text
=== 1_8o BASE = 0x7fffeeba8000
=== 1_8o SOLIB stub_base=0x7fffeeb60000 glibc_base=0x7ffff79a0000
```

The crash line and the two arithmetic values printed by the probe:

```text
=== 1_8o RIP = 0x7ffff7a8f1eb RIP-BASE = 0x8ee71eb
=== 1_8o glibc-vaddr RIP-glibc_base = 0xef1eb
```

`RIP-BASE = 0x8ee71eb` is the difference from the libroblox base, but the fault is
**not** in libroblox: `0x7ffff7a8f1eb` lies inside glibc (base
`0x7ffff79a0000`, printed by the probe). The meaningful file vaddr is
`RIP - glibc_base = 0xef1eb`.
`nm -D /lib64/libc.so.6` puts `pthread_getattr_np` at `0xef190`, so the fault is at
`pthread_getattr_np + 0x5b`.

Reconciliation table (all arithmetic is shown):

| Runtime address | Module | File vaddr / meaning |
|---|---|---|
| `0x7ffff7a8f1eb` | glibc | `0x7ffff7a8f1eb - 0x7ffff79a0000 = 0xef1eb` (`pthread_getattr_np+0x5b`) |
| `0x7ffff7a8f190` | glibc | `0x7ffff7a8f190 - 0x7ffff79a0000 = 0xef190` (`pthread_getattr_np`) |
| `0x7fffeeb6f7e0` | stub `libc.so` | `0x7fffeeb6f7e0 - 0x7fffeeb60000 = 0xf7e0` (`pthread_getattr_np`) |
| `0x7ffff5608b07` | libroblox | `0x7ffff5608b07 - 0x7fffeeba8000 = 0x6a60b07` (return address; the 5-byte `call pthread_getattr_np@plt` starts at file `0x6a60b02`) |
| `0x7ffff799b780` | glibc TCB | equals `fs_base`; the full 64-bit `pthread_t` |
| `0xf799b780` | truncated | low 32 bits of `0x7ffff799b780` |
| `0xf799bda0` | unmapped | `0xf799b780 + 0x620`, the address in the faulting `cmpxchg` |
| `0x7fffffffce30` | stack | `pthread_attr_t*` (`attr`), a valid stack address |

The truncated handle is not a file vaddr; it is the 32-bit residue of the real
`pthread_t`. The next section shows the faulting dereference of `truncated + 0x620`.

---

## 4. Crash-site objdump

The `x/12i $rip - 24` block from the log:

```text
=== 1_8o x/12i rip-24 ===
   0x7ffff7a8f1d3 <pthread_getattr_np@GLIBC_2.2.5+67>:	add    %bh,0x1(%rdx)
   0x7ffff7a8f1d9 <pthread_getattr_np@GLIBC_2.2.5+73>:	mov    %r12,-0x20(%rbp)
   0x7ffff7a8f1dd <pthread_getattr_np@GLIBC_2.2.5+77>:	mov    %rax,-0x78(%rbp)
   0x7ffff7a8f1e1 <pthread_getattr_np@GLIBC_2.2.5+81>:	mov    %rax,%rcx
   0x7ffff7a8f1e4 <pthread_getattr_np@GLIBC_2.2.5+84>:	mov    %r8d,%eax
   0x7ffff7a8f1e7 <pthread_getattr_np@GLIBC_2.2.5+87>:	mov    %r13,-0x18(%rbp)
=> 0x7ffff7a8f1eb <pthread_getattr_np@GLIBC_2.2.5+91>:	lock cmpxchg %edx,(%rcx)
   0x7ffff7a8f1ef <pthread_getattr_np@GLIBC_2.2.5+95>:	jne    0x7ffff7a8f450 <pthread_getattr_np@GLIBC_2.2.5+704>
   0x7ffff7a8f1f5 <pthread_getattr_np@GLIBC_2.2.5+101>:	mov    0x638(%r15),%eax
   0x7ffff7a8f1fc <pthread_getattr_np@GLIBC_2.2.5+108>:	mov    %eax,(%r14)
   0x7ffff7a8f1ff <pthread_getattr_np@GLIBC_2.2.5+111>:	mov    0x63c(%r15),%eax
   0x7ffff7a8f206 <pthread_getattr_np@GLIBC_2.2.5+118>:	mov    %eax,0x4(%r14)
```

The faulting instruction is `lock cmpxchg %edx,(%rcx)` with `rcx = 0xf799bda0`
and `r15 = 0xf799b780`. `r15` is the (truncated) `pthread_t`; `rcx = r15 + 0x620`.
The register dump from the log confirms it:

```text
=== 1_8o rdi=0x7fffffffce30 rsi=0x7fffffffce30 rax=0x0 rbx=0x7fffffffcea0
=== 1_8o r15(thid)=0xf799b780 rcx(thid+0x620)=0xf799bda0
```

`objdump -d /lib64/libc.so.6 --start-address=0xef1d3 --stop-address=0xef203`
(using the printed vaddr `0xef1eb`) shows the faulting instruction and its
operand:

```text
$ objdump -d /lib64/libc.so.6 --start-address=0xef1d3 --stop-address=0xef203
Disassembly of section .text:

00000000000ef1d3 <pthread_getattr_np@@GLIBC_2.32+0x43>:
   ef1d3:	00 ba 01 00 00 00    	add    %bh,0x1(%rdx)
   ef1d9:	4c 89 65 e0          	mov    %r12,-0x20(%rbp)
   ef1dd:	48 89 45 88          	mov    %rax,-0x78(%rbp)
   ef1e1:	48 89 c1             	mov    %rax,%rcx
   ef1e4:	44 89 c0             	mov    %r8d,%eax
   ef1e7:	4c 89 6d e8          	mov    %r13,-0x18(%rbp)
   ef1eb:	f0 0f b1 11          	lock cmpxchg %edx,(%rcx)
   ef1ef:	0f 85 5b 02 00 00    	jne    ef450 <pthread_getattr_np@@GLIBC_2.32+0x2c0>
   ef1f5:	41 8b 87 38 06 00 00 	mov    0x638(%r15),%eax
   ef1fc:	41 89 06             	mov    %eax,(%r14)
   ef1ff:	41                   	rex.B
   ef200:	8b                   	.byte 0x8b
   ef201:	87                   	.byte 0x87
   ef202:	3c                   	.byte 0x3c
```

The caller is libroblox, and the return address is `0x7ffff5608b07`
(`file=0x6a60b07`):

```text
=== 1_8o RETURN-ADDR-at-rbp+8 = 0x7ffff5608b07 file=0x6a60b07
```

The libroblox call site confirms that the handle comes from `pthread_self` and is
passed to `pthread_getattr_np@plt`:

```text
Disassembly of section .text:

0000000006a60ae0 <Java_com_roblox_protocols_telemetrybindingsplatforminterface_generated_TelemetryBridge_telemetryData@@LIBROBLOX+0x5b6e3e>:
 6a60ae0:	62 01 48 8d 35       	(bad)
 6a60ae5:	f9                   	stc
 6a60ae6:	fe                   	(bad)
 6a60ae7:	14 fa                	adc    $0xfa,%al
 6a60ae9:	e8 32 ed 05 00       	call   6abf820 <pthread_setspecific@plt>
 6a60aee:	85 c0                	test   %eax,%eax
 6a60af0:	0f 85 cb 00 00 00    	jne    6a60bc1 <Java_com_roblox_protocols_telemetrybindingsplatforminterface_generated_TelemetryBridge_telemetryData@@LIBROBLOX+0x5b6f1f>
 6a60af6:	e8 f5 ec 05 00       	call   6abf7f0 <pthread_self@plt>
 6a60afb:	48 8d 75 a0          	lea    -0x60(%rbp),%rsi
 6a60aff:	48 89 c7             	mov    %rax,%rdi
 6a60b02:	e8 e9 07 06 00       	call   6ac12f0 <pthread_getattr_np@plt>
 6a60b07:	85 c0                	test   %eax,%eax
 6a60b09:	0f 85 a1 00 00 00    	jne    6a60bb0 <Java_com_roblox_protocols_telemetrybindingsplatforminterface_generated_TelemetryBridge_telemetryData@@LIBROBLOX+0x5b6f0e>
 6a60b0f:	31 c0                	xor    %eax,%eax
 6a60b11:	48 8d 75 98          	lea    -0x68(%rbp),%rsi
 6a60b15:	48 89 06             	mov    %rax,(%rsi)
 6a60b18:	48 8d 55 90          	lea    -0x70(%rbp),%rdx
 6a60b1c:	48 89 02             	mov    %rax,(%rdx)
 6a60b1f:	48 8d 7d a0          	lea    -0x60(%rbp),%rdi
 6a60b23:	e8 d8 07 06 00       	call   6ac1300 <pthread_attr_getstack@plt>
 6a60b28:	41 89 c6             	mov    %eax,%r14d
 6a60b2b:	48 8d 7d a0          	lea    -0x60(%rbp),%rdi
 6a60b2f:	e8                   	.byte 0xe8
```

`6a60af6: call pthread_self@plt`; `6a60aff: mov %rax,%rdi`; `6a60b02: call
pthread_getattr_np@plt`; `6a60b07` is the return address recorded in the log.
The full register dump from the log:

```text
=== 1_8o REGS ===
rax            0x0                 0
rbx            0x7fffffffcea0      140737488342688
rcx            0xf799bda0          4154047904
rdx            0x1                 1
rsi            0x7fffffffce30      140737488342576
rdi            0x7fffffffce30      140737488342576
rbp            0x7fffffffce10      0x7fffffffce10
rsp            0x7fffffffcd80      0x7fffffffcd80
r8             0x0                 0
r9             0x0                 0
r10            0x7ffff7f9b0f0      140737353724144
r11            0x0                 0
r12            0x7fffeeb79050      140737198395472
r13            0x7ffff63ab6c0      140737324431040
r14            0x7fffffffce30      140737488342576
r15            0xf799b780          4154046336
rip            0x7ffff7a8f1eb      0x7ffff7a8f1eb <pthread_getattr_np@GLIBC_2.2.5+91>
eflags         0x10246             [ PF ZF IF RF ]
cs             0x33                51
ss             0x2b                43
ds             0x0                 0
es             0x0                 0
fs             0x0                 0
gs             0x0                 0
fs_base        0x7ffff799b780      140737347434368
gs_base        0x0                 0
```

`fs_base = 0x7ffff799b780` equals the full `pthread_t` seen at the stub entry, so
the incoming handle is glibc's own thread pointer, not a bionic pointer.

---

## 5. Stub source, real glibc signature, and `pthread_t` width

The pre-fix stub definition (from git `d070664`; the `int pid` parameter and the
`int (*)(int, void*)` forwarder are the truncation):

```text
$ git show d070664:src/android_stubs/libc_provider.cpp | grep -n -A1 'pthread_getattr_np'
596:int pthread_getattr_np(int pid, void* a) { static int (*g)(int, void*) = (int (*)(int, void*))dlsym(RTLD_DEFAULT, "pthread_getattr_np"); return g(pid, a); }
597-
```

The fixed definition (current tree):

```text
$ grep -n -A1 'pthread_getattr_np' src/android_stubs/libc_provider.cpp
596:int pthread_getattr_np(unsigned long thid, void* a) { static int (*g)(unsigned long, void*) = (int (*)(unsigned long, void*))dlsym(RTLD_DEFAULT, "pthread_getattr_np"); return g(thid, a); }
597-
```

The stub exports the symbol at `0xf7e0`:

```text
$ nm -D build/android_stubs/libc.so | grep pthread_getattr_np
000000000000f7e0 T pthread_getattr_np@@LIBC
```

The real glibc symbol (same address for both versions):

```text
$ nm -D /lib64/libc.so.6 | grep pthread_getattr_np
00000000000ef190 T pthread_getattr_np@@GLIBC_2.32
00000000000ef190 T pthread_getattr_np@GLIBC_2.2.5

$ readelf -Ws /lib64/libc.so.6 | grep pthread_getattr_np
  2832: 00000000000ef190  1153 FUNC    GLOBAL DEFAULT   24 pthread_getattr_np@@GLIBC_2.32
  2835: 00000000000ef190  1153 FUNC    GLOBAL DEFAULT   24 pthread_getattr_np@GLIBC_2.2.5
  2937: 00000000000ef190  1153 FUNC    LOCAL  DEFAULT   24 __pthread_getattr_np
  4267: 00000000000ef190  1153 FUNC    LOCAL  DEFAULT   24 __pthread_getattr_np_alias
  5322: 00000000000ef190  1153 FUNC    GLOBAL DEFAULT   24 pthread_getattr_np@@GLIBC_2.32
  7986: 00000000000ef190  1153 FUNC    GLOBAL DEFAULT   24 pthread_getattr_np@GLIBC_2.2.5
```

`pthread_t` is 64-bit on x86-64, so `int` truncates it:

```text
$ echo '#include <pthread.h>' | gcc -E -x c - | grep -m1 'typedef.*pthread_t'
typedef unsigned long int pthread_t;

$ printf '#include <pthread.h>\n#include <stdio.h>\nint main(){printf("sizeof(pthread_t)=%%zu sizeof(pthread_attr_t)=%%zu\\n",sizeof(pthread_t),sizeof(pthread_attr_t));return 0;}\n' | gcc -x c - -o /tmp/sz && /tmp/sz
sizeof(pthread_t)=8 sizeof(pthread_attr_t)=56
```

The fixed stub keeps all 64 bits: `mov %rdi,(%rsp)` and `mov (%rsp),%rdx` /
`mov %rdx,%rdi` replace the pre-fix `mov %edi,0x4(%rsp)` / `mov %edx,%edi`.

```text
Disassembly of section .text:

000000000000f7e0 <pthread_getattr_np>:
    f7e0:	0f b6 05 91 9d 00 00 	movzbl 0x9d91(%rip),%eax        # 19578 <_ZGVZ18pthread_getattr_npE1g>
    f7e7:	84 c0                	test   %al,%al
    f7e9:	74 0d                	je     f7f8 <pthread_getattr_np+0x18>
    f7eb:	ff 25 8f 9d 00 00    	jmp    *0x9d8f(%rip)        # 19580 <_ZZ18pthread_getattr_npE1g>
    f7f1:	0f 1f 80 00 00 00 00 	nopl   0x0(%rax)
    f7f8:	48 83 ec 18          	sub    $0x18,%rsp
    f7fc:	48 89 3c 24          	mov    %rdi,(%rsp)
    f800:	48 8d 3d 71 9d 00 00 	lea    0x9d71(%rip),%rdi        # 19578 <_ZGVZ18pthread_getattr_npE1g>
    f807:	48 89 74 24 08       	mov    %rsi,0x8(%rsp)
    f80c:	e8 7f a8 ff ff       	call   a090 <__cxa_guard_acquire@plt>
    f811:	48 8b 14 24          	mov    (%rsp),%rdx
    f815:	48 8b 4c 24 08       	mov    0x8(%rsp),%rcx
    f81a:	85 c0                	test   %eax,%eax
    f81c:	75 12                	jne    f830 <pthread_getattr_np+0x50>
    f81e:	48 89 ce             	mov    %rcx,%rsi
    f821:	48 89 d7             	mov    %rdx,%rdi
    f824:	48 83 c4 18          	add    $0x18,%rsp
    f828:	ff 25 52 9d 00 00    	jmp    *0x9d52(%rip)        # 19580 <_ZZ18pthread_getattr_npE1g>
    f82e:	66 90                	xchg   %ax,%ax
    f830:	48 8d 35 44 58 ff ff 	lea    -0xa7bc(%rip),%rsi        # 507b <LIBC+0x507b>
    f837:	31 ff                	xor    %edi,%edi
    f839:	e8 32 a8 ff ff       	call   a070 <dlsym@plt>
    f83e:	48                   	rex.W
    f83f:	8d                   	.byte 0x8d
```

---

## 6. Pre-call `PTHREAD_GETATTR_NP` marker series

The pre-fix marker series from the log:

```text
=== 1_8o PTHREAD_GETATTR_NP from=0x7fffeeb6f7e0 thid=0x7ffff799b780 attr=0x7fffffffce30 ret=0x7ffff5608b07 tag=stub
=== 1_8o PTHREAD_GETATTR_NP from=0x7ffff7a8f190 thid=0xf799b780 attr=0x7fffffffce30 ret=0x7ffff5608b07 tag=glibc
```

- `from=0x7fffeeb6f7e0` is the stub (`stub_base + 0xf7e0`); `from=0x7ffff7a8f190`
  is glibc (`glibc_base + 0xef190`). The stub is on the path, not bypassed.
- The stub receives `thid=0x7ffff799b780`; glibc receives `thid=0xf799b780`.
  The only code between the two markers is the stub, so the stub is where the
  upper 32 bits are lost.
- `attr=0x7fffffffce30` is identical at both hits: the attribute pointer is not
  corrupted.
- `ret=0x7ffff5608b07` is the libroblox return address (`file=0x6a60b07`), the
  instruction after `6a60b02: call pthread_getattr_np@plt`.

---

## 7. Classification

**`H1-CONFIRMED` — the stub truncated the 64-bit `pthread_t` to `int`.**

The causal chain, with adjacent markers:

1. libroblox calls `pthread_self`, then passes the result to
   `pthread_getattr_np@plt` (`6a60af6` .. `6a60b02`). The result is glibc's TCB
   pointer, `fs_base`:

   ```text
   === 1_8o PTHREAD_GETATTR_NP from=0x7fffeeb6f7e0 thid=0x7ffff799b780 attr=0x7fffffffce30 ret=0x7ffff5608b07 tag=stub
   fs_base        0x7ffff799b780      140737347434368
   ```

2. The stub's `int pid` parameter reads only `edi`; its `int (*g)(int, void*)`
   forwarder passes only 32 bits. glibc receives `0xf799b780`:

   ```text
   === 1_8o PTHREAD_GETATTR_NP from=0x7ffff7a8f190 thid=0xf799b780 attr=0x7fffffffce30 ret=0x7ffff5608b07 tag=glibc
   ```

3. glibc treats `0xf799b780` as a `pthread_t` and computes `thid + 0x620 =
   0xf799bda0`, which is unmapped. The atomic compare-exchange faults:

   ```text
   === 1_8o r15(thid)=0xf799b780 rcx(thid+0x620)=0xf799bda0
   => 0x7ffff7a8f1eb <pthread_getattr_np@GLIBC_2.2.5+91>:	lock cmpxchg %edx,(%rcx)
   ```

**H2 refuted:** the incoming handle is glibc's own `fs_base`
(`0x7ffff799b780`), not a bionic thread descriptor. The stub's own marker shows
the full value; the corruption is the width loss, not a cross-runtime handle.

**H3 refuted:** the crash happens on `thid + 0x620`, before glibc reads or writes
the attribute. `attr=0x7fffffffce30` is a valid stack address and is identical at
the stub and glibc entries; `pthread_attr_init` already succeeded at `ef1bd`.
`sizeof(pthread_attr_t)=56` is only relevant after the handle is valid.

**OTHER refuted:** the stub is the only frame between the full handle and the
truncated handle, and the fix at that exact stub removes the fault (§8.5).

---

## 8. Proposed fix, tests, and post-fix probe

### 8.1 Fix location

**Fix location (exactly one file, one function):**
`src/android_stubs/libc_provider.cpp` — `pthread_getattr_np`.

The parameter and forwarder are changed from `int` to `unsigned long`, which is
the width of glibc's `pthread_t` (`typedef unsigned long int pthread_t`). No
other stub is changed.

### 8.2 Diff

```diff
diff --git a/src/android_stubs/libc_provider.cpp b/src/android_stubs/libc_provider.cpp
index 6643754..7ab3330 100644
--- a/src/android_stubs/libc_provider.cpp
+++ b/src/android_stubs/libc_provider.cpp
@@ -593,7 +593,7 @@ int pthread_condattr_init(void* a) { static int (*g)(void*) = (int (*)(void*))dl
 
 int pthread_condattr_setclock(void* a, int c) { static int (*g)(void*, int) = (int (*)(void*, int))dlsym(RTLD_DEFAULT, "pthread_condattr_setclock"); return g(a, c); }
 
-int pthread_getattr_np(int pid, void* a) { static int (*g)(int, void*) = (int (*)(int, void*))dlsym(RTLD_DEFAULT, "pthread_getattr_np"); return g(pid, a); }
+int pthread_getattr_np(unsigned long thid, void* a) { static int (*g)(unsigned long, void*) = (int (*)(unsigned long, void*))dlsym(RTLD_DEFAULT, "pthread_getattr_np"); return g(thid, a); }
 
 int pthread_getschedparam(int t, int policy, void* param) { static int (*g)(int, int, void*) = (int (*)(int, int, void*))dlsym(RTLD_DEFAULT, "pthread_getschedparam"); return g(t, policy, param); }
 
```

### 8.3 Build inside `rbx-dev`

```text
$ cmake --build build --clean-first
[  2%] Building CXX object src/binder_shim/CMakeFiles/binder_shim.dir/binder_shim.cpp.o
[  5%] Linking CXX static library libbinder_shim.a
[  5%] Built target binder_shim
[  7%] Building CXX object src/linker_shim/CMakeFiles/linker_shim.dir/linker_shim.cpp.o
[ 10%] Linking CXX static library liblinker_shim.a
...
[ 58%] Building CXX object src/android_stubs/CMakeFiles/provider_libc.dir/libc_provider.cpp.o
[ 61%] Building CXX object src/android_stubs/CMakeFiles/provider_libc.dir/libc_provider_extra.cpp.o
[ 64%] Linking CXX shared library ../../android_stubs/libc.so
[ 64%] Built target provider_libc
...
[ 94%] Linking CXX static library librbx_offsets_core.a
[ 94%] Built target rbx_offsets_core
[ 97%] Building CXX object src/offsets/CMakeFiles/dump_offsets.dir/dump_offsets.cpp.o
[100%] Linking CXX executable dump_offsets
[100%] Built target dump_offsets
```

Full log: `recon/logs/build_1_8o.log`.

### 8.4 Tests inside `rbx-dev`

```text
Test project /var/home/xvolfic/roblox-android-executor/build
    Start 1: extract_recon_selftest
1/6 Test #1: extract_recon_selftest ...........   Passed    0.25 sec
    Start 2: launcher_smoke_test
2/6 Test #2: launcher_smoke_test ..............   Passed    1.04 sec
    Start 3: offset_dumper_smoke_test
3/6 Test #3: offset_dumper_smoke_test .........   Passed    0.51 sec
    Start 4: gles_stub_test
4/6 Test #4: gles_stub_test ...................   Passed    0.18 sec
    Start 5: unpack_relocs_test
5/6 Test #5: unpack_relocs_test ...............   Passed    6.60 sec
    Start 6: flags_check
6/6 Test #6: flags_check ......................   Passed    0.29 sec

100% tests passed out of 6

Total Test time (real) =   8.88 sec
```

`100% tests passed out of 6` inside `rbx-dev`. Full log:
`recon/logs/ctest_1_8o.log`.

### 8.5 Builder post-fix probe (candidate; verifier must rerun)

`recon/logs/probe_1_8o_after.log` is the builder's rerun of the same
`probe_1_8o.gdb` against the fixed build. It is **not** the verifier's reprobe and
does not stamp PASSED.

The truncation is gone: both the stub and glibc receive the full handle.

```text
=== 1_8o PTHREAD_GETATTR_NP from=0x7fffeeb6f7e0 thid=0x7ffff799b780 attr=0x7fffffffce30 ret=0x7ffff5608b07 tag=stub
=== 1_8o PTHREAD_GETATTR_NP from=0x7ffff7a8f190 thid=0x7ffff799b780 attr=0x7fffffffce30 ret=0x7ffff5608b07 tag=glibc
```

`pthread_getattr_np` now returns, and the process continues past the former
`0xef1eb` fault. The next stop is a **different** wall: `SIGSEGV` in glibc
`fflush+167` at `mov 0x8(%rdi),%rax` with `rdi=0` (a NULL `FILE*`):

```text
Program received signal SIGSEGV, Segmentation fault.
0x00007ffff7a77527 in fflush () from /usr/lib64/libc.so.6
=== 1_8o RIP = 0x7ffff7a77527 RIP-BASE = 0x8ecf527
=== 1_8o glibc-vaddr RIP-glibc_base = 0xd7527
=== 1_8o x/12i rip-24 ===
   0x7ffff7a7751e <fflush+158>:	mov    %fs:0x10,%rdx
=> 0x7ffff7a77527 <fflush+167>:	mov    0x8(%rdi),%rax
```

That stop is out of scope for 1.8o; it is not the `pthread_getattr_np` fault this
gate diagnosed. Full post-fix log:

```text

This GDB supports auto-downloading debuginfo from the following URLs:
  <ima:enforcing>
  <https://debuginfod.fedoraproject.org/>
  <ima:ignore>
Enable debuginfod for this session? (y or [n]) [answered N; input not from terminal]
Debuginfod has been disabled.
To make this setting permanent, add 'set debuginfod enabled off' to .gdbinit.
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
=== 1_8o BASE = 0x7fffeeba8000
=== 1_8o SOLIB stub_base=0x7fffeeb60000 glibc_base=0x7ffff79a0000
[liblog] W JNIMain: Failed to find LoggingProtocol class, process timestamps will be inaccurate. Check proguard config.
=== 1_8o PTHREAD_GETATTR_NP from=0x7fffeeb6f7e0 thid=0x7ffff799b780 attr=0x7fffffffce30 ret=0x7ffff5608b07 tag=stub
=== 1_8o PTHREAD_GETATTR_NP from=0x7ffff7a8f190 thid=0x7ffff799b780 attr=0x7fffffffce30 ret=0x7ffff5608b07 tag=glibc
[liblog] W JNIMain: DeviceStaticParams is null.
[liblog] E rbx.jni: cant find class com/roblox/engine/jni/video/MediaCodecInfoUtils

Program received signal SIGSEGV, Segmentation fault.
0x00007ffff7a77527 in fflush () from /usr/lib64/libc.so.6
=== 1_8o AT-STOP ===
=== 1_8o RIP = 0x7ffff7a77527 RIP-BASE = 0x8ecf527
=== 1_8o glibc-vaddr RIP-glibc_base = 0xd7527
=== 1_8o rdi=0x0 rsi=0x0 rax=0x7ffff7b9c0a0 rbx=0x7fffeeb79f58
=== 1_8o r15(thid)=0x7fffffffd208 rcx(thid+0x620)=0x7fffffffd0e0
=== 1_8o stub_base=0x7fffeeb60000 glibc_base=0x7ffff79a0000
=== 1_8o RET-ADDR-at-rsp = 0x7fffffffd240
No symbol matches *(unsigned long*)($rsp).
=== 1_8o RETURN-ADDR-at-rbp+8 = 0x7ffff17d39d8 file=0x2c2b9d8
No symbol matches *(unsigned long*)($rbp+8).
=== 1_8o x/12i rip-24 ===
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
=== 1_8o REGS ===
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
=== 1_8o BT ===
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

## 9. Deliverables checklist

- [x] `recon/logs/probe_1_8o.gdb` committed
- [x] `recon/logs/probe_1_8o.log` committed (with `=== 1_8o BASE`)
- [x] `docs/PHASE_1_8O_GATE.md` with §1–§8 pastes and adjacent markers
- [x] classification `H1-CONFIRMED` stated once
- [x] fix file + function named; diff pasted
- [x] `100% tests passed out of 6` pasted from `rbx-dev`
- [ ] verifier's reprobe pasted (to be filled by the verifier, not Builder)
