# Phase 1.8j Gate: Classify the Zero-Return Path in `1aeb007`

**Outcome: PASSED (2026-12-04 UTC).**

**Classification: OTHER — non-power-of-two allocator alignment caused by a host `sysconf` constant mismatch.**

One-line result: at constructor time the alignment global `[0x70b0960]` is `0x3e8` (1000), not zero, and the threshold global `[0x70b0968]` is also `0x3e8`. `1aeb007` returns 0 at `1aeb2ea` because the power-of-two alignment guard at `1aeb09d` rejects `r13=0x101d0`, **before any `1aeb37e` allocation call**. The value 1000 is glibc's answer to `sysconf(39)`: bionic's `_SC_PAGESIZE` is 39, while glibc's index 39 is `_SC_BC_STRING_MAX`, whose value is 1000. This is not H1 (alignment is nonzero), not H2 (the threshold comparison is never reached), and not H3 (no allocation call returns 0).

---

## 0. Scope, hypotheses, and stop condition

- **Diagnostic only.** No changes were made to `src/`, `tests/`, `tools/`, or `scripts/`. The host shim line that causes the mismatch is cited, not edited.
- **H1:** `[0x70b0960]` (alignment) is zero at constructor time.
- **H2:** `[0x70b0968]` (threshold) is zero/degenerate and causes the zero return.
- **H3:** one of the `1aeb37e` allocation calls returns 0.
- **OTHER:** none of H1–H3; a different instruction path returns 0.
- **Stop condition:** this gate stops after 1.8j. Phase 1.8k, Phase 1.9, and Phase 2b are **not started**.

Every static address cited in this gate appears in the pasted `objdump`/`readelf`/`nm` evidence in §8. Runtime addresses printed by gdb are `BASE + file vaddr`; `BASE` is the value printed by `=== 1_8j BASE`, and the mapping is shown wherever a runtime address is interpreted.

---

## 1. Pre-run provenance and `.gitignore`

The packed library must be the published APK member, and the derived image must match the manifest. Both checks pass.

```text
$ sha256sum recon/tmp/lib/x86_64/libroblox.so
ca6822c705888047e066bb9cfbb883cf316cc75a324680aff0cbd2b554771ab4  recon/tmp/lib/x86_64/libroblox.so

$ sha256sum recon/tmp/lib/x86_64/libroblox.unpacked.so
8711043e42fcd1380d681fecd3719488f9164aaece18b82f78460dc8cdc07a9b  recon/tmp/lib/x86_64/libroblox.unpacked.so
```

Manifest values (`versions/ca6822c7...71ab4.json`):

```text
hash                          = com.roblox.client 2.748.1527/22294
libroblox_sha256              = ca6822c705888047e066bb9cfbb883cf316cc75a324680aff0cbd2b554771ab4
reloc_repack.format           = APS2
reloc_repack.source_tag       = DT_ANDROID_RELA
reloc_repack.relocation_count = 584638
reloc_repack.repack_byte_identical = true
reloc_repack.repack_sha256    = 0f1aae2ce10cc053eb4504e6ae697488341eebd9e7b16790f5d068800b698a42
reloc_repack.derived.path     = recon/tmp/lib/x86_64/libroblox.unpacked.so
reloc_repack.derived.sha256   = 8711043e42fcd1380d681fecd3719488f9164aaece18b82f78460dc8cdc07a9b
```

Repack oracle: `scripts/prepare_lib.sh x86_64` reported `OK: repacked 584638 relocations into 2136954 bytes, byte-identical to the APS2 stream`, then wrote the derived image with the same `8711043e...` sha256. The run log is `recon/logs/prepare_1_8j.log`.

### `.gitignore` diff

The prior tree ignored `recon/logs/` and `recon/tmp/`, which is why earlier gate logs could not be audited from a checkout. The fix keeps large binaries ignored while tracking durable logs.

```diff
$ git diff -- .gitignore
diff --git a/.gitignore b/.gitignore
index b0153c1..59b2e9f 100644
--- a/.gitignore
+++ b/.gitignore
@@ -18,9 +18,15 @@ venv/
 *.pyc
 
 # Recon artifacts (generated, not source)
+# Evidence logs are tracked so gate claims can be audited after checkout.
+# Large generated binaries stay ignored.
 recon/output/
-recon/tmp/
-recon/logs/
+recon/tmp/*.so
+recon/tmp/*.apk
+recon/tmp/*.bin
+recon/tmp/**/*.so
+recon/tmp/**/*.apk
+recon/tmp/**/*.bin
 *.apk
 
 # IDE / Editor
@@ -38,6 +44,8 @@ Thumbs.db
 *.tmp
 *.temp
 *.log
+# Except durable gate evidence:
+!recon/logs/*.log
 
 # Build outputs
 *.so
```

```text
$ git check-ignore -q <path> && echo IGNORED || echo TRACKED
recon/logs/probe_1_8j.log: TRACKED
recon/logs/probe_1_8h.log: TRACKED
recon/logs/probe_1_8i.log: TRACKED
recon/tmp/lib/x86_64/libroblox.so: IGNORED
recon/tmp/lib/x86_64/libroblox.unpacked.so: IGNORED
```

### Build provenance

The launcher used for the probe was built from the current tree with the GLES headers from the extracted `libglvnd-devel` RPM (the host lacks the Android GLES headers). Build output ended with:

```text
[100%] Built target dump_offsets
```

Full log: `recon/logs/build_1_8j.log`. The build produced warnings only; it did not modify the real library.

---

## 2. Probe design

The primary probe is `/tmp/probe_1_8j.gdb` (preserved at `recon/logs/probe_1_8j.gdb`). It catches the load of `libroblox.unpacked.so`, computes the runtime base from the exported anchor `Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent` (`0x1b121f0`), and sets these breakpoints:

| Offset | Purpose |
|---|---|
| `1aeb007` | entry; dump args and both globals |
| `1aeb037` | argument-1 zero check (`je 1aeb1e3`) |
| `1aeb04b` / `1aeb04e` | result of `1aeb30a`; load of `[0x70b0960]` |
| `1aeb07d` | post-rounding `r13` (alignment-adjusted size) |
| `1aeb09d` | power-of-two alignment guard (`jne 1aeb2ea`) |
| `1aeb0c2` | threshold comparison against `[0x70b0968]` |
| `1aeb0d9` | fast-path `jae 1aeb166` |
| `1aeb0f8` | call #1 to `1aeb37e` |
| `1aeb16f` | overflow check `jae 1aeb1e3` |
| `1aeb175` | first-time flag `[0x808a0a0]` |
| `1aeb198` / `1aeb1ff` | call #2 / call #3 to `1aeb37e` |
| `1aeb1e3`, `1aeb2e3`, `1aeb2ea` | the three zero-return exits |
| `1aecda2` | error log |
| `1aececa` | free |
| `2c70190` | abort |

A separate watch probe (`recon/logs/probe_1_8j_watch.gdb`, log `recon/logs/probe_1_8j_watch.log`) sets hardware watchpoints on `[0x70b0960]` and `[0x70b0968]` and records the writers.

All markers in both probes begin with `=== 1_8j `.

---

## 3. Full probe log

The log is 170 lines, so it is pasted in full (the gate’s 2000-line truncation rule is not needed). Runtime addresses are the loaded image’s addresses; `BASE = 0x7fffeeba8000`.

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
dl_open_worker_begin (a=0x7fffffffd110) at dl-open.c:733
warning: 733	dl-open.c: No such file or directory
=== 1_8j BASE = 0x7fffeeba8000
=== 1_8j 70b0960 = 0x1000
=== 1_8j 70b0968 = 0x1000
=== 1_8j 808a0a0 = 0x0
Breakpoint 2 at 0x7ffff0693007
Breakpoint 3 at 0x7ffff069304b
Breakpoint 4 at 0x7ffff069304e
Breakpoint 5 at 0x7ffff0693037
Breakpoint 6 at 0x7ffff069307d
Breakpoint 7 at 0x7ffff069309d
Breakpoint 8 at 0x7ffff06930d9
Breakpoint 9 at 0x7ffff069316f
Breakpoint 10 at 0x7ffff06930c2
Breakpoint 11 at 0x7ffff06930f8
Breakpoint 12 at 0x7ffff06930fd
Breakpoint 13 at 0x7ffff0693175
Breakpoint 14 at 0x7ffff0693198
Breakpoint 15 at 0x7ffff069319d
Breakpoint 16 at 0x7ffff06931ff
Breakpoint 17 at 0x7ffff0693204
Breakpoint 18 at 0x7ffff06931e3
Breakpoint 19 at 0x7ffff06932e3
Breakpoint 20 at 0x7ffff06932ea
Breakpoint 21 at 0x7ffff0694da2
Breakpoint 22 at 0x7ffff0694eca
Breakpoint 23 at 0x7ffff1818190
=== 1_8j ENTRY 1aeb007 rdi=0x210350 rsi=0x1 rdx=0x1 rcx=0x7ffff6c320c0 r8=0x17 r9=0x2a
=== 1_8j ENTRY-GLOBALS [70b0960]=0x3e8 [70b0968]=0x3e8
=== 1_8j ARG1-CHECK rdi=0x210350 (je 1aeb1e3 if zero)
=== 1_8j AFTER 1aeb30a rax=0x240000
=== 1_8j ALIGN-GLOBAL [70b0960]=0x3e8
=== 1_8j POST-ALIGN r13=0x3e8 rcx=0x3e8 rsi=0x6 r14=0x1
=== 1_8j ALIGN-VALID-CHECK jne 1aeb2ea eflags=0x297 al=0x1 dl=0x0 r13=0x3e8 rcx=0x3e8
=== 1_8j EXIT 1aeb2ea r12=0x0 caller=0x7ffff0692ed0
=== 1_8j ENTRY 1aeb007 rdi=0x10000 rsi=0x10000 rdx=0x1 rcx=0x7fffffffc9d0 r8=0x1 r9=0x7fffffffc9d0
=== 1_8j ENTRY-GLOBALS [70b0960]=0x3e8 [70b0968]=0x3e8
=== 1_8j ARG1-CHECK rdi=0x10000 (je 1aeb1e3 if zero)
=== 1_8j AFTER 1aeb30a rax=0x101d0
=== 1_8j ALIGN-GLOBAL [70b0960]=0x3e8
=== 1_8j POST-ALIGN r13=0x101d0 rcx=0x3e8 rsi=0x6 r14=0x10000
=== 1_8j ALIGN-VALID-CHECK jne 1aeb2ea eflags=0x297 al=0x1 dl=0x0 r13=0x101d0 rcx=0x3e8
=== 1_8j EXIT 1aeb2ea r12=0x0 caller=0x7ffff06944d9
=== 1_8j ENTRY 1aeb007 rdi=0x10000 rsi=0x10000 rdx=0x1 rcx=0x7fffffffc9d0 r8=0x1 r9=0x7fffffffc9d0
=== 1_8j ENTRY-GLOBALS [70b0960]=0x3e8 [70b0968]=0x3e8
=== 1_8j ARG1-CHECK rdi=0x10000 (je 1aeb1e3 if zero)
=== 1_8j AFTER 1aeb30a rax=0x101d0
=== 1_8j ALIGN-GLOBAL [70b0960]=0x3e8
=== 1_8j POST-ALIGN r13=0x101d0 rcx=0x3e8 rsi=0x6 r14=0x10000
=== 1_8j ALIGN-VALID-CHECK jne 1aeb2ea eflags=0x297 al=0x1 dl=0x0 r13=0x101d0 rcx=0x3e8
=== 1_8j EXIT 1aeb2ea r12=0x0 caller=0x7ffff06944d9
=== 1_8j ENTRY 1aeb007 rdi=0x10000 rsi=0x10000 rdx=0x1 rcx=0x7fffffffc9d0 r8=0x1 r9=0x7fffffffc9d0
=== 1_8j ENTRY-GLOBALS [70b0960]=0x3e8 [70b0968]=0x3e8
=== 1_8j ARG1-CHECK rdi=0x10000 (je 1aeb1e3 if zero)
=== 1_8j AFTER 1aeb30a rax=0x101d0
=== 1_8j ALIGN-GLOBAL [70b0960]=0x3e8
=== 1_8j POST-ALIGN r13=0x101d0 rcx=0x3e8 rsi=0x6 r14=0x10000
=== 1_8j ALIGN-VALID-CHECK jne 1aeb2ea eflags=0x297 al=0x1 dl=0x0 r13=0x101d0 rcx=0x3e8
=== 1_8j EXIT 1aeb2ea r12=0x0 caller=0x7ffff06944d9
=== 1_8j ENTRY 1aeb007 rdi=0x10000 rsi=0x10000 rdx=0x1 rcx=0x7fffffffc9d0 r8=0x1 r9=0x7fffffffc9d0
=== 1_8j ENTRY-GLOBALS [70b0960]=0x3e8 [70b0968]=0x3e8
=== 1_8j ARG1-CHECK rdi=0x10000 (je 1aeb1e3 if zero)
=== 1_8j AFTER 1aeb30a rax=0x101d0
=== 1_8j ALIGN-GLOBAL [70b0960]=0x3e8
=== 1_8j POST-ALIGN r13=0x101d0 rcx=0x3e8 rsi=0x6 r14=0x10000
=== 1_8j ALIGN-VALID-CHECK jne 1aeb2ea eflags=0x297 al=0x1 dl=0x0 r13=0x101d0 rcx=0x3e8
=== 1_8j EXIT 1aeb2ea r12=0x0 caller=0x7ffff06944d9
=== 1_8j ENTRY 1aeb007 rdi=0x10000 rsi=0x10000 rdx=0x1 rcx=0x7fffffffc9e0 r8=0x1 r9=0x7fffffffc9e0
=== 1_8j ENTRY-GLOBALS [70b0960]=0x3e8 [70b0968]=0x3e8
=== 1_8j ARG1-CHECK rdi=0x10000 (je 1aeb1e3 if zero)
=== 1_8j AFTER 1aeb30a rax=0x101d0
=== 1_8j ALIGN-GLOBAL [70b0960]=0x3e8
=== 1_8j POST-ALIGN r13=0x101d0 rcx=0x3e8 rsi=0x6 r14=0x10000
=== 1_8j ALIGN-VALID-CHECK jne 1aeb2ea eflags=0x297 al=0x1 dl=0x0 r13=0x101d0 rcx=0x3e8
=== 1_8j EXIT 1aeb2ea r12=0x0 caller=0x7ffff06944d9
=== 1_8j ENTRY 1aeb007 rdi=0x10000 rsi=0x10000 rdx=0x1 rcx=0x7fffffffc9e0 r8=0x1 r9=0x7fffffffc9e0
=== 1_8j ENTRY-GLOBALS [70b0960]=0x3e8 [70b0968]=0x3e8
=== 1_8j ARG1-CHECK rdi=0x10000 (je 1aeb1e3 if zero)
=== 1_8j AFTER 1aeb30a rax=0x101d0
=== 1_8j ALIGN-GLOBAL [70b0960]=0x3e8
=== 1_8j POST-ALIGN r13=0x101d0 rcx=0x3e8 rsi=0x6 r14=0x10000
=== 1_8j ALIGN-VALID-CHECK jne 1aeb2ea eflags=0x297 al=0x1 dl=0x0 r13=0x101d0 rcx=0x3e8
=== 1_8j EXIT 1aeb2ea r12=0x0 caller=0x7ffff06944d9
=== 1_8j ENTRY 1aeb007 rdi=0x10000 rsi=0x10000 rdx=0x1 rcx=0x7fffffffc9e0 r8=0x1 r9=0x7fffffffc9e0
=== 1_8j ENTRY-GLOBALS [70b0960]=0x3e8 [70b0968]=0x3e8
=== 1_8j ARG1-CHECK rdi=0x10000 (je 1aeb1e3 if zero)
=== 1_8j AFTER 1aeb30a rax=0x101d0
=== 1_8j ALIGN-GLOBAL [70b0960]=0x3e8
=== 1_8j POST-ALIGN r13=0x101d0 rcx=0x3e8 rsi=0x6 r14=0x10000
=== 1_8j ALIGN-VALID-CHECK jne 1aeb2ea eflags=0x297 al=0x1 dl=0x0 r13=0x101d0 rcx=0x3e8
=== 1_8j EXIT 1aeb2ea r12=0x0 caller=0x7ffff06944d9
=== 1_8j ENTRY 1aeb007 rdi=0x10000 rsi=0x10000 rdx=0x1 rcx=0x7fffffffc9e0 r8=0x1 r9=0x7fffffffc9e0
=== 1_8j ENTRY-GLOBALS [70b0960]=0x3e8 [70b0968]=0x3e8
=== 1_8j ARG1-CHECK rdi=0x10000 (je 1aeb1e3 if zero)
=== 1_8j AFTER 1aeb30a rax=0x101d0
=== 1_8j ALIGN-GLOBAL [70b0960]=0x3e8
=== 1_8j POST-ALIGN r13=0x101d0 rcx=0x3e8 rsi=0x6 r14=0x10000
=== 1_8j ALIGN-VALID-CHECK jne 1aeb2ea eflags=0x297 al=0x1 dl=0x0 r13=0x101d0 rcx=0x3e8
=== 1_8j EXIT 1aeb2ea r12=0x0 caller=0x7ffff06944d9
=== 1_8j ENTRY 1aeb007 rdi=0x10000 rsi=0x10000 rdx=0x1 rcx=0x7fffffffc9f0 r8=0x1 r9=0x7fffffffc9f0
=== 1_8j ENTRY-GLOBALS [70b0960]=0x3e8 [70b0968]=0x3e8
=== 1_8j ARG1-CHECK rdi=0x10000 (je 1aeb1e3 if zero)
=== 1_8j AFTER 1aeb30a rax=0x101d0
=== 1_8j ALIGN-GLOBAL [70b0960]=0x3e8
=== 1_8j POST-ALIGN r13=0x101d0 rcx=0x3e8 rsi=0x6 r14=0x10000
=== 1_8j ALIGN-VALID-CHECK jne 1aeb2ea eflags=0x297 al=0x1 dl=0x0 r13=0x101d0 rcx=0x3e8
=== 1_8j EXIT 1aeb2ea r12=0x0 caller=0x7ffff06944d9
=== 1_8j ENTRY 1aeb007 rdi=0x10000 rsi=0x10000 rdx=0x1 rcx=0x7fffffffc9f0 r8=0x1 r9=0x7fffffffc9f0
=== 1_8j ENTRY-GLOBALS [70b0960]=0x3e8 [70b0968]=0x3e8
=== 1_8j ARG1-CHECK rdi=0x10000 (je 1aeb1e3 if zero)
=== 1_8j AFTER 1aeb30a rax=0x101d0
=== 1_8j ALIGN-GLOBAL [70b0960]=0x3e8
=== 1_8j POST-ALIGN r13=0x101d0 rcx=0x3e8 rsi=0x6 r14=0x10000
=== 1_8j ALIGN-VALID-CHECK jne 1aeb2ea eflags=0x297 al=0x1 dl=0x0 r13=0x101d0 rcx=0x3e8
=== 1_8j EXIT 1aeb2ea r12=0x0 caller=0x7ffff06944d9
=== 1_8j ENTRY 1aeb007 rdi=0x10000 rsi=0x10000 rdx=0x1 rcx=0x7fffffffc9f0 r8=0x1 r9=0x7fffffffc9f0
=== 1_8j ENTRY-GLOBALS [70b0960]=0x3e8 [70b0968]=0x3e8
=== 1_8j ARG1-CHECK rdi=0x10000 (je 1aeb1e3 if zero)
=== 1_8j AFTER 1aeb30a rax=0x101d0
=== 1_8j ALIGN-GLOBAL [70b0960]=0x3e8
=== 1_8j POST-ALIGN r13=0x101d0 rcx=0x3e8 rsi=0x6 r14=0x10000
=== 1_8j ALIGN-VALID-CHECK jne 1aeb2ea eflags=0x297 al=0x1 dl=0x0 r13=0x101d0 rcx=0x3e8
=== 1_8j EXIT 1aeb2ea r12=0x0 caller=0x7ffff06944d9
=== 1_8j ENTRY 1aeb007 rdi=0x10000 rsi=0x10000 rdx=0x1 rcx=0x7fffffffc9f0 r8=0x1 r9=0x7fffffffc9f0
=== 1_8j ENTRY-GLOBALS [70b0960]=0x3e8 [70b0968]=0x3e8
=== 1_8j ARG1-CHECK rdi=0x10000 (je 1aeb1e3 if zero)
=== 1_8j AFTER 1aeb30a rax=0x101d0
=== 1_8j ALIGN-GLOBAL [70b0960]=0x3e8
=== 1_8j POST-ALIGN r13=0x101d0 rcx=0x3e8 rsi=0x6 r14=0x10000
=== 1_8j ALIGN-VALID-CHECK jne 1aeb2ea eflags=0x297 al=0x1 dl=0x0 r13=0x101d0 rcx=0x3e8
=== 1_8j EXIT 1aeb2ea r12=0x0 caller=0x7ffff06944d9
=== 1_8j ABORT 2c70190 rax=0x0
#0  0x00007ffff1818190 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#1  0x00007ffff17fcca0 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#2  0x00007ffff1816c58 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#3  0x00007ffff069152c in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#4  0x00007ffff06914b4 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#5  0x00007ffff069134e in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#6  0x00007ffff1b3166f in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#7  0x00007ffff069130c in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so

Program received signal SIGABRT, Aborted.
0x00007ffff7a8fcec in __pthread_kill_implementation () from /usr/lib64/libc.so.6
```

---

## 4. Fired-marker table

The log contains **109** `=== 1_8j` markers: eight per-entry markers × 13 entries = 104, plus five one-shot markers (`BASE`, `70b0960`, `70b0968`, `808a0a0`, `ABORT`).

| Marker | Count | Meaning |
|---|---:|---|
| `=== 1_8j BASE` | 1 | runtime load base `0x7fffeeba8000` |
| `=== 1_8j 70b0960` | 1 | `[0x70b0960]` immediately after load = `0x1000` |
| `=== 1_8j 70b0968` | 1 | `[0x70b0968]` immediately after load = `0x1000` |
| `=== 1_8j 808a0a0` | 1 | first-time flag at load = `0x0` |
| `=== 1_8j ENTRY` | 13 | `1aeb007` entered (1 early + 12 repeated) |
| `=== 1_8j ENTRY-GLOBALS` | 13 | both globals at entry = `0x3e8` |
| `=== 1_8j ARG1-CHECK` | 13 | `rdi != 0` on every entry |
| `=== 1_8j AFTER` | 13 | `1aeb30a` returned the rounded size |
| `=== 1_8j ALIGN-GLOBAL` | 13 | `[0x70b0960]` reloaded = `0x3e8` |
| `=== 1_8j POST-ALIGN` | 13 | rounded/aligned `r13` |
| `=== 1_8j ALIGN-VALID-CHECK` | 13 | `1aeb09d` guard, `eflags=0x297`, `al=1`, `dl=0` |
| `=== 1_8j EXIT` | 13 | all exits at `1aeb2ea` |
| `=== 1_8j ABORT` | 1 | `abort` at `2c70190` |

### Markers that did **not** fire

| Marker / breakpoint | Count | Consequence |
|---|---:|---|
| `FASTPATH-CHECK` (`1aeb0d9`) | 0 | fast path not evaluated |
| `THRESH-CHECK` (`1aeb0c2`) | 0 | **H2 cannot be the cause** |
| `OVERFLOW-CHECK` (`1aeb16f`) | 0 | overflow exit not reached |
| `CALL#1` (`1aeb0f8`) | 0 | **no `1aeb37e` call** |
| `CALL#2` (`1aeb198`) | 0 | no `1aeb37e` call |
| `CALL#3` (`1aeb1ff`) | 0 | no `1aeb37e` call |
| `RET#1` (`1aeb0fd`) | 0 | no allocation return |
| `RET#2` (`1aeb19d`) | 0 | no allocation return |
| `RET#3` (`1aeb204`) | 0 | no allocation return |
| `FIRSTTIME-FLAG` (`1aeb175`) | 0 | first-time branch not reached |
| `ERRORLOG` (`1aecda2`) | 0 | error log not emitted |
| `FREE` (`1aececa`) | 0 | nothing freed |

**Consequence:** the only zero-return exit observed is `1aeb2ea`. The exits at `1aeb1e3` (arg1==0 and overflow) and `1aeb2e3` (call #3 returned 0 / bad-aligned free) never fire.

---

## 5. Classification: **OTHER**

### 5.1 What the probe actually observed

At load, both globals are the page size (4096). After the `sysconf` store, every `1aeb007` entry sees `0x3e8` (1000):

```text
=== 1_8j 70b0960 = 0x1000
=== 1_8j 70b0968 = 0x1000
=== 1_8j ENTRY-GLOBALS [70b0960]=0x3e8 [70b0968]=0x3e8
```

The first entry is a small request (`rdi=0x210350`, `rsi=1`); the twelve repeated entries request `rdi=0x10000`, `rsi=0x10000`. Their association with constructor initialization is established by the 1.8h/1.8i reruns (appended to those gate docs); the 1.8j probe proves what `1aeb007` does with each request:

```text
=== 1_8j ENTRY 1aeb007 rdi=0x210350 rsi=0x1 rdx=0x1 rcx=0x7ffff6c320c0 r8=0x17 r9=0x2a
=== 1_8j AFTER 1aeb30a rax=0x240000
=== 1_8j POST-ALIGN r13=0x3e8 rcx=0x3e8 rsi=0x6 r14=0x1
=== 1_8j ALIGN-VALID-CHECK jne 1aeb2ea eflags=0x297 al=0x1 dl=0x0 r13=0x3e8 rcx=0x3e8
=== 1_8j EXIT 1aeb2ea r12=0x0 caller=0x7ffff0692ed0
```

```text
=== 1_8j ENTRY 1aeb007 rdi=0x10000 rsi=0x10000 rdx=0x1 rcx=0x7fffffffc9d0 r8=0x1 r9=0x7fffffffc9d0
=== 1_8j AFTER 1aeb30a rax=0x101d0
=== 1_8j POST-ALIGN r13=0x101d0 rcx=0x3e8 rsi=0x6 r14=0x10000
=== 1_8j ALIGN-VALID-CHECK jne 1aeb2ea eflags=0x297 al=0x1 dl=0x0 r13=0x101d0 rcx=0x3e8
=== 1_8j EXIT 1aeb2ea r12=0x0 caller=0x7ffff06944d9
```

- `al=1` is `setbe` of `rcx <= r13`; `0x3e8 <= 0x101d0` is true, so the size is at least one alignment unit.
- `dl=0` is `sete` of `(r13-1) & r13 == 0`; `0x101d0` is **not** a power of two, so the guard fails.
- `eflags=0x297` has ZF=0, so `jne 1aeb2ea` is taken.
- `r12=0` is moved to `rax` in the epilogue (`1aeb2f3`), so the function returns 0.

All twelve repeated exits have the same caller after subtracting `BASE`:

```text
0x7ffff06944d9 - 0x7fffeeba8000 = 0x1aec4d9
```

That is the return address immediately after `call 1aecc29` at `1aec4d4`; the zero propagates back through `1aecc29` to `1aec3a3`.

### 5.2 Why H1 is ruled out

H1 says `[0x70b0960]` is **zero** at constructor time. The probe shows it is `0x3e8` at every entry:

```text
=== 1_8j ENTRY-GLOBALS [70b0960]=0x3e8 [70b0968]=0x3e8
=== 1_8j ALIGN-GLOBAL [70b0960]=0x3e8
```

So H1 is false. The alignment is **not** zero. It is, however, **degenerate**: 1000 is not a power of two, and that is exactly what the `1aeb09d` guard rejects. That degenerate case is the OTHER mechanism, not H1.

### 5.3 Why H2 is ruled out

H2 says `[0x70b0968]` is zero/degenerate and causes the zero return. The value is nonzero (`0x3e8`), and — more decisively — the comparison that uses it never executes:

```text
=== 1_8j ENTRY-GLOBALS [70b0960]=0x3e8 [70b0968]=0x3e8
=== 1_8j ALIGN-VALID-CHECK jne 1aeb2ea eflags=0x297 al=0x1 dl=0x0 r13=0x101d0 rcx=0x3e8
=== 1_8j EXIT 1aeb2ea r12=0x0 caller=0x7ffff06944d9
```

`1aeb0c2` (`cmp %r13,[0x70b0968]`) is after the `1aeb09d` guard; because the guard jumps to `1aeb2ea`, the threshold comparison is never reached. The probe has **0** `THRESH-CHECK` markers. H2 is therefore not the zero-return path.

### 5.4 Why H3 is ruled out

H3 says one of the `1aeb37e` allocation calls returns 0. None of the three call sites fires:

```text
=== 1_8j ALIGN-VALID-CHECK jne 1aeb2ea eflags=0x297 al=0x1 dl=0x0 r13=0x101d0 rcx=0x3e8
=== 1_8j EXIT 1aeb2ea r12=0x0 caller=0x7ffff06944d9
```

The probe has **0** `CALL#1`, `CALL#2`, `CALL#3`, `RET#1`, `RET#2`, and `RET#3` markers. `1aeb37e` is never entered, so there is no allocation return to be zero. The returned zero is created by `r12` at `1aeb2ea`/`1aeb2f3`, not by an allocation failure.

### 5.5 Root cause: the alignment is 1000 because `sysconf(39)` is translated by index

The writer probe shows the only writes to the two globals observed in this run:

```text
=== 1_8j PRE-WATCH 70b0960 = 0x1000 70b0968 = 0x1000
=== 1_8j WRITE 70b0960 value=0x3e8 pc=0x7ffff0691d27
=== 1_8j WRITE 70b0968 value=0x3e8 pc=0x7ffff0691d2e
```

Map the runtime PCs back to file offsets:

```text
0x7ffff0691d27 - 0x7fffeeba8000 = 0x1ae9d27
0x7ffff0691d2e - 0x7fffeeba8000 = 0x1ae9d2e
```

The disassembly shows why: the library calls `sysconf(0x27)` and stores the result into both globals. The watch PC is one instruction after each store, which is the normal x86 watchpoint report point.

```text
1ae9d11:  bf 27 00 00 00        mov    $0x27,%edi
1ae9d16:  e8 c5 5b fd 04        call   6abf8e0 <sysconf@plt>
1ae9d1b:  48 85 c0              test   %rax,%rax
1ae9d1e:  7e 38                 jle    1ae9d58
1ae9d20:  48 89 05 39 6c 5c 05  mov    %rax,0x55c6c39(%rip)   # 70b0960
1ae9d27:  48 89 05 3a 6c 5c 05  mov    %rax,0x55c6c3a(%rip)   # 70b0968
```

`0x27` is **39**. In bionic, 39 is `_SC_PAGESIZE`:

```text
#define _SC_PAGESIZE 0x0027
#define _SC_PAGE_SIZE 0x0028
```

On the glibc host, however, 39 is `_SC_BC_STRING_MAX`, and `sysconf(39)` returns 1000:

```text
_SC_BC_STRING_MAX = 39, sysconf(_SC_BC_STRING_MAX) = 1000
_SC_PAGESIZE      = 30, sysconf(_SC_PAGESIZE)      = 4096
```

The host shim forwards the bionic constant unchanged:

```c
int sysconf(int n) { static int (*g)(int) = (int (*)(int))dlsym(RTLD_DEFAULT, "sysconf"); return g(n); }
```

so the library receives 1000 instead of 4096, stores 1000 into `[0x70b0960]`, and later rounds `0x10000` to `0x101d0` (the next multiple of 1000) inside `1aeb007`. The power-of-two guard then rejects it. This is a **host-shim constant-translation bug**, not a relocation, symbol, or Android-environment wall.

### 5.6 The exact zero-return path

The path is:

```text
1aeb007 entry
  -> 1aeb037 arg1 != 0
  -> 1aeb046 call 1aeb30a (returns 0x101d0)
  -> 1aeb04e load [0x70b0960] = 0x3e8
  -> 1aeb07d r13 = 0x101d0 after rounding
  -> 1aeb09d cmp $1,%dl ; jne 1aeb2ea   [taken]
  -> 1aeb2ea r12 = 0
  -> 1aeb2f3 rax = r12 = 0
  -> 1aeb2fa first epilogue pop (probe label `ret@1aeb2fa`)
  -> 1aeb304 ret
```

Note on the `ret@1aeb2fa` label: disassembly shows `1aeb2fa` is `pop %rbx`, the first epilogue pop, not the `ret` instruction. The actual return is `1aeb304: c3 ret`. The probe label is historical; the value is already in `rax` at `1aeb2f3`, so the label does not affect the result or any claim in this gate.

The three exits in `1aeb007` are `1aeb1e3`, `1aeb2e3`, and `1aeb2ea`. Only `1aeb2ea` fires:

```text
=== 1_8j ARG1-CHECK rdi=0x10000 (je 1aeb1e3 if zero)
=== 1_8j ALIGN-VALID-CHECK jne 1aeb2ea eflags=0x297 al=0x1 dl=0x0 r13=0x101d0 rcx=0x3e8
=== 1_8j EXIT 1aeb2ea r12=0x0 caller=0x7ffff06944d9
```

The caller `0x1aec4d9` is the return address after the `call 1aecc29` at `1aec4d4`:

```text
=== 1_8j EXIT 1aeb2ea r12=0x0 caller=0x7ffff06944d9
0x7ffff06944d9 - 0x7fffeeba8000 = 0x1aec4d9
```

### 5.7 Final classification

**OTHER.** Neither global is zero, the threshold path is unreachable, and no allocation call is made. The zero comes from the alignment guard rejecting a non-power-of-two alignment of 1000, which is the glibc answer to the bionic `_SC_PAGESIZE` query.

---

## 6. Correct-the-record checklist (six confirmed defects)

All six corrections requested for this phase are applied. None is a silent overwrite: each is either an explicit correction or a “Rebaselined on 2026-12-04 (UTC)” section with the full rerun log.

| # | Defect | Correction applied | File(s) | Evidence in this gate |
|---|---|---|---|---|
| 1a | `1aeb245` was misattributed as a `call 1aeb37e`; the real `1aeb37e` sites are `1aeb0f8`, `1aeb198`, `1aeb1ff` | `1aeb245` is `call 1aececa`; the `1aeb37e` list is now `1aeb0f8`, `1aeb198`, `1aeb1ff`; `1aececa` sites are `1aeb13f`, `1aeb245`, `1aeb276`, `1aeb29a` | `docs/PHASE_1_8I_GATE.md` (“What Remains Unverified” table, classification section) | §8.2 (`1aeb0f8`, `1aeb198`, `1aeb1ff`, `1aeb245`, `1aeb276`, `1aeb29a`) |
| 1b | A2/A3 contradiction: A2 said the `1aecc61` branch was UNVERIFIED while A3 said `1aecd7d` was reached 12× | A2 is now **YES — taken to `1aecd7d`**; the 12× `1aecd7d` marker is cited as proof | `docs/PHASE_1_8I_GATE.md` A2 | §8.5 (`1aecc61`, `1aecd7d`) |
| 1c | A6 self-corrected in place and ended with the wrong fall-through (`1aec747`) | Rewritten cleanly: `1aecc74` is `jne 1aecca5`; ZF=1 means **NOT taken**; fall-through is `1aecc76` → `1aecc79 je 1aeccd8` (taken, r13=0); `1aec747` is in a different function | `docs/PHASE_1_8I_GATE.md` A6 | §8.5 (`1aecc74`, `1aecc76`, `1aecc79`, `1aeccd8`), §8.6 (`1aec747`) |
| 1d | 1.8h labeled `1aec7b7` as “jne taken (ZF=0)” | Corrected to **jne NOT taken (ZF=1)**; fall-through to `1aec7c9` | `docs/PHASE_1_8H_GATE.md` Q5 | §8.6 (`1aec7b7`, `1aec7c9`) |
| 1e | `1aecd6e` was called “UNVERIFIED — marker absent” even though the artifact already disassembles it | `1aecd6e` is `xor %r14d,%r14d`; the marker is absent because the `r13=0` path tail-jumps at `1aecd00` and never executes `1aecd26/2b/2e` | `docs/PHASE_1_8I_GATE.md` A8/A9 | §8.5 (`1aecd26`, `1aecd2b`, `1aecd2e`, `1aecd6e`, `1aecd00`) |
| 1f | Operational docs were stale (README said 1.8e in progress; HANDOFF stopped at 1.8d; 1.8c Branch F not marked retracted) | README phase table now reaches 1.8j; HANDOFF status table/“where it stops”/repo layout rewritten; 1.8c Branch F has a `RETRACTED` header | `README.md`, `docs/HANDOFF.md`, `docs/PHASE_1_8C_GATE.md` | This gate, §1 (hashes) and §7 (restoration) |

### Additional drift surfaced by the reruns (also corrected, not silent)

| Item | Prior claim | Corrected observation | File |
|---|---|---|---|
| `1aecd26 call 1aeb007` | 12× in the 1.8i compliance table | **0×** — `1aecc79 je 1aeccd8` (r13=0) then `1aecd00 jmp 1aeb007`; the call instruction is skipped | `docs/PHASE_1_8I_GATE.md` A7/A8/A9 + rebaseline table |
| `1aecd2b after 1aeb007` | 12× in 1.8i A7/A9 | **0×** — the tail-jump returns directly to `1aec4d9`; there is no `1aecd2b` return site on this path | `docs/PHASE_1_8I_GATE.md` A7/A9 + rebaseline table |
| `1aecd2e je` | 12× and “taken to 1aecd6e” | **0×** — unreachable on the observed path | `docs/PHASE_1_8I_GATE.md` A9 + rebaseline table |
| `1aecc61` target | disassembly `je 1aeccd8` in the 1.8h compliance table | disassembly `je 1aecd7d` | `docs/PHASE_1_8H_GATE.md` compliance table |
| 1.8h marker total | 364 | 364 probe markers + 1 `BASE` line = 365 `===` lines; counts match | `docs/PHASE_1_8H_GATE.md` rebaseline section |
| 1.8i marker total | 526 | 587 `===` lines = 538 original-set + 48 new path-proof + 1 `BASE`; the original 526 is not exactly reproducible because it counted non-executed call-site markers | `docs/PHASE_1_8I_GATE.md` rebaseline section |

---

## 7. Evidence-restoration checklist

| Item | Status | Evidence |
|---|---|---|
| `.gitignore` no longer hides `recon/logs/` | **DONE** | §1 diff; `git check-ignore` says `recon/logs/probe_1_8j.log: TRACKED` |
| `.gitignore` still ignores large recon binaries | **DONE** | `recon/tmp/lib/x86_64/libroblox.so: IGNORED`; `.../libroblox.unpacked.so: IGNORED` |
| `recon/tmp/` patterns added | **DONE** | `recon/tmp/*.so`, `*.apk`, `*.bin` plus `**/` variants |
| 1.8h probe script preserved | **DONE** | `recon/logs/probe_1_8h.gdb` |
| 1.8h full rerun log preserved and appended | **DONE** | `recon/logs/probe_1_8h.log`; appended to `docs/PHASE_1_8H_GATE.md` |
| 1.8i probe script preserved | **DONE** | `recon/logs/probe_1_8i.gdb` |
| 1.8i full rerun log preserved and appended | **DONE** | `recon/logs/probe_1_8i.log`; appended to `docs/PHASE_1_8I_GATE.md` |
| 1.8j probe script preserved | **DONE** | `recon/logs/probe_1_8j.gdb` |
| 1.8j full log preserved | **DONE** | `recon/logs/probe_1_8j.log`; §3 |
| 1.8j writer-watch probe preserved | **DONE** | `recon/logs/probe_1_8j_watch.gdb`, `recon/logs/probe_1_8j_watch.log` |
| Build and prepare logs preserved | **DONE** | `recon/logs/build_1_8j.log`, `recon/logs/prepare_1_8j.log` |
| Original packed-library hash pinned | **DONE** | `ca6822c705888047e066bb9cfbb883cf316cc75a324680aff0cbd2b554771ab4` |
| Derived-image hash matches manifest | **DONE** | `8711043e42fcd1380d681fecd3719488f9164aaece18b82f78460dc8cdc07a9b` |
| Repack oracle still byte-identical | **DONE** | `reloc_repack.repack_byte_identical = true`, `prepare_1_8j.log` |
| Original 1.8h/1.8i logs recovered | **NOT RECOVERABLE** | The original `/tmp/probe_1_8h.log` / `/tmp/probe_1_8i.log` were not committed. The probes were reconstructed from the documented marker sets, re-run, and the drift is explicitly recorded in the two rebaseline sections. No original claim was silently overwritten. |

---

## 8. Static evidence (pasted `objdump` / `readelf` / `nm`)

The derived image disassembled here is `recon/tmp/lib/x86_64/libroblox.unpacked.so` (`8711043e...`). All offsets are file virtual addresses.

### 8.0 Writer-watch evidence (full log)

This is the supplementary probe that identified the only writers of `[0x70b0960]` / `[0x70b0968]`. Runtime PCs map to `0x1ae9d27` and `0x1ae9d2e` (the instructions after the two stores at `1ae9d20` and `1ae9d27`).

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
dl_open_worker_begin (a=0x7fffffffd110) at dl-open.c:733
warning: 733	dl-open.c: No such file or directory
=== 1_8j BASE = 0x7fffeeba8000
=== 1_8j PRE-WATCH 70b0960 = 0x1000 70b0968 = 0x1000
Hardware watchpoint 2: *(unsigned long*)($b + 0x70b0960)
Hardware watchpoint 3: *(unsigned long*)($b + 0x70b0968)
=== 1_8j WRITE 70b0960 value=0x3e8 pc=0x7ffff0691d27
#0  0x00007ffff0691d27 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#1  0x00007ffff06919a2 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#2  0x00007ffff56112e2 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#3  0x00007ffff0691971 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#4  0x00007ffff06915ce in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
=== 1_8j WRITE 70b0968 value=0x3e8 pc=0x7ffff0691d2e
#0  0x00007ffff0691d2e in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#1  0x00007ffff06919a2 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#2  0x00007ffff56112e2 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#3  0x00007ffff0691971 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#4  0x00007ffff06915ce in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so

Program received signal SIGABRT, Aborted.
0x00007ffff7a8fcec in __pthread_kill_implementation () from /usr/lib64/libc.so.6
```

### 8.1 Anchor symbols (nm / readelf)

```text
$ nm -D --defined-only recon/tmp/lib/x86_64/libroblox.unpacked.so | grep nativeRecordTouchEvent
0000000001b121f0 T Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX

$ readelf -W --dyn-syms recon/tmp/lib/x86_64/libroblox.unpacked.so | grep nativeRecordTouchEvent
  1155: 0000000001b121f0     3 FUNC    GLOBAL DEFAULT   17 Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX

$ readelf -W --dyn-syms recon/tmp/lib/x86_64/libroblox.unpacked.so | grep -w sysconf
    71: 0000000000000000     0 FUNC    GLOBAL DEFAULT  UND sysconf@LIBC (3)
```

### 8.2 1aeb007 and its internal call sites (1aeb037..1aeb304)

```text

recon/tmp/lib/x86_64/libroblox.unpacked.so:     file format elf64-x86-64


Disassembly of section .text:

0000000001aeb007 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x271e9>:
 1aeb007:	55                   	push   %rbp
 1aeb008:	48 89 e5             	mov    %rsp,%rbp
 1aeb00b:	41 57                	push   %r15
 1aeb00d:	41 56                	push   %r14
 1aeb00f:	41 55                	push   %r13
 1aeb011:	41 54                	push   %r12
 1aeb013:	53                   	push   %rbx
 1aeb014:	48 83 ec 28          	sub    $0x28,%rsp
 1aeb018:	4c 8b 3d e1 b5 50 05 	mov    0x550b5e1(%rip),%r15        # 6ff6600 <strncat@plt+0x534ea0>
 1aeb01f:	49 8b 07             	mov    (%r15),%rax
 1aeb022:	48 89 45 d0          	mov    %rax,-0x30(%rbp)
 1aeb026:	0f 57 c0             	xorps  %xmm0,%xmm0
 1aeb029:	0f 11 01             	movups %xmm0,(%rcx)
 1aeb02c:	48 c7 41 10 00 00 00 	movq   $0x0,0x10(%rcx)
 1aeb033:	00 
 1aeb034:	48 85 ff             	test   %rdi,%rdi
 1aeb037:	0f 84 a6 01 00 00    	je     1aeb1e3 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x2700d>
 1aeb03d:	48 89 cb             	mov    %rcx,%rbx
 1aeb040:	49 89 f6             	mov    %rsi,%r14
 1aeb043:	89 55 c8             	mov    %edx,-0x38(%rbp)
 1aeb046:	e8 bf 02 00 00       	call   1aeb30a <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x26ee6>
 1aeb04b:	48 89 c7             	mov    %rax,%rdi
 1aeb04e:	48 8b 0d 0b 59 5c 05 	mov    0x55c590b(%rip),%rcx        # 70b0960 <strncat@plt+0x5ef200>
 1aeb055:	f3 48 0f b8 f1       	popcnt %rcx,%rsi
 1aeb05a:	4e 8d 2c 31          	lea    (%rcx,%r14,1),%r13
 1aeb05e:	49 ff cd             	dec    %r13
 1aeb061:	48 83 fe 01          	cmp    $0x1,%rsi
 1aeb065:	77 0b                	ja     1aeb072 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x2717e>
 1aeb067:	48 89 c8             	mov    %rcx,%rax
 1aeb06a:	48 f7 d8             	neg    %rax
 1aeb06d:	49 21 c5             	and    %rax,%r13
 1aeb070:	eb 0b                	jmp    1aeb07d <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x27173>
 1aeb072:	4c 89 e8             	mov    %r13,%rax
 1aeb075:	31 d2                	xor    %edx,%edx
 1aeb077:	48 f7 f1             	div    %rcx
 1aeb07a:	49 29 d5             	sub    %rdx,%r13
 1aeb07d:	45 31 e4             	xor    %r12d,%r12d
 1aeb080:	44 88 65 cf          	mov    %r12b,-0x31(%rbp)
 1aeb084:	44 88 65 ce          	mov    %r12b,-0x32(%rbp)
 1aeb088:	4c 39 e9             	cmp    %r13,%rcx
 1aeb08b:	0f 96 c0             	setbe  %al
 1aeb08e:	49 8d 55 ff          	lea    -0x1(%r13),%rdx
 1aeb092:	49 85 d5             	test   %rdx,%r13
 1aeb095:	0f 94 c2             	sete   %dl
 1aeb098:	20 c2                	and    %al,%dl
 1aeb09a:	80 fa 01             	cmp    $0x1,%dl
 1aeb09d:	0f 85 47 02 00 00    	jne    1aeb2ea <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x26f06>
 1aeb0a3:	4c 8d 71 ff          	lea    -0x1(%rcx),%r14
 1aeb0a7:	49 01 fe             	add    %rdi,%r14
 1aeb0aa:	83 fe 01             	cmp    $0x1,%esi
 1aeb0ad:	77 08                	ja     1aeb0b7 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x27139>
 1aeb0af:	48 f7 d9             	neg    %rcx
 1aeb0b2:	49 21 ce             	and    %rcx,%r14
 1aeb0b5:	eb 0b                	jmp    1aeb0c2 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x2712e>
 1aeb0b7:	4c 89 f0             	mov    %r14,%rax
 1aeb0ba:	31 d2                	xor    %edx,%edx
 1aeb0bc:	48 f7 f1             	div    %rcx
 1aeb0bf:	49 29 d6             	sub    %rdx,%r14
 1aeb0c2:	4c 39 2d 9f 58 5c 05 	cmp    %r13,0x55c589f(%rip)        # 70b0968 <strncat@plt+0x5ef208>
 1aeb0c9:	48 89 7d b8          	mov    %rdi,-0x48(%rbp)
 1aeb0cd:	73 10                	jae    1aeb0df <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x27111>
 1aeb0cf:	4c 89 f0             	mov    %r14,%rax
 1aeb0d2:	48 c1 e8 03          	shr    $0x3,%rax
 1aeb0d6:	4c 39 e8             	cmp    %r13,%rax
 1aeb0d9:	0f 83 87 00 00 00    	jae    1aeb166 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x2708a>
 1aeb0df:	44 0f b6 7d c8       	movzbl -0x38(%rbp),%r15d
 1aeb0e4:	4c 8d 45 cf          	lea    -0x31(%rbp),%r8
 1aeb0e8:	4c 8d 4d ce          	lea    -0x32(%rbp),%r9
 1aeb0ec:	4c 89 f7             	mov    %r14,%rdi
 1aeb0ef:	4c 89 ee             	mov    %r13,%rsi
 1aeb0f2:	44 89 fa             	mov    %r15d,%edx
 1aeb0f5:	44 89 f9             	mov    %r15d,%ecx
 1aeb0f8:	e8 81 02 00 00       	call   1aeb37e <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x26e72>
 1aeb0fd:	48 85 c0             	test   %rax,%rax
 1aeb100:	74 44                	je     1aeb146 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x270aa>
 1aeb102:	49 89 c4             	mov    %rax,%r12
 1aeb105:	31 d2                	xor    %edx,%edx
 1aeb107:	49 f7 f5             	div    %r13
 1aeb10a:	48 85 d2             	test   %rdx,%rdx
 1aeb10d:	0f 84 3c 01 00 00    	je     1aeb24f <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x26fa1>
 1aeb113:	48 8d 3d 0f b4 90 fe 	lea    -0x16f4bf1(%rip),%rdi        # 3f6529 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x171bcc7>
 1aeb11a:	4c 89 f6             	mov    %r14,%rsi
 1aeb11d:	4c 89 e2             	mov    %r12,%rdx
 1aeb120:	4c 89 e9             	mov    %r13,%rcx
 1aeb123:	45 89 f8             	mov    %r15d,%r8d
 1aeb126:	31 c0                	xor    %eax,%eax
 1aeb128:	e8 75 1c 00 00       	call   1aecda2 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x2544e>
 1aeb12d:	45 84 ff             	test   %r15b,%r15b
 1aeb130:	ba 00 00 00 00       	mov    $0x0,%edx
 1aeb135:	49 0f 45 d6          	cmovne %r14,%rdx
 1aeb139:	4c 89 e7             	mov    %r12,%rdi
 1aeb13c:	4c 89 f6             	mov    %r14,%rsi
 1aeb13f:	e8 86 1d 00 00       	call   1aececa <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25326>
 1aeb144:	eb 19                	jmp    1aeb15f <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x27091>
 1aeb146:	48 8d 3d dc b3 90 fe 	lea    -0x16f4c24(%rip),%rdi        # 3f6529 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x171bcc7>
 1aeb14d:	4c 89 f6             	mov    %r14,%rsi
 1aeb150:	31 d2                	xor    %edx,%edx
 1aeb152:	4c 89 e9             	mov    %r13,%rcx
 1aeb155:	45 89 f8             	mov    %r15d,%r8d
 1aeb158:	31 c0                	xor    %eax,%eax
 1aeb15a:	e8 43 1c 00 00       	call   1aecda2 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x2544e>
 1aeb15f:	4c 8b 3d 9a b4 50 05 	mov    0x550b49a(%rip),%r15        # 6ff6600 <strncat@plt+0x534ea0>
 1aeb166:	4c 89 e8             	mov    %r13,%rax
 1aeb169:	48 f7 d0             	not    %rax
 1aeb16c:	49 39 c6             	cmp    %rax,%r14
 1aeb16f:	73 72                	jae    1aeb1e3 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x2700d>
 1aeb171:	4b 8d 3c 2e          	lea    (%r14,%r13,1),%rdi
 1aeb175:	80 3d 24 ef 59 06 00 	cmpb   $0x0,0x659ef24(%rip)        # 808a0a0 <__stop_ls_rbx_dyninit5@@Base+0xfb8ce8>
 1aeb17c:	48 89 7d c0          	mov    %rdi,-0x40(%rbp)
 1aeb180:	74 69                	je     1aeb1eb <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x27005>
 1aeb182:	0f b6 55 c8          	movzbl -0x38(%rbp),%edx
 1aeb186:	45 31 e4             	xor    %r12d,%r12d
 1aeb189:	4c 8d 45 cf          	lea    -0x31(%rbp),%r8
 1aeb18d:	4c 8d 4d ce          	lea    -0x32(%rbp),%r9
 1aeb191:	be 01 00 00 00       	mov    $0x1,%esi
 1aeb196:	31 c9                	xor    %ecx,%ecx
 1aeb198:	e8 e1 01 00 00       	call   1aeb37e <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x26e72>
 1aeb19d:	48 85 c0             	test   %rax,%rax
 1aeb1a0:	0f 84 44 01 00 00    	je     1aeb2ea <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x26f06>
 1aeb1a6:	48 89 c7             	mov    %rax,%rdi
 1aeb1a9:	4c 01 e8             	add    %r13,%rax
 1aeb1ac:	48 ff c8             	dec    %rax
 1aeb1af:	49 f7 dd             	neg    %r13
 1aeb1b2:	4d 89 ef             	mov    %r13,%r15
 1aeb1b5:	49 21 c7             	and    %rax,%r15
 1aeb1b8:	4c 89 fe             	mov    %r15,%rsi
 1aeb1bb:	48 29 fe             	sub    %rdi,%rsi
 1aeb1be:	48 8b 0d 9b 57 5c 05 	mov    0x55c579b(%rip),%rcx        # 70b0960 <strncat@plt+0x5ef200>
 1aeb1c5:	48 8d 41 ff          	lea    -0x1(%rcx),%rax
 1aeb1c9:	49 01 ce             	add    %rcx,%r14
 1aeb1cc:	49 ff ce             	dec    %r14
 1aeb1cf:	48 85 c1             	test   %rax,%rcx
 1aeb1d2:	0f 85 80 00 00 00    	jne    1aeb258 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x26f98>
 1aeb1d8:	48 f7 d9             	neg    %rcx
 1aeb1db:	49 21 ce             	and    %rcx,%r14
 1aeb1de:	e9 80 00 00 00       	jmp    1aeb263 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x26f8d>
 1aeb1e3:	45 31 e4             	xor    %r12d,%r12d
 1aeb1e6:	e9 ff 00 00 00       	jmp    1aeb2ea <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x26f06>
 1aeb1eb:	45 31 e4             	xor    %r12d,%r12d
 1aeb1ee:	4c 8d 45 cf          	lea    -0x31(%rbp),%r8
 1aeb1f2:	4c 8d 4d ce          	lea    -0x32(%rbp),%r9
 1aeb1f6:	be 01 00 00 00       	mov    $0x1,%esi
 1aeb1fb:	31 d2                	xor    %edx,%edx
 1aeb1fd:	31 c9                	xor    %ecx,%ecx
 1aeb1ff:	e8 7a 01 00 00       	call   1aeb37e <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x26e72>
 1aeb204:	48 85 c0             	test   %rax,%rax
 1aeb207:	0f 84 d6 00 00 00    	je     1aeb2e3 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x26f0d>
 1aeb20d:	49 89 c7             	mov    %rax,%r15
 1aeb210:	4c 01 e8             	add    %r13,%rax
 1aeb213:	48 ff c8             	dec    %rax
 1aeb216:	49 f7 dd             	neg    %r13
 1aeb219:	4d 89 ec             	mov    %r13,%r12
 1aeb21c:	49 21 c4             	and    %rax,%r12
 1aeb21f:	80 7d c8 00          	cmpb   $0x0,-0x38(%rbp)
 1aeb223:	74 7d                	je     1aeb2a2 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x26f4e>
 1aeb225:	4c 89 e7             	mov    %r12,%rdi
 1aeb228:	4c 89 f6             	mov    %r14,%rsi
 1aeb22b:	31 d2                	xor    %edx,%edx
 1aeb22d:	4c 89 f1             	mov    %r14,%rcx
 1aeb230:	e8 4b e8 f7 04       	call   6a69a80 <Java_com_roblox_protocols_telemetrybindingsplatforminterface_generated_TelemetryBridge_telemetryData@@LIBROBLOX+0x5bfdde>
 1aeb235:	84 c0                	test   %al,%al
 1aeb237:	75 69                	jne    1aeb2a2 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x26f4e>
 1aeb239:	45 31 e4             	xor    %r12d,%r12d
 1aeb23c:	4c 89 ff             	mov    %r15,%rdi
 1aeb23f:	48 8b 75 c0          	mov    -0x40(%rbp),%rsi
 1aeb243:	31 d2                	xor    %edx,%edx
 1aeb245:	e8 80 1c 00 00       	call   1aececa <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25326>
 1aeb24a:	e9 94 00 00 00       	jmp    1aeb2e3 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x26f0d>
 1aeb24f:	4d 89 e7             	mov    %r12,%r15
 1aeb252:	48 8b 75 b8          	mov    -0x48(%rbp),%rsi
 1aeb256:	eb 53                	jmp    1aeb2ab <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x26f45>
 1aeb258:	4c 89 f0             	mov    %r14,%rax
 1aeb25b:	31 d2                	xor    %edx,%edx
 1aeb25d:	48 f7 f1             	div    %rcx
 1aeb260:	49 29 d6             	sub    %rdx,%r14
 1aeb263:	4d 8d 2c 36          	lea    (%r14,%rsi,1),%r13
 1aeb267:	4c 39 ff             	cmp    %r15,%rdi
 1aeb26a:	74 0f                	je     1aeb27b <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x26f75>
 1aeb26c:	31 d2                	xor    %edx,%edx
 1aeb26e:	80 7d c8 00          	cmpb   $0x0,-0x38(%rbp)
 1aeb272:	48 0f 45 d6          	cmovne %rsi,%rdx
 1aeb276:	e8 4f 1c 00 00       	call   1aececa <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25326>
 1aeb27b:	4d 89 fc             	mov    %r15,%r12
 1aeb27e:	48 8b 75 c0          	mov    -0x40(%rbp),%rsi
 1aeb282:	4c 39 ee             	cmp    %r13,%rsi
 1aeb285:	74 1b                	je     1aeb2a2 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x26f4e>
 1aeb287:	4c 29 ee             	sub    %r13,%rsi
 1aeb28a:	4d 01 fe             	add    %r15,%r14
 1aeb28d:	31 d2                	xor    %edx,%edx
 1aeb28f:	80 7d c8 00          	cmpb   $0x0,-0x38(%rbp)
 1aeb293:	48 0f 45 d6          	cmovne %rsi,%rdx
 1aeb297:	4c 89 f7             	mov    %r14,%rdi
 1aeb29a:	e8 2b 1c 00 00       	call   1aececa <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25326>
 1aeb29f:	4d 89 fc             	mov    %r15,%r12
 1aeb2a2:	4d 85 e4             	test   %r12,%r12
 1aeb2a5:	48 8b 75 b8          	mov    -0x48(%rbp),%rsi
 1aeb2a9:	74 35                	je     1aeb2e0 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x26f10>
 1aeb2ab:	0f b6 45 ce          	movzbl -0x32(%rbp),%eax
 1aeb2af:	0f b6 4d cf          	movzbl -0x31(%rbp),%ecx
 1aeb2b3:	0f b6 55 c8          	movzbl -0x38(%rbp),%edx
 1aeb2b7:	48 c1 e2 28          	shl    $0x28,%rdx
 1aeb2bb:	48 c1 e0 30          	shl    $0x30,%rax
 1aeb2bf:	48 09 d0             	or     %rdx,%rax
 1aeb2c2:	48 c1 e1 20          	shl    $0x20,%rcx
 1aeb2c6:	48 01 c8             	add    %rcx,%rax
 1aeb2c9:	48 83 c0 04          	add    $0x4,%rax
 1aeb2cd:	48 89 43 10          	mov    %rax,0x10(%rbx)
 1aeb2d1:	4c 89 3b             	mov    %r15,(%rbx)
 1aeb2d4:	4c 29 fe             	sub    %r15,%rsi
 1aeb2d7:	4c 01 e6             	add    %r12,%rsi
 1aeb2da:	48 89 73 08          	mov    %rsi,0x8(%rbx)
 1aeb2de:	eb 03                	jmp    1aeb2e3 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x26f0d>
 1aeb2e0:	45 31 e4             	xor    %r12d,%r12d
 1aeb2e3:	4c 8b 3d 16 b3 50 05 	mov    0x550b316(%rip),%r15        # 6ff6600 <strncat@plt+0x534ea0>
 1aeb2ea:	49 8b 07             	mov    (%r15),%rax
 1aeb2ed:	48 3b 45 d0          	cmp    -0x30(%rbp),%rax
 1aeb2f1:	75 12                	jne    1aeb305 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x26eeb>
 1aeb2f3:	4c 89 e0             	mov    %r12,%rax
 1aeb2f6:	48 83 c4 28          	add    $0x28,%rsp
 1aeb2fa:	5b                   	pop    %rbx
 1aeb2fb:	41 5c                	pop    %r12
 1aeb2fd:	41 5d                	pop    %r13
 1aeb2ff:	41 5e                	pop    %r14
 1aeb301:	41 5f                	pop    %r15
 1aeb303:	5d                   	pop    %rbp
 1aeb304:	c3                   	ret
 1aeb305:	e8 a6 5d fd 04       	call   6ac10b0 <__stack_chk_fail@plt>
 1aeb30a:	48                   	rex.W
 1aeb30b:	81                   	.byte 0x81
 1aeb30c:	ff                   	(bad)
 1aeb30d:	ff                   	(bad)
 1aeb30e:	ff 07                	incl   (%rdi)
```

### 8.3 1aeb37e (allocation helper; never entered)

```text

recon/tmp/lib/x86_64/libroblox.unpacked.so:     file format elf64-x86-64


Disassembly of section .text:

0000000001aeb37e <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x26e72>:
 1aeb37e:	55                   	push   %rbp
 1aeb37f:	48 89 e5             	mov    %rsp,%rbp
 1aeb382:	41 57                	push   %r15
 1aeb384:	41 56                	push   %r14
 1aeb386:	41 55                	push   %r13
 1aeb388:	41 54                	push   %r12
 1aeb38a:	53                   	push   %rbx
 1aeb38b:	50                   	push   %rax
 1aeb38c:	48 85 ff             	test   %rdi,%rdi
 1aeb38f:	0f 84 4d 01 00 00    	je     1aeb4e2 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x26d0e>
 1aeb395:	4c 89 c0             	mov    %r8,%rax
 1aeb398:	41 89 d2             	mov    %edx,%r10d
 1aeb39b:	48 89 fb             	mov    %rdi,%rbx
 1aeb39e:	44 20 d1             	and    %r10b,%cl
 1aeb3a1:	48 81 ff 00 00 00 01 	cmp    $0x1000000,%rdi
 1aeb3a8:	0f 92 c2             	setb   %dl
 1aeb3ab:	48 83 fe 02          	cmp    $0x2,%rsi
 1aeb3af:	41 bc 01 00 00 00    	mov    $0x1,%r12d
 1aeb3b5:	4c 0f 43 e6          	cmovae %rsi,%r12
 1aeb3b9:	bf 01 00 00 00       	mov    $0x1,%edi
 1aeb3be:	41 0f 92 c0          	setb   %r8b
 1aeb3c2:	41 08 d0             	or     %dl,%r8b
 1aeb3c5:	4c 89 e2             	mov    %r12,%rdx
 1aeb3c8:	75 18                	jne    1aeb3e2 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x26e0e>
 1aeb3ca:	49 8d 54 24 ff       	lea    -0x1(%r12),%rdx
 1aeb3cf:	49                   	rex.WB
```

### 8.4 1ae9d11..1ae9d58 (sysconf call and the two global stores)

```text

recon/tmp/lib/x86_64/libroblox.unpacked.so:     file format elf64-x86-64


Disassembly of section .text:

0000000001ae9d11 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x284df>:
 1ae9d11:	bf 27 00 00 00       	mov    $0x27,%edi
 1ae9d16:	e8 c5 5b fd 04       	call   6abf8e0 <sysconf@plt>
 1ae9d1b:	48 85 c0             	test   %rax,%rax
 1ae9d1e:	7e 38                	jle    1ae9d58 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x28498>
 1ae9d20:	48 89 05 39 6c 5c 05 	mov    %rax,0x55c6c39(%rip)        # 70b0960 <strncat@plt+0x5ef200>
 1ae9d27:	48 89 05 3a 6c 5c 05 	mov    %rax,0x55c6c3a(%rip)        # 70b0968 <strncat@plt+0x5ef208>
 1ae9d2e:	0f 57 c0             	xorps  %xmm0,%xmm0
 1ae9d31:	48 8d bd 60 ff ff ff 	lea    -0xa0(%rbp),%rdi
 1ae9d38:	0f 29 47 60          	movaps %xmm0,0x60(%rdi)
 1ae9d3c:	0f 29 47 50          	movaps %xmm0,0x50(%rdi)
 1ae9d40:	0f 29 47 40          	movaps %xmm0,0x40(%rdi)
 1ae9d44:	0f 29 47 30          	movaps %xmm0,0x30(%rdi)
 1ae9d48:	0f 29 47 20          	movaps %xmm0,0x20(%rdi)
 1ae9d4c:	0f 29 47 10          	movaps %xmm0,0x10(%rdi)
 1ae9d50:	0f 29 07             	movaps %xmm0,(%rdi)
 1ae9d53:	e8 c8 75 fd 04       	call   6ac1320 <sysinfo@plt>
 1ae9d58:	c6 05 39 03 5a 06 01 	movb   $0x1,0x65a0339(%rip)        # 808a098 <__stop_ls_rbx_dyninit5@@Base+0xfb8ce0>
 1ae9d5f:	48                   	rex.W
```

### 8.5 1aecc29 (fallback; tail-jump at 1aecd00)

```text

recon/tmp/lib/x86_64/libroblox.unpacked.so:     file format elf64-x86-64


Disassembly of section .text:

0000000001aecc29 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x255c7>:
 1aecc29:	55                   	push   %rbp
 1aecc2a:	48 89 e5             	mov    %rsp,%rbp
 1aecc2d:	41 57                	push   %r15
 1aecc2f:	41 56                	push   %r14
 1aecc31:	41 55                	push   %r13
 1aecc33:	41 54                	push   %r12
 1aecc35:	53                   	push   %rbx
 1aecc36:	48 83 ec 18          	sub    $0x18,%rsp
 1aecc3a:	4d 89 ce             	mov    %r9,%r14
 1aecc3d:	4c 89 c3             	mov    %r8,%rbx
 1aecc40:	41 89 c8             	mov    %ecx,%r8d
 1aecc43:	49 89 d5             	mov    %rdx,%r13
 1aecc46:	49 89 f7             	mov    %rsi,%r15
 1aecc49:	49 89 fc             	mov    %rdi,%r12
 1aecc4c:	48 8b 0d ad 99 50 05 	mov    0x55099ad(%rip),%rcx        # 6ff6600 <strncat@plt+0x534ea0>
 1aecc53:	48 8b 01             	mov    (%rcx),%rax
 1aecc56:	48 89 45 d0          	mov    %rax,-0x30(%rbp)
 1aecc5a:	83 3d c7 39 5c 05 00 	cmpl   $0x0,0x55c39c7(%rip)        # 70b0628 <strncat@plt+0x5eeec8>
 1aecc61:	0f 84 16 01 00 00    	je     1aecd7d <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25473>
 1aecc67:	48 85 db             	test   %rbx,%rbx
 1aecc6a:	75 39                	jne    1aecca5 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x2554b>
 1aecc6c:	48 83 3d ac 39 5c 05 	cmpq   $0x0,0x55c39ac(%rip)        # 70b0620 <strncat@plt+0x5eeec0>
 1aecc73:	00 
 1aecc74:	75 2f                	jne    1aecca5 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x2554b>
 1aecc76:	4d 85 ed             	test   %r13,%r13
 1aecc79:	74 5d                	je     1aeccd8 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25518>
 1aecc7b:	0f 57 c0             	xorps  %xmm0,%xmm0
 1aecc7e:	41 0f 11 06          	movups %xmm0,(%r14)
 1aecc82:	49 c7 46 10 00 00 00 	movq   $0x0,0x10(%r14)
 1aecc89:	00 
 1aecc8a:	49 8d 47 ff          	lea    -0x1(%r15),%rax
 1aecc8e:	4b 8d 1c 2f          	lea    (%r15,%r13,1),%rbx
 1aecc92:	48 ff cb             	dec    %rbx
 1aecc95:	49 85 c7             	test   %rax,%r15
 1aecc98:	75 6b                	jne    1aecd05 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x254eb>
 1aecc9a:	4c 89 f8             	mov    %r15,%rax
 1aecc9d:	48 f7 d8             	neg    %rax
 1aecca0:	48 21 c3             	and    %rax,%rbx
 1aecca3:	eb 6b                	jmp    1aecd10 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x254e0>
 1aecca5:	48 89 cb             	mov    %rcx,%rbx
 1aecca8:	e8 a3 2a fd 04       	call   6abf750 <__errno@plt>
 1aeccad:	48 89 d9             	mov    %rbx,%rcx
 1aeccb0:	c7 00 0c 00 00 00    	movl   $0xc,(%rax)
 1aeccb6:	45 31 f6             	xor    %r14d,%r14d
 1aeccb9:	48 8b 01             	mov    (%rcx),%rax
 1aeccbc:	48 3b 45 d0          	cmp    -0x30(%rbp),%rax
 1aeccc0:	0f 85 d7 00 00 00    	jne    1aecd9d <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25453>
 1aeccc6:	4c 89 f0             	mov    %r14,%rax
 1aeccc9:	48 83 c4 18          	add    $0x18,%rsp
 1aecccd:	5b                   	pop    %rbx
 1aeccce:	41 5c                	pop    %r12
 1aeccd0:	41 5d                	pop    %r13
 1aeccd2:	41 5e                	pop    %r14
 1aeccd4:	41 5f                	pop    %r15
 1aeccd6:	5d                   	pop    %rbp
 1aeccd7:	c3                   	ret
 1aeccd8:	48 8b 01             	mov    (%rcx),%rax
 1aeccdb:	48 3b 45 d0          	cmp    -0x30(%rbp),%rax
 1aeccdf:	0f 85 b8 00 00 00    	jne    1aecd9d <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25453>
 1aecce5:	41 0f b6 d0          	movzbl %r8b,%edx
 1aecce9:	4c 89 e7             	mov    %r12,%rdi
 1aeccec:	4c 89 fe             	mov    %r15,%rsi
 1aeccef:	4c 89 f1             	mov    %r14,%rcx
 1aeccf2:	48 83 c4 18          	add    $0x18,%rsp
 1aeccf6:	5b                   	pop    %rbx
 1aeccf7:	41 5c                	pop    %r12
 1aeccf9:	41 5d                	pop    %r13
 1aeccfb:	41 5e                	pop    %r14
 1aeccfd:	41 5f                	pop    %r15
 1aeccff:	5d                   	pop    %rbp
 1aecd00:	e9 02 e3 ff ff       	jmp    1aeb007 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x271e9>
 1aecd05:	48 89 d8             	mov    %rbx,%rax
 1aecd08:	31 d2                	xor    %edx,%edx
 1aecd0a:	49 f7 f7             	div    %r15
 1aecd0d:	48 29 d3             	sub    %rdx,%rbx
 1aecd10:	4c 29 eb             	sub    %r13,%rbx
 1aecd13:	49 01 dc             	add    %rbx,%r12
 1aecd16:	41 0f b6 d0          	movzbl %r8b,%edx
 1aecd1a:	4c 89 e7             	mov    %r12,%rdi
 1aecd1d:	4c 89 fe             	mov    %r15,%rsi
 1aecd20:	4c 89 f1             	mov    %r14,%rcx
 1aecd23:	45 89 c7             	mov    %r8d,%r15d
 1aecd26:	e8 dc e2 ff ff       	call   1aeb007 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x271e9>
 1aecd2b:	48 85 c0             	test   %rax,%rax
 1aecd2e:	74 3e                	je     1aecd6e <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25482>
 1aecd30:	4c 8d 34 18          	lea    (%rax,%rbx,1),%r14
 1aecd34:	45 84 ff             	test   %r15b,%r15b
 1aecd37:	48 8b 0d c2 98 50 05 	mov    0x55098c2(%rip),%rcx        # 6ff6600 <strncat@plt+0x534ea0>
 1aecd3e:	0f 84 75 ff ff ff    	je     1aeccb9 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25537>
 1aecd44:	48 3b 1d 15 3c 5c 05 	cmp    0x55c3c15(%rip),%rbx        # 70b0960 <strncat@plt+0x5ef200>
 1aecd4b:	0f 86 68 ff ff ff    	jbe    1aeccb9 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25537>
 1aecd51:	48 8d 55 cf          	lea    -0x31(%rbp),%rdx
 1aecd55:	48 89 c7             	mov    %rax,%rdi
 1aecd58:	48 89 de             	mov    %rbx,%rsi
 1aecd5b:	49 89 cf             	mov    %rcx,%r15
 1aecd5e:	48 89 d9             	mov    %rbx,%rcx
 1aecd61:	e8 b9 bc 56 00       	call   2058a1f <Java_com_roblox_engine_jni_NativeGLInterface_nativePostClientSettingsLoadedInitialization3@@LIBROBLOX+0x3e172>
 1aecd66:	4c 89 f9             	mov    %r15,%rcx
 1aecd69:	e9 4b ff ff ff       	jmp    1aeccb9 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25537>
 1aecd6e:	45 31 f6             	xor    %r14d,%r14d
 1aecd71:	48 8b 0d 88 98 50 05 	mov    0x5509888(%rip),%rcx        # 6ff6600 <strncat@plt+0x534ea0>
 1aecd78:	e9 3c ff ff ff       	jmp    1aeccb9 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25537>
 1aecd7d:	48 8d 3d 9c 38 5c 05 	lea    0x55c389c(%rip),%rdi        # 70b0620 <strncat@plt+0x5eeec0>
 1aecd84:	44 89 45 c8          	mov    %r8d,-0x38(%rbp)
 1aecd88:	e8 4e c8 f7 04       	call   6a695db <Java_com_roblox_protocols_telemetrybindingsplatforminterface_generated_TelemetryBridge_telemetryData@@LIBROBLOX+0x5bf939>
 1aecd8d:	44 8b 45 c8          	mov    -0x38(%rbp),%r8d
 1aecd91:	48 8b 0d 68 98 50 05 	mov    0x5509868(%rip),%rcx        # 6ff6600 <strncat@plt+0x534ea0>
 1aecd98:	e9 ca fe ff ff       	jmp    1aecc67 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25589>
 1aecd9d:	e8                   	.byte 0xe8
 1aecd9e:	0e                   	(bad)
 1aecd9f:	43                   	rex.XB
```

### 8.6 1aec3a3..1aec7ff (1aec4d4 call 1aecc29, 1aec747, 1aec771, 1aec7b7, 1aec7d2)

```text

recon/tmp/lib/x86_64/libroblox.unpacked.so:     file format elf64-x86-64


Disassembly of section .text:

0000000001aec3a3 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25e4d>:
 1aec3a3:	55                   	push   %rbp
 1aec3a4:	48 89 e5             	mov    %rsp,%rbp
 1aec3a7:	41 57                	push   %r15
 1aec3a9:	41 56                	push   %r14
 1aec3ab:	41 55                	push   %r13
 1aec3ad:	41 54                	push   %r12
 1aec3af:	53                   	push   %rbx
 1aec3b0:	48 83 ec 58          	sub    $0x58,%rsp
 1aec3b4:	44 89 cb             	mov    %r9d,%ebx
 1aec3b7:	45 89 c6             	mov    %r8d,%r14d
 1aec3ba:	49 89 cd             	mov    %rcx,%r13
 1aec3bd:	49 89 f4             	mov    %rsi,%r12
 1aec3c0:	49 89 ff             	mov    %rdi,%r15
 1aec3c3:	48 8b 05 36 a2 50 05 	mov    0x550a236(%rip),%rax        # 6ff6600 <strncat@plt+0x534ea0>
 1aec3ca:	48 8b 00             	mov    (%rax),%rax
 1aec3cd:	48 89 45 d0          	mov    %rax,-0x30(%rbp)
 1aec3d1:	0f 57 c0             	xorps  %xmm0,%xmm0
 1aec3d4:	0f 29 45 b0          	movaps %xmm0,-0x50(%rbp)
 1aec3d8:	48 c7 45 c0 00 00 00 	movq   $0x0,-0x40(%rbp)
 1aec3df:	00 
 1aec3e0:	83 3d 61 43 5c 05 00 	cmpl   $0x0,0x55c4361(%rip)        # 70b0748 <strncat@plt+0x5eefe8>
 1aec3e7:	48 89 55 98          	mov    %rdx,-0x68(%rbp)
 1aec3eb:	0f 84 05 03 00 00    	je     1aec6f6 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25afa>
 1aec3f1:	48 8b 4d 10          	mov    0x10(%rbp),%rcx
 1aec3f5:	4c 89 f8             	mov    %r15,%rax
 1aec3f8:	48 c1 e0 10          	shl    $0x10,%rax
 1aec3fc:	48 89 45 a0          	mov    %rax,-0x60(%rbp)
 1aec400:	48 81 fa 00 00 01 00 	cmp    $0x10000,%rdx
 1aec407:	0f 87 90 00 00 00    	ja     1aec49d <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25d53>
 1aec40d:	49 81 ff 00 02 00 00 	cmp    $0x200,%r15
 1aec414:	0f 87 83 00 00 00    	ja     1aec49d <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25d53>
 1aec41a:	48 83 3d 1e 43 5c 05 	cmpq   $0x0,0x55c431e(%rip)        # 70b0740 <strncat@plt+0x5eefe0>
 1aec421:	00 
 1aec422:	75 79                	jne    1aec49d <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25d53>
 1aec424:	4c 8b 41 08          	mov    0x8(%rcx),%r8
 1aec428:	48 8b 79 18          	mov    0x18(%rcx),%rdi
 1aec42c:	48 8d 45 b0          	lea    -0x50(%rbp),%rax
 1aec430:	48 89 04 24          	mov    %rax,(%rsp)
 1aec434:	0f b6 d3             	movzbl %bl,%edx
 1aec437:	4c 89 fe             	mov    %r15,%rsi
 1aec43a:	4c 89 e9             	mov    %r13,%rcx
 1aec43d:	45 89 f1             	mov    %r14d,%r9d
 1aec440:	e8 2c 03 00 00       	call   1aec771 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25a7f>
 1aec445:	48 85 c0             	test   %rax,%rax
 1aec448:	4d 89 e7             	mov    %r12,%r15
 1aec44b:	74 5c                	je     1aec4a9 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25d47>
 1aec44d:	49 89 c6             	mov    %rax,%r14
 1aec450:	48 8b 45 b0          	mov    -0x50(%rbp),%rax
 1aec454:	48 8b 70 70          	mov    0x70(%rax),%rsi
 1aec458:	8b 45 b8             	mov    -0x48(%rbp),%eax
 1aec45b:	89 c2                	mov    %eax,%edx
 1aec45d:	c1 ea 09             	shr    $0x9,%edx
 1aec460:	89 d7                	mov    %edx,%edi
 1aec462:	c1 e7 06             	shl    $0x6,%edi
 1aec465:	48 01 f7             	add    %rsi,%rdi
 1aec468:	41 89 c0             	mov    %eax,%r8d
 1aec46b:	41 c1 e8 03          	shr    $0x3,%r8d
 1aec46f:	41 83 e0 38          	and    $0x38,%r8d
 1aec473:	41 b9 01 00 00 00    	mov    $0x1,%r9d
 1aec479:	89 c1                	mov    %eax,%ecx
 1aec47b:	49 d3 e1             	shl    %cl,%r9
 1aec47e:	41 ba 01 00 00 00    	mov    $0x1,%r10d
 1aec484:	f0 4d 09 8c 38 80 00 	lock or %r9,0x80(%r8,%rdi,1)
 1aec48b:	00 00 
 1aec48d:	89 d1                	mov    %edx,%ecx
 1aec48f:	49 d3 e2             	shl    %cl,%r10
 1aec492:	c1 e8 0f             	shr    $0xf,%eax
 1aec495:	f0 4c 09 54 c6 40    	lock or %r10,0x40(%rsi,%rax,8)
 1aec49b:	eb 48                	jmp    1aec4e5 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25d0b>
 1aec49d:	48 81 fa 01 00 01 00 	cmp    $0x10001,%rdx
 1aec4a4:	4d 89 e7             	mov    %r12,%r15
 1aec4a7:	73 14                	jae    1aec4bd <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25d33>
 1aec4a9:	0f b6 cb             	movzbl %bl,%ecx
 1aec4ac:	4c 8d 4d b0          	lea    -0x50(%rbp),%r9
 1aec4b0:	be 00 00 01 00       	mov    $0x10000,%esi
 1aec4b5:	48 8b 7d a0          	mov    -0x60(%rbp),%rdi
 1aec4b9:	31 d2                	xor    %edx,%edx
 1aec4bb:	eb 14                	jmp    1aec4d1 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25d1f>
 1aec4bd:	0f b6 cb             	movzbl %bl,%ecx
 1aec4c0:	4c 8d 4d b0          	lea    -0x50(%rbp),%r9
 1aec4c4:	ba 00 00 01 00       	mov    $0x10000,%edx
 1aec4c9:	48 8b 7d a0          	mov    -0x60(%rbp),%rdi
 1aec4cd:	48 8b 75 98          	mov    -0x68(%rbp),%rsi
 1aec4d1:	4d 89 e8             	mov    %r13,%r8
 1aec4d4:	e8 50 07 00 00       	call   1aecc29 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x255c7>
 1aec4d9:	49 89 c6             	mov    %rax,%r14
 1aec4dc:	48 85 c0             	test   %rax,%rax
 1aec4df:	0f 84 62 02 00 00    	je     1aec747 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25aa9>
 1aec4e5:	40 8a 75 c5          	mov    -0x3b(%rbp),%sil
 1aec4e9:	8a 4d c6             	mov    -0x3a(%rbp),%cl
 1aec4ec:	40 84 f6             	test   %sil,%sil
 1aec4ef:	0f 94 c0             	sete   %al
 1aec4f2:	08 c8                	or     %cl,%al
 1aec4f4:	75 2d                	jne    1aec523 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25ccd>
 1aec4f6:	0f 57 c0             	xorps  %xmm0,%xmm0
 1aec4f9:	41 0f 11 46 60       	movups %xmm0,0x60(%r14)
 1aec4fe:	41 0f 11 46 50       	movups %xmm0,0x50(%r14)
 1aec503:	41 0f 11 46 40       	movups %xmm0,0x40(%r14)
 1aec508:	41 0f 11 46 30       	movups %xmm0,0x30(%r14)
 1aec50d:	41 0f 11 46 20       	movups %xmm0,0x20(%r14)
 1aec512:	41 0f 11 46 10       	movups %xmm0,0x10(%r14)
 1aec517:	41 0f 11 06          	movups %xmm0,(%r14)
 1aec51b:	49 c7 46 70 00 00 00 	movq   $0x0,0x70(%r14)
 1aec522:	00 
 1aec523:	48 81 7d 98 00 00 01 	cmpq   $0x10000,-0x68(%rbp)
 1aec52a:	00 
 1aec52b:	77 39                	ja     1aec566 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25c8a>
 1aec52d:	49 8d 47 ff          	lea    -0x1(%r15),%rax
 1aec531:	49 8d 57 7f          	lea    0x7f(%r15),%rdx
 1aec535:	4c 89 fb             	mov    %r15,%rbx
 1aec538:	48 f7 db             	neg    %rbx
 1aec53b:	48 21 d3             	and    %rdx,%rbx
 1aec53e:	49 85 c7             	test   %rax,%r15
 1aec541:	b8 80 00 00 00       	mov    $0x80,%eax
 1aec546:	48 0f 45 d8          	cmovne %rax,%rbx
 1aec54a:	49 81 ff 01 04 00 00 	cmp    $0x401,%r15
 1aec551:	48 0f 43 d8          	cmovae %rax,%rbx
 1aec555:	48 8b 45 a0          	mov    -0x60(%rbp),%rax
 1aec559:	48 29 d8             	sub    %rbx,%rax
 1aec55c:	31 d2                	xor    %edx,%edx
 1aec55e:	49 f7 f7             	div    %r15
 1aec561:	49 89 c4             	mov    %rax,%r12
 1aec564:	eb 0a                	jmp    1aec570 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25c80>
 1aec566:	66 41 bc 01 00       	mov    $0x1,%r12w
 1aec56b:	bb 00 00 01 00       	mov    $0x10000,%ebx
 1aec570:	40 84 f6             	test   %sil,%sil
 1aec573:	74 08                	je     1aec57d <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25c73>
 1aec575:	45 31 ed             	xor    %r13d,%r13d
 1aec578:	e9 87 00 00 00       	jmp    1aec604 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25bec>
 1aec57d:	4d 8d 2c 1f          	lea    (%r15,%rbx,1),%r13
 1aec581:	49 81 c5 ff ff 00 00 	add    $0xffff,%r13
 1aec588:	49 81 e5 00 00 ff ff 	and    $0xffffffffffff0000,%r13
 1aec58f:	48 8b 45 a0          	mov    -0x60(%rbp),%rax
 1aec593:	49 39 c5             	cmp    %rax,%r13
 1aec596:	4c 0f 43 e8          	cmovae %rax,%r13
 1aec59a:	83 7d c0 07          	cmpl   $0x7,-0x40(%rbp)
 1aec59e:	0f 95 c1             	setne  %cl
 1aec5a1:	48 8b 45 b0          	mov    -0x50(%rbp),%rax
 1aec5a5:	48 85 c0             	test   %rax,%rax
 1aec5a8:	0f 94 c2             	sete   %dl
 1aec5ab:	08 ca                	or     %cl,%dl
 1aec5ad:	75 21                	jne    1aec5d0 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25c20>
 1aec5af:	4c 8b 48 40          	mov    0x40(%rax),%r9
 1aec5b3:	4d 85 c9             	test   %r9,%r9
 1aec5b6:	74 18                	je     1aec5d0 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25c20>
 1aec5b8:	4c 8b 40 48          	mov    0x48(%rax),%r8
 1aec5bc:	48 8d 4d af          	lea    -0x51(%rbp),%rcx
 1aec5c0:	bf 01 00 00 00       	mov    $0x1,%edi
 1aec5c5:	4c 89 f6             	mov    %r14,%rsi
 1aec5c8:	4c 89 ea             	mov    %r13,%rdx
 1aec5cb:	41 ff d1             	call   *%r9
 1aec5ce:	eb 12                	jmp    1aec5e2 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25c0e>
 1aec5d0:	48 8d 55 af          	lea    -0x51(%rbp),%rdx
 1aec5d4:	4c 89 f7             	mov    %r14,%rdi
 1aec5d7:	4c 89 ee             	mov    %r13,%rsi
 1aec5da:	4c 89 e9             	mov    %r13,%rcx
 1aec5dd:	e8 9e d4 f7 04       	call   6a69a80 <Java_com_roblox_protocols_telemetrybindingsplatforminterface_generated_TelemetryBridge_telemetryData@@LIBROBLOX+0x5bfdde>
 1aec5e2:	84 c0                	test   %al,%al
 1aec5e4:	0f 84 40 01 00 00    	je     1aec72a <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25ac6>
 1aec5ea:	8a 4d c6             	mov    -0x3a(%rbp),%cl
 1aec5ed:	8a 45 af             	mov    -0x51(%rbp),%al
 1aec5f0:	08 c8                	or     %cl,%al
 1aec5f2:	75 10                	jne    1aec604 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25bec>
 1aec5f4:	4c 89 f7             	mov    %r14,%rdi
 1aec5f7:	31 f6                	xor    %esi,%esi
 1aec5f9:	4c 89 ea             	mov    %r13,%rdx
 1aec5fc:	e8 af 38 fd 04       	call   6abfeb0 <memset@plt>
 1aec601:	8a 4d c6             	mov    -0x3a(%rbp),%cl
 1aec604:	66 45 89 66 14       	mov    %r12w,0x14(%r14)
 1aec609:	4c 01 f3             	add    %r14,%rbx
 1aec60c:	49 89 5e 30          	mov    %rbx,0x30(%r14)
 1aec610:	4d 89 7e 28          	mov    %r15,0x28(%r14)
 1aec614:	4d 89 6e 58          	mov    %r13,0x58(%r14)
 1aec618:	0f 28 45 b0          	movaps -0x50(%rbp),%xmm0
 1aec61c:	41 0f 11 46 60       	movups %xmm0,0x60(%r14)
 1aec621:	48 8b 45 c0          	mov    -0x40(%rbp),%rax
 1aec625:	49 89 46 70          	mov    %rax,0x70(%r14)
 1aec629:	41 88 4e 39          	mov    %cl,0x39(%r14)
 1aec62d:	f0 49 83 4e 20 01    	lock orq $0x1,0x20(%r14)
 1aec633:	48 83 3d c5 da 59 06 	cmpq   $0x0,0x659dac5(%rip)        # 808a100 <__stop_ls_rbx_dyninit5@@Base+0xfb8d48>
 1aec63a:	00 
 1aec63b:	0f 84 ca 00 00 00    	je     1aec70b <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25ae5>
 1aec641:	41 0f b7 46 14       	movzwl 0x14(%r14),%eax
 1aec646:	49 0f af 46 28       	imul   0x28(%r14),%rax
 1aec64b:	49 8b 5e 30          	mov    0x30(%r14),%rbx
 1aec64f:	48 8d 88 ff ff 00 00 	lea    0xffff(%rax),%rcx
 1aec656:	48 c1 e9 10          	shr    $0x10,%rcx
 1aec65a:	48 3d 01 00 40 00    	cmp    $0x400001,%rax
 1aec660:	b8 3f 00 00 00       	mov    $0x3f,%eax
 1aec665:	48 0f 42 c1          	cmovb  %rcx,%rax
 1aec669:	4c 29 f3             	sub    %r14,%rbx
 1aec66c:	48 c1 eb 10          	shr    $0x10,%rbx
 1aec670:	48 01 c3             	add    %rax,%rbx
 1aec673:	45 89 f7             	mov    %r14d,%r15d
 1aec676:	41 c1 ef 10          	shr    $0x10,%r15d
 1aec67a:	41 81 e7 ff 1f 00 00 	and    $0x1fff,%r15d
 1aec681:	4d 89 f4             	mov    %r14,%r12
 1aec684:	49 c1 ec 1d          	shr    $0x1d,%r12
 1aec688:	4c 89 f7             	mov    %r14,%rdi
 1aec68b:	4c 89 e6             	mov    %r12,%rsi
 1aec68e:	4c 89 fa             	mov    %r15,%rdx
 1aec691:	48 89 d9             	mov    %rbx,%rcx
 1aec694:	e8 3f 09 00 00       	call   1aecfd8 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25218>
 1aec699:	84 c0                	test   %al,%al
 1aec69b:	74 7d                	je     1aec71a <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25ad6>
 1aec69d:	48 8b 55 10          	mov    0x10(%rbp),%rdx
 1aec6a1:	48 8b 4a 58          	mov    0x58(%rdx),%rcx
 1aec6a5:	48 8d 41 01          	lea    0x1(%rcx),%rax
 1aec6a9:	48 89 42 58          	mov    %rax,0x58(%rdx)
 1aec6ad:	48 3b 4a 50          	cmp    0x50(%rdx),%rcx
 1aec6b1:	7c 04                	jl     1aec6b7 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25b39>
 1aec6b3:	48 89 42 50          	mov    %rax,0x50(%rdx)
 1aec6b7:	48 ff 42 48          	incq   0x48(%rdx)
 1aec6bb:	4c 89 f7             	mov    %r14,%rdi
 1aec6be:	48 89 d3             	mov    %rdx,%rbx
 1aec6c1:	e8 71 0c 00 00       	call   1aed337 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x24eb9>
 1aec6c6:	48 8d 04 40          	lea    (%rax,%rax,2),%rax
 1aec6ca:	48 8d 04 c3          	lea    (%rbx,%rax,8),%rax
 1aec6ce:	48 05 a8 09 00 00    	add    $0x9a8,%rax
 1aec6d4:	48 8b 50 10          	mov    0x10(%rax),%rdx
 1aec6d8:	48 8d 4a 01          	lea    0x1(%rdx),%rcx
 1aec6dc:	48 89 48 10          	mov    %rcx,0x10(%rax)
 1aec6e0:	48 3b 50 08          	cmp    0x8(%rax),%rdx
 1aec6e4:	48 8b 15 15 9f 50 05 	mov    0x5509f15(%rip),%rdx        # 6ff6600 <strncat@plt+0x534ea0>
 1aec6eb:	7c 04                	jl     1aec6f1 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25aff>
 1aec6ed:	48 89 48 08          	mov    %rcx,0x8(%rax)
 1aec6f1:	48 ff 00             	incq   (%rax)
 1aec6f4:	eb 5b                	jmp    1aec751 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25a9f>
 1aec6f6:	48 8d 3d 43 40 5c 05 	lea    0x55c4043(%rip),%rdi        # 70b0740 <strncat@plt+0x5eefe0>
 1aec6fd:	e8 d9 ce f7 04       	call   6a695db <Java_com_roblox_protocols_telemetrybindingsplatforminterface_generated_TelemetryBridge_telemetryData@@LIBROBLOX+0x5bf939>
 1aec702:	48 8b 55 98          	mov    -0x68(%rbp),%rdx
 1aec706:	e9 e6 fc ff ff       	jmp    1aec3f1 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25dff>
 1aec70b:	e8 d9 e6 ff ff       	call   1aeade9 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x27407>
 1aec710:	84 c0                	test   %al,%al
 1aec712:	0f 85 29 ff ff ff    	jne    1aec641 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25baf>
 1aec718:	eb 10                	jmp    1aec72a <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25ac6>
 1aec71a:	31 ff                	xor    %edi,%edi
 1aec71c:	4c 89 e6             	mov    %r12,%rsi
 1aec71f:	4c 89 fa             	mov    %r15,%rdx
 1aec722:	48 89 d9             	mov    %rbx,%rcx
 1aec725:	e8 ae 08 00 00       	call   1aecfd8 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25218>
 1aec72a:	48 8b 45 c0          	mov    -0x40(%rbp),%rax
 1aec72e:	48 89 44 24 10       	mov    %rax,0x10(%rsp)
 1aec733:	0f 28 45 b0          	movaps -0x50(%rbp),%xmm0
 1aec737:	0f 11 04 24          	movups %xmm0,(%rsp)
 1aec73b:	4c 89 f7             	mov    %r14,%rdi
 1aec73e:	48 8b 75 a0          	mov    -0x60(%rbp),%rsi
 1aec742:	e8 6f da 4a 00       	call   1f9a1b6 <Java_com_roblox_client_LocalStorageManager_initStorageManagerNative@@LIBROBLOX+0x470e16>
 1aec747:	45 31 f6             	xor    %r14d,%r14d
 1aec74a:	48 8b 15 af 9e 50 05 	mov    0x5509eaf(%rip),%rdx        # 6ff6600 <strncat@plt+0x534ea0>
 1aec751:	48 8b 02             	mov    (%rdx),%rax
 1aec754:	48 3b 45 d0          	cmp    -0x30(%rbp),%rax
 1aec758:	75 12                	jne    1aec76c <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25a84>
 1aec75a:	4c 89 f0             	mov    %r14,%rax
 1aec75d:	48 83 c4 58          	add    $0x58,%rsp
 1aec761:	5b                   	pop    %rbx
 1aec762:	41 5c                	pop    %r12
 1aec764:	41 5d                	pop    %r13
 1aec766:	41 5e                	pop    %r14
 1aec768:	41 5f                	pop    %r15
 1aec76a:	5d                   	pop    %rbp
 1aec76b:	c3                   	ret
 1aec76c:	e8 3f 49 fd 04       	call   6ac10b0 <__stack_chk_fail@plt>
 1aec771:	55                   	push   %rbp
 1aec772:	48 89 e5             	mov    %rsp,%rbp
 1aec775:	41 57                	push   %r15
 1aec777:	41 56                	push   %r14
 1aec779:	41 55                	push   %r13
 1aec77b:	41 54                	push   %r12
 1aec77d:	53                   	push   %rbx
 1aec77e:	48 83 ec 58          	sub    $0x58,%rsp
 1aec782:	48 89 cb             	mov    %rcx,%rbx
 1aec785:	41 89 d5             	mov    %edx,%r13d
 1aec788:	49 89 f4             	mov    %rsi,%r12
 1aec78b:	49 89 ff             	mov    %rdi,%r15
 1aec78e:	48 8b 4d 10          	mov    0x10(%rbp),%rcx
 1aec792:	4c 8b 35 67 9e 50 05 	mov    0x5509e67(%rip),%r14        # 6ff6600 <strncat@plt+0x534ea0>
 1aec799:	49 8b 06             	mov    (%r14),%rax
 1aec79c:	48 89 45 d0          	mov    %rax,-0x30(%rbp)
 1aec7a0:	48 89 0c 24          	mov    %rcx,(%rsp)
 1aec7a4:	48 89 d9             	mov    %rbx,%rcx
 1aec7a7:	4c 89 45 90          	mov    %r8,-0x70(%rbp)
 1aec7ab:	44 89 4d b4          	mov    %r9d,-0x4c(%rbp)
 1aec7af:	e8 b1 02 00 00       	call   1aeca65 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x2578b>
 1aec7b4:	48 85 c0             	test   %rax,%rax
 1aec7b7:	75 22                	jne    1aec7db <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25a15>
 1aec7b9:	45 89 ee             	mov    %r13d,%r14d
 1aec7bc:	4c 89 7d b8          	mov    %r15,-0x48(%rbp)
 1aec7c0:	4c 8b 6d 90          	mov    -0x70(%rbp),%r13
 1aec7c4:	48 85 db             	test   %rbx,%rbx
 1aec7c7:	75 09                	jne    1aec7d2 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25a1e>
 1aec7c9:	e8 01 db ff ff       	call   1aea2cf <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x27f21>
 1aec7ce:	84 c0                	test   %al,%al
 1aec7d0:	74 25                	je     1aec7f7 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x259f9>
 1aec7d2:	31 c0                	xor    %eax,%eax
 1aec7d4:	4c 8b 35 25 9e 50 05 	mov    0x5509e25(%rip),%r14        # 6ff6600 <strncat@plt+0x534ea0>
 1aec7db:	49 8b 0e             	mov    (%r14),%rcx
 1aec7de:	48 3b 4d d0          	cmp    -0x30(%rbp),%rcx
 1aec7e2:	0f 85 78 02 00 00    	jne    1aeca60 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x25790>
 1aec7e8:	48 83 c4 58          	add    $0x58,%rsp
 1aec7ec:	5b                   	pop    %rbx
 1aec7ed:	41 5c                	pop    %r12
 1aec7ef:	41 5d                	pop    %r13
 1aec7f1:	41 5e                	pop    %r14
 1aec7f3:	41 5f                	pop    %r15
 1aec7f5:	5d                   	pop    %rbp
 1aec7f6:	c3                   	ret
 1aec7f7:	48 8b 5d b8          	mov    -0x48(%rbp),%rbx
 1aec7fb:	4c 8b 3b             	mov    (%rbx),%r15
 1aec7fe:	48                   	rex.W
 1aec7ff:	8d                   	.byte 0x8d
```

### 8.7 2c70190 (abort)

```text

recon/tmp/lib/x86_64/libroblox.unpacked.so:     file format elf64-x86-64


Disassembly of section .text:

0000000002c70190 <Java_com_google_androidgamesdk_GameActivity_initializeNativeCode@@LIBROBLOX+0x72440>:
 2c70190:	e8 9b f6 e4 03       	call   6abf830 <abort@plt>
 2c70195:	e8 96 f6 e4 03       	call   6abf830 <abort@plt>
 2c7019a:	e8 91 f6 e4 03       	call   6abf830 <abort@plt>
 2c7019f:	e8 8c f6 e4 03       	call   6abf830 <abort@plt>
 2c701a4:	cc                   	int3
 2c701a5:	cc                   	int3
 2c701a6:	cc                   	int3
 2c701a7:	cc                   	int3
 2c701a8:	cc                   	int3
 2c701a9:	cc                   	int3
 2c701aa:	cc                   	int3
 2c701ab:	cc                   	int3
 2c701ac:	cc                   	int3
 2c701ad:	cc                   	int3
 2c701ae:	cc                   	int3
 2c701af:	cc                   	int3
 2c701b0:	80 3d 5d 0d 48 04 01 	cmpb   $0x1,0x4480d5d(%rip)        # 70f0f14 <__stop_ls_rbx_dyninit5@@Base+0x1fb5c>
 2c701b7:	75 17                	jne    2c701d0 <Java_com_google_androidgamesdk_GameActivity_initializeNativeCode@@LIBROBLOX+0x72480>
 2c701b9:	50                   	push   %rax
 2c701ba:	8b 3d 58 0d 48 04    	mov    0x4480d58(%rip),%edi        # 70f0f18 <__stop_ls_rbx_dyninit5@@Base+0x1fb60>
```

---

## 9. Hard-clause compliance: address → pasted evidence

Every static address cited above is present in the pasted evidence in §8. Values such as `0x3e8`, `0x1000`, `0x10000`, `0x101d0`, `0x210350`, and `0x240000` are run-time values, not code addresses; the instruction that produces or consumes each of them is in §8.2/§8.4.

| Address or address group | Pasted in |
|---|---|
| `1b121f0` (anchor symbol) | §8.1 (`nm`, `readelf --dyn-syms`) |
| `1aeb007`, `1aeb037`, `1aeb046`, `1aeb04b`, `1aeb04e`, `1aeb055`, `1aeb07d`, `1aeb09d`, `1aeb0c2`, `1aeb0d9`, `1aeb0f8`, `1aeb13f`, `1aeb16f`, `1aeb175`, `1aeb198`, `1aeb1e3`, `1aeb1ff`, `1aeb245`, `1aeb276`, `1aeb29a`, `1aeb2e3`, `1aeb2ea`, `1aeb2f3`, `1aeb2fa`, `1aeb30a` | §8.2 (`objdump` `1aeb007` region) |
| `1aeb37e` | §8.3 (`objdump` `1aeb37e`) |
| `1ae9d11`, `1ae9d16`, `1ae9d1b`, `1ae9d20`, `1ae9d27`, `1ae9d2e`, `1ae9d58`, `0x70b0960`, `0x70b0968`, `6abf8e0` | §8.4 (`objdump` `1ae9d11` region) |
| `1aecc29`, `1aecc5a`, `1aecc61`, `1aecc67`, `1aecc6c`, `1aecc74`, `1aecc76`, `1aecc79`, `1aeccd8`, `1aecd00`, `1aecd26`, `1aecd2b`, `1aecd2e`, `1aecd6e`, `1aecd7d`, `1aecd88`, `1aecd8d`, `0x70b0620`, `0x70b0628`, `6a695db` | §8.5 (`objdump` `1aecc29` region) |
| `1aec3a3`, `1aec4d4`, `1aec4d9`, `1aec747`, `1aec771`, `1aec7b7`, `1aec7c9`, `1aec7d0`, `1aec7d2`, `1aec7db`, `1aec7f6`, `1aec7f7` | §8.6 (`objdump` `1aec3a3..1aec7ff` region) |
| `2c70190` | §8.7 (`objdump` `2c70190`) |
| `0x808a0a0`, `6ac10b0`, `3f6529`, `6ff6600` | §8.2 (`1aeb007` region, in comments/operands) |

### Runtime-address mapping note

The raw logs contain runtime addresses. They are not separate static addresses; each is `BASE + file vaddr`. The interpreted ones are:

```text
BASE = 0x7fffeeba8000
0x7ffff06944d9 - BASE = 0x1aec4d9   (caller after call 1aecc29 at 1aec4d4)
0x7ffff0692ed0 - BASE = 0x1aeaed0   (first/early caller)
0x7ffff0691d27 - BASE = 0x1ae9d27   (watch PC: store at 1ae9d20 completed)
0x7ffff0691d2e - BASE = 0x1ae9d2e   (watch PC: store at 1ae9d27 completed)
0x7ffff1818190 - BASE = 0x2c70190   (abort frame #0)
```

The remaining frames in the abort backtrace are left as raw log output; this gate does not make a causal claim about them. The only abort address used is `2c70190`, pasted in §8.7.

---

## 10. Stop condition

**Phase 1.8j is complete.** The classification is **OTHER**. No fix was applied. Phase 1.8k, Phase 1.9, and Phase 2b are **not started**. Phase 2b remains blocked on manual IDA/Ghidra work for `luau_load`, `TaskScheduler`, `DataModel`, and `lua_state_marker` on unpublished build `2.748.1527`.

---

## Appendix: deliverable inventory

| Deliverable | Path |
|---|---|
| `.gitignore` fix | `.gitignore` |
| Version manifest (unchanged; hashes verified) | `versions/ca6822c705888047e066bb9cfbb883cf316cc75a324680aff0cbd2b554771ab4.json` |
| 1.8c record correction | `docs/PHASE_1_8C_GATE.md` |
| 1.8h corrected record + full rerun log | `docs/PHASE_1_8H_GATE.md` |
| 1.8i corrected record + full rerun log | `docs/PHASE_1_8I_GATE.md` |
| 1.8j gate (this file) | `docs/PHASE_1_8J_GATE.md` |
| Operational status | `docs/HANDOFF.md`, `README.md` |
| 1.8j probe script | `/tmp/probe_1_8j.gdb` and `recon/logs/probe_1_8j.gdb` |
| 1.8j probe log | `/tmp/probe_1_8j.log` and `recon/logs/probe_1_8j.log` |
| 1.8j writer-watch probe + log | `recon/logs/probe_1_8j_watch.gdb`, `recon/logs/probe_1_8j_watch.log` |
| 1.8h/1.8i reconstructed probes + logs | `recon/logs/probe_1_8h.gdb`, `.log`; `recon/logs/probe_1_8i.gdb`, `.log` |
| Build/prepare logs | `recon/logs/build_1_8j.log`, `recon/logs/prepare_1_8j.log` |
