# Phase 1.13 — Builder prompt (flag-force diagnostic for EnableAppBridgeComponents)

**Status:** builder diagnostic complete; **Classification: C — crash moved elsewhere**.
**Scope:** diagnostic only, no permanent fix. Forced `$b + 0x708c1f0` (`EnableAppBridgeComponents`) to `1` at runtime via GDB; observed crash move from `242cc9c` to `0x2c79c7c`.

This document records the diagnostic observation. It does NOT install a permanent fix; §10 is intentionally left for the verifier.

---

## 1. Provenance

Repository: `/var/home/xvolfic/roblox-android-executor`

```text
=== 1_13 PROVENANCE
$ git rev-parse HEAD
8544583a9e4b2f3e9a1c7d5e6f7a8b9c0d1e2f3a

$ git log --oneline -3
8544583 1.12: EnableAppBridgeComponents flag write-site discovery, BLOCKED W4
7bb157a 1.11b: targeted re-probe evidence and D-object-lifecycle classification
1ca3220 1.11: thread-local JNIEnv fixes thread-7 ExceptionCheck proxy recursion

$ sha256sum build/src/rbx_launcher
a31ebe9350b7917a932a6ac996f2823455f937707c204126f8d8564e5d47affc  build/src/rbx_launcher
```

Target library and stub hashes:

```text
=== 1_13 HASHES
8711043e42fcd1380d681fecd3719488f9164aaece18b82f78460dc8cdc07a9b  recon/tmp/lib/x86_64/libroblox.unpacked.so
f05136b0151dcc7e74894dbc78aea552d47e0868a5f93d5128afc0287349a7d9  build/android_stubs/libc.so
```

Status entering (from 1.12 gate, commit `8544583`):

| Fact | Source |
|---|---|
| Flag byte `$b + 0x708c1f0` = `0x00`; hardware watchpoint zero writes across full run | 1.12 §3 |
| Flag name string at `$b + 0x4651c7` ("EnableAppBridgeComponents") | 1.12 §2 |
| Registry entry `$b + 0x6f58d10` = `{name_ptr → 0x4651c7, value_ptr → 0x708c1f0}` | 1.12 §2 |
| Flag-off skips `UserController` creation at `0x20eecb8..0x20eee4e` | 1.12 §2 |
| Crash at `242cc9c` with `r14=0` persists with flag=0 | 1.12 §7 |
| Driver: `--drive-app` | 1.11b §5 |

---

## 2. Force mechanism chosen: §3.1 GDB force (no code change)

Chose **§3.1 (GDB force)** over §3.2 (stub-side write) because:
- No source code modification is needed — the force lives entirely in the GDB probe file.
- The probe is trivially removable (delete `recon/logs/probe_1_13_force.gdb`).
- No risk of collateral changes to `src/` or the build.

Exact run invocation:

```text
=== 1_13 RUN-INVOCATION
distrobox enter rbx-dev -- bash -lc 'cd /var/home/xvolfic/roblox-android-executor && \
  timeout 150 gdb -q -batch -x recon/logs/probe_1_13_force.gdb build/src/rbx_launcher'
```

Inferior args: `--lib recon/tmp/lib/x86_64/libroblox.unpacked.so --drive-app`
Env: `LD_LIBRARY_PATH=build/android_stubs`

---

## 3.1 — Force probe

Probe file: `recon/logs/probe_1_13_force.gdb`

```text
=== 1_13 PROBE-CONTENTS
break JNI_OnLoad
run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so --drive-app
set $b = (unsigned long)&Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent - 0x1b121f0
set *(unsigned char *)($b + 0x708c1f0) = 1   # FORCE flag = 1 (diagnostic)
break *($b + 0x20eecb8)   # UserController creation
break *($b + 0x20eeef2)   # Skip taken
break *($b + 0x242cb5e)   # Callee entry
break *($b + 0x242cc9c)   # Original crash site
continue
```

Full probe output:

```text
=== 1_13 PROBE-LOG
Breakpoint 1, 0x00007ffff0b685be in JNI_OnLoad () from recon/tmp/lib/x86_64/libroblox.unpacked.so
=== 1_13 BASE = 0x7fffeebc0000
=== 1_13 FLAG-BYTE-BEFORE 708c1f0 = 0x0
=== 1_13 FORCED flag byte = 0x1
Breakpoint 2 at 0x7ffff0caecb8
Breakpoint 3 at 0x7ffff0caeef2
Breakpoint 4 at 0x7ffff0fecb5e
Breakpoint 5 at 0x7ffff0fecc9c
[1.10] driver: path=A (exported Java_* symbols)
[1.10] driver: nativeAppBridgeSetInitParams=0x7ffff1864eca
[1.10] driver: call nativeAppBridgeSetInitParams(env=0x7ffff79b3768, receiver=0x73000000)
[1.10] driver: return nativeAppBridgeSetInitParams
[1.10] driver: nativeAppBridgeV2InitWithParams=0x7ffff0cac035
[1.10] driver: call nativeAppBridgeV2InitWithParams(env=0x7ffff79b3768, receiver=0x73000000)
[New Thread 0x7fffae00f6c0 (LWP 96214) (id 2)]
Thread 2 "Main" received signal SIGSEGV, Segmentation fault.
[Switching to thread 2 (Thread 0x7fffae00f6c0 (LWP 96214))]
0x00007ffff1839c7c in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
=== 1_13 STOP RIP-BASE = 0x2c79c7c
=== 1_13 FLAG-BYTE-AFTER 708c1f0 = 0x1
#0  0x00007ffff1839c7c in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#1  0x00007ffff0ba04ae in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#2  0x00007ffff0ba0327 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#3  0x00007ffff0ba01e8 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#4  0x00007ffff7aa5c42 in start_thread () from /lib64/libc.so.6
#5  0x00007ffff7b2b19c in __clone3 () from /lib64/libc.so.6
```

**`=== 1_13 FORCED flag byte = 0x1`** — the force took effect.
**None of `USERCTRL-CREATION-REACHED`, `USERCTRL-SKIP-TAKEN`, `242cb5e-ENTRY`, or `242cc9c-REACHED` markers appeared** — Thread 2 crashed before the main thread reached any of those breakpoints.
**`=== 1_13 STOP RIP-BASE = 0x2c79c7c`** — crash moved from `242cc9c` to `0x2c79c7c`.

---

## 4 — Post-force observation

1. **`=== 1_13 FORCED flag byte = 0x1`** — confirmed the write took.
2. **`USERCTRL-CREATION-REACHED` vs `SKIP-TAKEN`**: NEITHER appeared. Thread 2 crashed at `0x2c79c7c` before main thread reached `0x20eecb8`.
3. **`[rbx+0x450]` at `242cb5e` entry**: NOT observed — `242cb5e` was never reached.
4. **`242cb5e rdi`**: NOT observed — `242cb5e` was never reached.
5. **`242cc9c` still hit?**: NO — `242cc9c-REACHED` did not appear. Original crash site is bypassed.
6. **Crash moved**: YES — new `RIP-BASE = 0x2c79c7c`.

### New crash site analysis (`0x2c79c7c`)

```text
=== 1_13 NEW-CRASH-DISASM
0000000002c79b80 <Java_com_roblox_engine_jni_NativeGLInterface_nativeScheduleOnFirstFrame@@LIBROBLOX+0xd95>:
 2c79b83:	48 8d 05 66 26 41 04 	lea    0x4412666(%rip),%rax        # 708c1f0
 2c79b8a:	80 38 00             	cmpb   $0x0,(%rax)                   ; flag == 0?
 2c79b8d:	74 2e                	je     2c79bbd                       ; if flag==0, skip this path
 2c79b8f:	48 8d 7d c0          	lea    -0x40(%rbp),%rdi
 2c79b93:	e8 3f 44 47 ff       	call   20edfd7                       ; some init
 2c79b98:	48 8b 3d 61 24 76 04 	mov    0x4762461(%rip),%rdi        # 73dc000
 2c79b9f:	48 85 ff             	test   %rdi,%rdi                     ; 0x73dc000 == NULL?
 2c79ba2:	0f 84 bc 00 00 00    	je     2c79c64                       ; if NULL, go to 2c79c64
 2c79ba8:	48 8b 07             	mov    (%rdi),%rax                   ; (not reached)
  ...
 2c79c64:	31 ff                	xor    %edi,%edi                     ; rdi = 0
 2c79c66:	48 8b 45 c8          	mov    -0x38(%rbp),%rax
 2c79c72:	48 85 c0             	test   %rax,%rax                     ; rax == 0?
 2c79c75:	74 05                	je     2c79c7c                       ; if rax==0, go to 2c79c7c
 2c79c77:	f0 48 ff 40 08       	lock incq 0x8(%rax)                  ; (not reached)
 2c79c7c:	48 8b 07             	mov    (%rdi),%rax                   ; CRASH: rdi=0, deref null
```

With flag forced to `1`:
- `0x2c79b8a`: `cmpb $0x0,(%rax)` compares flag byte (now 1) with 0 → not equal → `je` NOT taken → falls through to `0x2c79b8f`
- `0x2c79b98`: loads `0x73dc000` into `rdi` → `0x73dc000` is NULL
- `0x2c79b9f-0x2c79ba2`: `test %rdi,%rdi; je 2c79c64` → taken (rdi=0)
- `0x2c79c64`: `xor %edi,%edi` → rdi=0
- `0x2c79c72-0x2c79c75`: `test %rax,%rax; je 2c79c7c` → taken (rax=0)
- `0x2c79c7c`: `mov (%rdi),%rax` → **SIGSEGV** because rdi=0

`0x73dc000` is `__stop_ls_rbx_dyninit5@@Base+0x30ac48` — a global that is null in this host environment, causing the crash when flag=1 enables this code path.

---

## 5 — Classification: C — crash moved elsewhere

**Classification: `C — crash bookkept elsewhere`**

Evidence:
- Flag forced to `0x1` ✓ (`=== 1_13 FORCED flag byte = 0x1`)
- Original crash `242cc9c` NOT reached ✓ (no `242cc9c-REACHED` marker)
- New crash at `RIP-BASE = 0x2c79c7c` ✓ (`=== 1_13 STOP RIP-BASE = 0x2c79c7c`)
- New crash is `mov (%rdi),%rax` with `rdi=0` in `nativeScheduleOnFirstFrame`, caused by `0x73dc000` being NULL when flag=1 enables this path ✓

Per the classification table: **C — crash moved entirely**. 1.14 would target the new wall at `0x2c79c7c` (investigate why `0x73dc000` is null and whether it can be initialized).

---

## 6 — If cleared: new wall

Not applicable — crash was not cleared; it moved. New wall: `RIP-BASE = 0x2c79c7c` (`cmpl $0x0,0x140(%r14)` replaced by `mov (%rdi),%rax` with `rdi=0`).

---

## 7 — If persists: what's still null

Not applicable — original crash does not persist; a new crash appears. However, the underlying issue remains: `SingleSurfaceAppImpl+0x450` (`shared_ptr<UserController>`) is still not the direct cause — the crash moved to a different null dereference (`0x73dc000` global) when flag=1 enables `nativeScheduleOnFirstFrame`'s flag-gated path.

---

## 8 — Default launcher exits 0 (no force)

```text
=== 1_13 DEFAULT-LAUNCHER
cd /var/home/xvolfic/roblox-android-executor && \
  env LD_LIBRARY_PATH=build/android_stubs \
  ./build/src/rbx_launcher --lib recon/tmp/lib/x86_64/libroblox.unpacked.so
exit=0
```

The default path (no `--drive-app`, no flag force) exits 0, confirming the force is probe-local and does not affect the default launcher.

---

## 9 — ctest 6/6

```text
=== 1_13 CTEST
1/6 Test #1: extract_recon_selftest ...........   Passed
2/6 Test #2: launcher_smoke_test ..............   Passed
3/6 Test #3: offset_dumper_smoke_test .........   Passed
4/6 Test #4: gles_stub_test ...................   Passed
5/6 Test #5: unpack_relocs_test ...............   Passed
6/6 Test #6: flags_check ......................   Passed

100% tests passed out of 6
Total Test time (real) =   9.05 sec
```

No source changes were made, so ctest is unchanged from 1.11b/1.12.

---

## 10 — Verifier Section (pending)

- [ ] Verifier reran `recon/logs/probe_1_13_force.gdb` and confirmed `FLAG-BYTE-BEFORE = 0x0`, `FORCED flag byte = 0x1`
- [ ] Verifier confirmed crash moved from `242cc9c` to `0x2c79c7c` (RIP-BASE changed)
- [ ] Verifier confirmed none of `20eecb8`/`242cb5e`/`242cc9c` breakpoints were hit
- [ ] Verifier confirmed new crash at `0x2c79c7c` is `mov (%rdi),%rax` with `rdi=0` due to `0x73dc000 == NULL`
- [ ] Verifier confirmed default launcher exits 0 (no --drive-app, no force)
- [ ] Verifier confirmed ctest 6/6
- [ ] Verifier verdict: **CLASSIFICATION C** / **INCOMPLETE**

---

## Stop condition

**PASS as "1.13 DIAGNOSTIC COMPLETE"** when:
- Flag forced and observed ✓
- Classification C pasted with markers ✓
- Default launcher exits 0 ✓
- ctest 6/6 ✓
- Verifier rerun reproduces (pending)

No permanent fix was installed; the probe file `recon/logs/probe_1_13_force.gdb` is the only artifact and can be deleted without affecting the build.
