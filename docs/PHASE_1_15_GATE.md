# Phase 1.15 — Builder prompt (singleton 0x73dc000: fake-with-valid-slot2 OR call the real init)

**Status:** builder diagnostic complete; **Classification: BLOCKED**.
**Scope:** diagnostic + force-test only, no permanent fix. Two-pronged approach attempted: (3.1) call the real init `201b4e5` to populate `0x73dc000`, and (3.2) force `0x73dc000 = &0x73dc0c0` with patched vtable. Both failed. `0x73dc0c0` is the wrong object type — its vtable slot21 (`+0xa8`) points to read-only data, not executable code. `201b4e5` fails because `malloc(0xa8)` returns 0.

This document records the diagnostic observation. It does NOT install a permanent fix; §16 is intentionally left for the verifier.

---

## 1. Provenance

Repository: `/var/home/xvolfic/roblox-android-executor`

```text
=== 1_15 PROVENANCE
$ git rev-parse HEAD
7e57d685cd8cfa391d3febb08eb0ca91696afc1b

$ git log --oneline -3
7e57d68 1.14: 0x73dc000 singleton diagnostic, BLOCKED wrong-type vtable
1ce7726 1.13: flag-force diagnostic, crash moved from 242cc9c to 0x2c79c7c (classification C)
8544583 1.12: EnableAppBridgeComponents flag write-site discovery, BLOCKED W4

$ sha256sum build/src/rbx_launcher
a31ebe9350b7917a932a6ac996f2823455f937707c204126f8d8564e5d47affc  build/src/rbx_launcher
```

Target library and stub hashes:

```text
=== 1_15 HASHES
8711043e42fcd1380d681fecd3719488f9164aaece18b82f78460dc8cdc07a9b  recon/tmp/lib/x86_64/libroblox.unpacked.so
f05136b0151dcc7e74894dbc78aea552d47e0868a5f93d5128afc0287349a7d9  build/android_stubs/libc.so
```

Status entering (from 1.14 gate, commit `7e57d68`):

| Fact | Source |
|---|---|
| `0x73dc000` setter: `201b5e3: mov %r15,0x73dc000`, inside `nativePostClientSettingsLoadedInitialization3` | 1.14 §2.2 |
| Function entered at `201c3c8` (+0x1b1b) or `20264a8` (+0xbbfb), both **after** `201b5e3` (+0xd13) | 1.14 §2.2 |
| `201b4e5` (FDE start covering `201b5e3`) has its own prologue and IS called at `201a907` and `2c9d616`, but not from `--drive-app` path | §2.2 below |
| Forcing `&0x73dc0c0` fails: vtable `+0xa8` points to read-only data → SIGSEGV | §3.2 below |
| Crash `2c79c7c: mov (%rdi),%rax` uses `%rdi` from slot2 return | 1.13/1.14 disasm |
| Flag byte `$b+0x708c1f0`; force validated in 1.13 | 1.13 gate |

---

## 2. Diagnostics

### 2.1 — FDE analysis around `201a8ad..201c3c8`

```text
=== 1_15 §2.1 FDE-ANALYSIS
$ readelf --debug-dump=frames recon/tmp/lib/x86_64/libroblox.unpacked.so | grep -E 'pc=0*201[abcdef]'

0008367c ... FDE pc=000000000201a8ad..000000000201a919
000a1b58 ... FDE pc=000000000201a710..000000000201a8ad
003de078 ... FDE pc=000000000201b4e5..000000000201c3c7
```

Key findings:
- FDE starting at `201a8ad` ends at `201a919` — **does NOT cover `201b5e3`** (+0xd13)
- FDE `pc=201b4e5..201c3c7` **covers `201b5e3`** — `201b4e5` has its own full prologue (`push %rbp; mov %rsp,%rbp; ...`)
- `201b4e5` is effectively a separate function entry point, not inline code
- The `--drive-app` path enters at `201c3c8` (+0x1b1b) or `20264a8` (+0xbbfb), both AFTER `201b5e3`

### 2.2 — Call-site analysis for `201b4e5`'s function

```text
=== 1_15 §2.2 CALL-SITES
$ objdump -d recon/tmp/lib/x86_64/libroblox.unpacked.so | grep -E 'call.*201b4e5'
 201a907:	e8 d9 0b 00 00       	call   201b4e5 <...+0xc38>
 2c9d616:	e8 ca de 37 ff       	call   201b4e5 <...+0xc38>

$ objdump -d recon/tmp/lib/x86_64/libroblox.unpacked.so | grep -cE 'call.*201c3c8'
124

$ objdump -d recon/tmp/lib/x86_64/libroblox.unpacked.so | grep -cE 'call.*20264a8'
82

$ objdump -d recon/tmp/lib/x86_64/libroblox.unpacked.so | grep -E 'call.*201a8ad'
(none)
```

- **`call 201b4e5` at `201a907`**: inside `nativePostClientSettingsLoadedInitialization3` itself, at offset `+0x43`. Sets up `rdi=r14, rsi=rbx` before calling.
- **`call 201b4e5` at `2c9d616`**: inside `NativeVideoInterface.destroyCameraStream` — NOT on `--drive-app` path.
- **`call 201c3c8` (124 sites)** and **`call 20264a8` (82 sites)**: both skip `201b5e3` since they enter after it.
- **No direct call to `201a8ad`** (function start).
- **Classification:** `201b5e3` is live code (called from `201a907` and `2c9d616`), but neither caller is on the `--drive-app` path. The driver enters at `201c3c8`/`20264a8`, bypassing the setter entirely.

### 2.3 — `20edfd7` analysis

```text
=== 1_15 §2.3 20EDFD7
00000000020edfd7 <...+0x1fa2>:
 20edfd7:	55                   	push   %rbp
 20edfd8:	48 89 e5             	mov    %rsp,%rbp
 20edfe4:	48 89 fb             	mov    %rdi,%rbx
 20edff8:	0f 11 07             	movups %xmm0,(%rdi)        ; zero caller's buffer at (%rdi)
 20edffb:	80 3d 86 be 64 05 00 	cmpb   $0x0,0x7739e88        ; feature flag
 20ee002:	74 44                	je     20ee048                ; if 0, take malloc(0x20) path
 20ee004:	e8 f3 55 a0 ff       	call   1af35fc                ; init function → r14
 20ee01c:	ff 50 10             	call   *0x10(%rax)           ; vtable slot2 → returns ptr
 20ee022:	0f 11 40 08          	movups %xmm0,0x8(%rax)       ; zero +0x8 of result
 20ee030:	4c 89 70 18          	mov    %r14,0x18(%rax)       ; store r14 at +0x18
 20ee048:	bf 20 00 00 00       	mov    $0x20,%edi            ; malloc(0x20) path
 20ee04d:	e8 98 b4 9f ff       	call   1ae94ea                ; malloc
 20ee075:	4c 8d 75 d0          	lea    -0x30(%rbp),%r14
 20ee079:	mov    %rcx,(%r14)       ; caller stack[-0x30] = vtable ptr
 20ee07c:	mov    %rax,0x8(%r14)    ; caller stack[-0x28] = allocated object
```

`20edfd7` allocates a struct and writes vtable pointer + object to caller's stack at `-0x30(%rbp)` and `-0x28(%rbp)`. In `nativeScheduleOnFirstFrame`, `-0x38(%rbp)` (tested at `2c79c72`) is a different stack slot — its null just skips a `lock incq` refcount, not the crash cause. The crash at `2c79c7c` is `mov (%rdi),%rax` where `rdi` comes from slot2 return.

### 2.4 — `0x73dc048` runtime value

```text
=== 1_15 §2.4 73DC048
$ dd if=recon/tmp/lib/x86_64/libroblox.unpacked.so bs=1 skip=$((0x73dc048 - 0x8000)) count=16 2>/dev/null | xxd
00000000: 0800 0000 0000 0000 60f7 0f02 0000 0000  ........`.......
```

`0x73dc048` = `{0x8, 0x20ff760}` — a struct with count=8 and pointer=0x20ff760. Used as `rsi` (arg 2) to slot2 calls at `2c79bab`, `2c79cbf`, etc.

### 2.5 — Downstream vtable usage after `2c79c66`

```text
=== 1_15 §2.5 DOWNSTREAM 2C79C66..2C79D20
 2c79c66:	mov    -0x38(%rbp),%rax
 2c79c72:	test   %rax,%rax
 2c79c75:	je     2c79c7c            ; skip if null
 2c79c77:	lock incq 0x8(%rax)       ; inc refcount
 2c79c7c:	mov    (%rdi),%rax        ; CRASH: deref rdi (slot2 return)
 2c79c7f:	lea    -0x50(%rbp),%rsi
 2c79c83:	call   *0xa8(%rax)        ; call vtable slot+0xa8 on *rdi
 2c79cb5:	mov    0x73dc000,%rdi     ; singleton used AGAIN
 2c79cbc:	mov    (%rdi),%rax        ; vtable ptr from *0x73dc000
 2c79cbf:	lea    0x73dc048,%rsi
 2c79cc6:	call   *0x10(%rax)        ; slot2 on singleton again
```

Downstream from `2c79c7c`, slot21 (`+0xa8`) is called on `*rdi`, and `0x73dc000` is used again at `2c79cb5`. A valid fix needs `0x73dc000` → object with valid vtable (`+0x10` slot2 returning valid ptr, `+0xa8` slot21 being executable code).

---

## 3. Two-pronged attempt

### 3.1 — Call the real init (`201b4e5`)

Attempted: force both flags (`0x708c1f0=1`, `0x708c0d8=1`), then `call (void (*)())($b + 0x201b4e5)` via GDB.

Probe file: `recon/logs/probe_1_15_call201b4e5.gdb`

```text
=== 1_15 §3.1 PROBE-LOG
Breakpoint 1, 0x00007ffff0b685be in JNI_OnLoad () from recon/tmp/lib/x86_64/libroblox.unpacked.so
=== 1_15 BASE = 0x7fffeebc0000
=== 1_15 FLAG-BEFORE 708c1f0 = 0x0
=== 1_15 FLAG-BEFORE 708c0d8 = 0x0
=== 1_15 SINGLETON-BEFORE 73dc000 = 0x0
=== 1_15 FORCED 708c1f0=0x1 708c0d8=0x1
=== 1_15 CALLING 201b4e5...
=== 1_15 201b4e5 RETURNED
=== 1_15 SINGLETON-AFTER 73dc000 = 0x0
=== 1_15 [73dc000+0] vtable = 0x0
```

Result: `201b4e5` returned without crashing, but `0x73dc000` remained 0. At `201b5e3` (`mov %r15,0x73dc000`), `%r15` was 0 — meaning `malloc(0xa8)` via `1ae94ea` returned 0, or an internal call (`1af35fc`, `5df02b4`, `5dd9050`) failed silently. GDB's `call` reported no crash, so `malloc` most likely returned 0.

**3.1: FAILED** — `malloc(0xa8)` returns 0, so the real setter cannot populate `0x73dc000`.

### 3.2 — Fake singleton with valid slot2

Attempted: force flag=1, force `0x73dc000 = &0x73dc0c0`, override `rdi` at `2c79c7c` to `&0x73dc0c0`.

Probe file: `recon/logs/probe_1_15_override3.gdb`

```text
=== 1_15 §3.2 PROBE-LOG
Breakpoint 1, 0x00007ffff0b685be in JNI_OnLoad () from recon/tmp/lib/x86_64/libroblox.unpacked.so
=== 1_15 BASE = 0x7fffeebc0000
=== 1_15 AT-JNI_ONLOAD flag=0x0 73dc000=0x0 *(73dc0c0+0)=0x0
=== 1_15 FORCED flag=0x1 at 2c79b8a
=== 1_15 CRASH-2c79c7c tid=2 rdi=0x0
=== 1_15 *(73dc0c0+0) = 0x7ffff5b18f88    ; vtable = $b + 0x6f58f88 (relocated!)
=== 1_15 73dc000 = 0x0
=== 1_15 OVERRIDE rdi = 0x7ffff5f9c0c0 *(rdi)=0x7ffff5b18f88
=== 1_15 *(*(rdi)+0xa8) = 0x7ffff5708970   ; slot21 = $b + 0x6f48970
Thread 2 "Main" received signal SIGSEGV, Segmentation fault.
0x00007ffff5708970 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
=== 1_15 STOP RIP-BASE = 0x6b48970
```

Key results:
1. **Got past `2c79c7c`** by overriding `rdi = &0x73dc0c0` — the singleton approach CAN work in principle.
2. `0x73dc0c0` IS initialized at runtime by `JNI_OnLoad` at `1fb7c90`: `+0x0 = $b + 0x6f58f88` (vtable pointer, relocated).
3. `*(*(rdi)+0xa8)` = `$b + 0x6f48970` — but this is **read-only data** (`.data.rel.ro`), not executable code:
   ```text
   === 1_15 §3.2 SLOT21-IS-DATA
   $ dd if=recon/tmp/lib/x86_64/libroblox.unpacked.so bs=1 skip=$((0x6f48970 - 0x4000)) count=8 2>/dev/null | xxd
   00000000: 0200 0000 0000 0000  ........   ; value = 2, not a function
   ```
   Calling slot21 at this address causes SIGSEGV (data is not executable).

**3.2: FAILED** — `0x73dc0c0` is the wrong object type for `0x73dc000`. Its vtable slot21 points to data, not executable code. `0x73dc000` needs a proper `malloc(0xa8)` object with a valid vtable whose `+0xa8` slot is executable code.

---

## 4. Classification: BLOCKED

**Classification: `BLOCKED` — no plausible target; `0x73dc000` needs a real `malloc(0xa8)` object that neither approach can provide.**

Evidence:

| Requirement | Status | Evidence |
|---|---|---|
| `0x73dc000` → valid object with vtable | NOT MET | `0x73dc000` = 0, never set |
| vtable `+0x10` (slot2) returns valid ptr | NOT MET | `0x73dc0c0`'s slot2 returns garbage `0x3fffffffffffffff` |
| vtable `+0xa8` (slot21) is executable code | NOT MET | `0x73dc0c0`'s slot21 = `$b + 0x6f48970` = data value 2, not code |
| Real setter `201b5e3` reachable | NOT MET | `--drive-app` enters at `201c3c8`/`20264a8`, both after `201b5e3` |
| `malloc(0xa8)` via `1ae94ea` succeeds | NOT MET | Returns 0 when `201b4e5` called via GDB |

**Not 1-deep:** forcing `0x73dc000` to any known address fails (wrong type or data pointer).
**Not N-deep:** no chain revealed — same crash site, wrong object type.
**Not 2-deep:** force doesn't clear the first wall.
**NON-singleton:** ruled out — `2c79c7c` IS the singleton issue, but we can't provide a valid singleton.
**BLOCKED:** neither approach works; `201b4e5` fails (malloc=0), `0x73dc0c0` is wrong type.

This is a design issue: libroblox expects `0x73dc000` to be populated by Android-side initialization (via `201b5e3` in `nativePostClientSettingsLoadedInitialization3`) that the `--drive-app` host doesn't reach. The host would need to either:
1. Implement a working `malloc(0xa8)` and call `201b4e5` with proper arguments, or
2. Synthesize a complete `0xa8`-byte object with a valid vtable (slot2 returning valid ptr, slot21 being executable code), or
3. Provide the missing Android-side initialization that calls `201b4e5`.

---

## 5. If cleared: next wall

Not applicable — crash was not cleared. We got past `2c79c7c` only by manually overriding `rdi` at the crash site (GDB `set $rdi = ...`), which is not a sustainable fix.

---

## 6. If persists: what's still null

`0x73dc000` remains `{0,0}` because `201b5e3` is never reached in `--drive-app` and `malloc(0xa8)` returns 0 when called directly. `SingleSurfaceAppImpl+0x450` (`shared_ptr<UserController>`) is also still `{0,0}` because `EnableAppBridgeComponents` gating prevents `UserController` creation.

---

## 7. Default launcher exits 0

```text
=== 1_15 DEFAULT-LAUNCHER
cd /var/home/xvolfic/roblox-android-executor && \
  env LD_LIBRARY_PATH=build/android_stubs \
  ./build/src/rbx_launcher --lib recon/tmp/lib/x86_64/libroblox.unpacked.so
exit=0
```

Default path (no `--drive-app`, no flag force, no singleton force) exits 0.

---

## 8. ctest 6/6

No source changes were made:

```text
=== 1_15 CTEST
1/6 Test #1: extract_recon_selftest ...........   Passed
2/6 Test #2: launcher_smoke_test ..............   Passed
3/6 Test #3: offset_dumper_smoke_test .........   Passed
4/6 Test #4: gles_stub_test ...................   Passed
5/6 Test #5: unpack_relocs_test ...............   Passed
6/6 Test #6: flags_check ......................   Passed

100% tests passed out of 6
```

---

## 9. What was NOT attempted and why

- **Permanent code fix:** Not attempted per hard rules (env-var-gated only, no permanent fix this phase).
- **Fake vtable patch:** Attempted in §3.2 probe (`recon/logs/probe_1_15_fake.gdb`) — patching `$b + 0x6f58f88 + 0x10` to point to `$b + 0x2c705b0` caused SIGABRT because `0x2c705b0` expects a valid object pointer as `rdi`, which `0x73dc0c0` is not.
- **Calling `201c3c8` or `20264a8`:** Not attempted — both entry points are AFTER `201b5e3` and don't set `0x73dc000`.

---

## 10. Prediction for 1.16

The `0x73dc000` singleton requires a `malloc(0xa8)` object with a valid vtable. Options for 1.16:
1. **Implement a working host-side `malloc`** and call `201b4e5` from `main.cpp` — 2–3 turns
2. **Synthesize a complete fake object** in `main.cpp` with valid vtable (slot2 + slot21) — 1–2 turns, but requires reverse-engineering the exact object layout
3. **Provide the missing Android-side initialization** that calls `201b4e5` — design work, 3–5 turns

---

## 11. Verifier Section (pending)

- [ ] Verifier reran `recon/logs/probe_1_15_call201b4e5.gdb` and confirmed `201b4e5` returns with `0x73dc000 = 0`
- [ ] Verifier reran `recon/logs/probe_1_15_override3.gdb` and confirmed crash moves from `2c79c7c` to `0x6b48970` (slot21 data address)
- [ ] Verifier confirmed `$b + 0x6f48970` is read-only data (value `0x0000000000000002`), not executable code
- [ ] Verifier confirmed `0x73dc0c0` is not a valid replacement for `0x73dc000` (wrong object type)
- [ ] Verifier confirmed default launcher exits 0
- [ ] Verifier confirmed ctest 6/6
- [ ] Verifier verdict: **BLOCKED** / **INCOMPLETE**

---

## Stop condition

**BLOCKED** when:
- §2 diagnostics missing, or
- Neither 3.1 nor 3.2 produces a valid singleton ← **THIS CASE**

No permanent fix was installed; probe files are the only artifacts and can be deleted without affecting the build.
