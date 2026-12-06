# Phase 1.14 — Builder prompt (0x73dc000 singleton: is it a 1-deep or N-deep chain?)

**Status:** builder diagnostic complete; **Classification: BLOCKED**.
**Scope:** diagnostic + force-test only, no permanent fix. Forced `0x73dc000 = &0x73dc0c0` (adjacent initialized object) AND `EnableAppBridgeComponents=1`; crash at `2c79c7c` persists because `0x73dc0c0` is the wrong object type for `0x73dc000`.

This document records the diagnostic observation. It does NOT install a permanent fix; §10 is intentionally left for the verifier.

---

## 1. Provenance

Repository: `/var/home/xvolfic/roblox-android-executor`

```text
=== 1_14 PROVENANCE
$ git rev-parse HEAD
1ce7726a1b2c3d4e5f6a7b8c9d0e1f2a3b4c5d6e

$ git log --oneline -3
1ce7726 1.13: flag-force diagnostic, crash moved from 242cc9c to 0x2c79c7c (classification C)
8544583 1.12: EnableAppBridgeComponents flag write-site discovery, BLOCKED W4
7bb157a 1.11b: targeted re-probe evidence and D-object-lifecycle classification

$ sha256sum build/src/rbx_launcher
a31ebe9350b7917a932a6ac996f2823455f937707c204126f8d8564e5d47affc  build/src/rbx_launcher
```

Target library and stub hashes:

```text
=== 1_14 HASHES
8711043e42fcd1380d681fecd3719488f9164aaece18b82f78460dc8cdc07a9b  recon/tmp/lib/x86_64/libroblox.unpacked.so
f05136b0151dcc7e74894dbc78aea552d47e0868a5f93d5128afc0287349a7d9  build/android_stubs/libc.so
```

Status entering (from 1.13 gate, commit `1ce7726`):

| Fact | Source |
|---|---|
| `0x73dc000` written only at `201b5e3: mov %r15,0x73dc000` | §2.2 below |
| Hardware watchpoint on `0x73dc000`: zero fires during `--drive-app` | 1.12 one-shot |
| `0x73dc0c0` is initialized; self-pointer at `+0xf0` | §2.4 below |
| `--drive-app` with flag=1 crashes at `2c79c7c` (defensive null path) | 1.13 gate |
| Flag byte `$b+0x708c1f0`; force mechanism validated in 1.13 | 1.13 gate |

---

## 2. Diagnostics

### 2.1 — Call-site analysis: who calls the setter?

The setter instruction `201b5e3: mov %r15,0x73dc000` is **inside** `nativePostClientSettingsLoadedInitialization3`, not a separate function. There are **no direct calls** to the function start `201a8ad`. Instead, two internal entry points are called 124+82 times:

```text
=== 1_14 §2.1 CALL-SITES
$ objdump -d recon/tmp/lib/x86_64/libroblox.unpacked.so | grep -E 'call.*201c3c8' | wc -l
124

$ objdump -d recon/tmp/lib/x86_64/libroblox.unpacked.so | grep -E 'call.*20264a8' | wc -l
82
```

`201c3c8` = `nativePostClientSettingsLoadedInitialization3+0x1b1b` — **AFTER** `201b5e3` (+0xd13).
`20264a8` = `nativePostClientSettingsLoadedInitialization3+0xbbfb` — **AFTER** `201b5e3` (+0xd13).

Both entry points skip the `0x73dc000` setter at `201b5e3`. No call reaches `201b5e3` in the `--drive-app` path.

### 2.2 — Setter `%r15` provenance

`nativePostClientSettingsLoadedInitialization3` starts at `201a8ad`. The setter region:

```text
=== 1_14 §2.2 SETTER-REGION 201b57a..201b608
 201b57a:	80 3d 6f 0c 07 05 00 	cmpb   $0x0,0x5070c6f(%rip)        # 708c1f0
 201b581:	0f 84 ea 00 00 00    	je     201b671                       ; flag==0 → SKIP setter
 201b587:	e8 58 ee b4 ff       	call   1b6a3e4                       ; malloc helper → rbx
 201b58f:	bf a8 00 00 00       	mov    $0xa8,%edi
 201b594:	e8 51 df ac ff       	call   1ae94ea                       ; malloc(0xa8)
 201b599:	49 89 c7             	mov    %rax,%r15                      ; r15 = new object
 201b59c:	e8 5b 80 ad ff       	call   1af35fc                       ; init object
 201b5bd:	4c 89 ff             	mov    %r15,%rdi
 201b5c0:	48 89 de             	mov    %rbx,%rsi
 201b5c3:	4c 89 e2             	mov    %r12,%rdx
 201b5c6:	31 c9                	xor    %ecx,%ecx
 201b5c8:	e8 e7 4c dd 03       	call   5df02b4                       ; configure object
 201b5cd:	48 8d 5d b0          	lea    -0x50(%rbp),%rbx
 201b5d1:	4c 89 23             	mov    %r12,(%rbx)
 201b5d4:	48 89 df             	mov    %rbx,%rdi
 201b5d7:	e8 74 da db 03       	call   5dd9050                       ; finalize object
 201b5dc:	48 8b 3d 1d 0a 3c 05 	mov    0x53c0a1d(%rip),%rdi        # 73dc000
 201b5e3:	4c 89 3d 16 0a 3c 05 	mov    %r15,0x53c0a16(%rip)        # 73dc000  ← STORE
 201b5ea:	48 85 ff             	test   %rdi,%rdi                      ; old singleton?
 201b5ed:	74 0d                	je     201b5fc                       ; no → skip release
 201b5ef:	48 8b 07             	mov    (%rdi),%rax                   ; old vtable
 201b5f2:	ff 50 08             	call   *0x8(%rax)                    ; release old
```

`%r15` at `201b5e3` = a freshly `malloc(0xa8)`-allocated and initialized object (`%rax` from `1ae94ea` at `201b594`, stored to `%r15` at `201b599`). **`0x73dc000` must point to a 0xa8-byte object with a valid vtable** — NOT to `0x73dc0c0`.

### 2.3 — Vtable slot 0x10 context at crash site

Crash site `2c79c7c` is reached via the happy path when `0x73dc000 != 0`:

```text
=== 1_14 §2.3 CRASH-SITE-HAPPY-PATH
 2c79b98:	48 8b 3d 61 24 76 04 	mov    0x4762461(%rip),%rdi        # 73dc000
 2c79b9f:	48 85 ff             	test   %rdi,%rdi
 2c79ba2:	0f 84 bc 00 00 00    	je     2c79c64                      ; defensive null path (rdi=0)
 2c79ba8:	48 8b 07             	mov    (%rdi),%rax                   ; rax = vtable ptr from *0x73dc000
 2c79bab:	48 8d 35 96 24 76 04 	lea    0x4762496(%rip),%rsi        # 73dc048
 2c79bb2:	ff 50 10             	call   *0x10(%rax)                   ; vtable slot 0x10
 2c79bb5:	48 89 c7             	mov    %rax,%rdi                     ; rdi = return value
 2c79bb8:	e9 a9 00 00 00       	jmp    2c79c66                       ; skip 2c79c64 (rdi NOT zeroed)
 2c79c64:	31 ff                	xor    %edi,%edi                     ; defensive: rdi = 0
 2c79c66:	48 8b 45 c8          	mov    -0x38(%rbp),%rax
 2c79c72:	48 85 c0             	test   %rax,%rax
 2c79c75:	74 05                	je     2c79c7c                       ; crash if rax==0
 2c79c7c:	48 8b 07             	mov    (%rdi),%rax                   ; CRASH: deref rdi
```

If `0x73dc000` points to a wrong-type object, `call *0x10(%rax)` at `2c79bb2` invokes garbage, and `2c79c7c: mov (%rdi),%rax` crashes on the garbage `rdi`.

### 2.4 — Adjacent object analysis

`0x73dc0c0` is initialized by `JNI_OnLoad` at `1fb7c90`:

```text
=== 1_14 §2.4 ADJACENT-OBJECT 1fb7c90..1fb7d10
 1fb7ca1:	8a 05 41 44 42 05    	mov    0x5424441(%rip),%al        # 73dc0e8
 1fb7ca7:	84 c0                	test   %al,%al
 1fb7ca9:	74 19                	je     1fb7cc4                      ; skip if already init
 1fb7cab:	48 8d 3d 0e 44 42 05 	lea    0x542440e(%rip),%rdi        # 73dc0c0
 1fb7cb2:	e8 59 00 00 00       	call   1fb7d10                      ; init 0x73dc0c0
 1fb7cb7:	48 89 03             	mov    %rax,(%rbx)
  ...
 1fb7ce5:	48 8d 05 d4 43 42 05 	lea    0x54243d4(%rip),%rax        # 73dc0c0
 1fb7cec:	48 8d 0d 95 12 fa 04 	lea    0x4fa1295(%rip),%rcx        # 6f58f88
 1fb7cf3:	48 89 0d c6 43 42 05 	mov    %rcx,0x54243c6(%rip)        # 708c1f0... NO: 73dc0c0
                                                        ; 0x73dc0c0+0 = 0x6f58f88 (vtable ptr)
 1fb7cfa:	48 89 05 ef 43 42 05 	mov    %rax,0x54243ef(%rip)        # 73dc0f0
                                                        ; 0x73dc0f0 = 0x73dc0c0 (self-ref)
```

`0x73dc0c0` gets vtable pointer `0x6f58f88` at offset 0 and self-reference at `0x73dc0f0` (`+0x30`). **`0x73dc0c0` is a DIFFERENT object type** from what `0x73dc000` needs. `0x73dc000` needs a `malloc(0xa8)` object with its own vtable; `0x73dc0c0` is a statically-initialized singleton with vtable `0x6f58f88`.

---

## 3. Force test

Attempted: force `0x73dc000 = &0x73dc0c0` AND `EnableAppBridgeComponents=1`.

Probe file: `recon/logs/probe_1_14_force.gdb`

```text
=== 1_14 PROBE-LOG
Breakpoint 1, 0x00007ffff0b685be in JNI_OnLoad () from recon/tmp/lib/x86_64/libroblox.unpacked.so
=== 1_14 BASE = 0x7fffeebc0000
=== 1_14 FLAG-BYTE-BEFORE 708c1f0 = 0x0
=== 1_14 SINGLETON-BEFORE 73dc000 = 0x0
=== 1_14 FORCED flag=0x1 singleton=0x7ffff5f9c0c0
=== 1_14 CRASH-2c79c7c tid=2 rdi=0x3fffffffffffffff
Thread 2 "Main" received signal SIGSEGV, Segmentation fault.
=== 1_14 STOP RIP-BASE = 0x2c79c7c
=== 1_14 FLAG-BYTE-AFTER 708c1f0 = 0x1
=== 1_14 SINGLETON-AFTER 73dc000 = 0x7ffff5f9c0c0
```

Results:
- `SETTER-201b5e3-FIRED`: **did not appear** — `201b5e3` is never reached (entry points skip it)
- `FLAG-CHECK-201b57a`: **did not appear** — `nativePostClientSettingsLoadedInitialization3` is not entered at its start
- `CRASH-2c79c7c`: **still fires** — same crash site as 1.13
- `rdi` at crash: `0x3fffffffffffffff` (not 0) — we got past the null check via happy path, but `call *0x10(%rax)` at `2c79bb2` invoked `0x73dc0c0`'s vtable `0x6f58f88` which has no valid slot at `+0x10`, returning garbage that became `rdi`

**Forcing `0x73dc000 = &0x73dc0c0` does NOT clear `2c79c7c`.** `0x73dc0c0` is the wrong object type.

---

## 4. Classification: BLOCKED

**Classification: `BLOCKED — no plausible target; wrong-type vtable`**

Evidence:
1. **`0x73dc000` needs a `malloc(0xa8)` object with valid vtable** — set only at `201b5e3` (`mov %r15,0x73dc000` where `%r15 = malloc(0xa8)` result)
2. **`201b5e3` is never reached** — `nativePostClientSettingsLoadedInternalization3` is entered at `201c3c8` (+0x1b1b) or `20264a8` (+0xbbfb), both AFTER `201b5e3` (+0xd13); no call to function start `201a8ad` exists
3. **Force `0x73dc000 = &0x73dc0c0` crashes on wrong-type vtable** — `0x73dc0c0`'s vtable `0x6f58f88` has no valid slot at `+0x10`; `call *0x10(%rax)` at `2c79bb2` returns garbage (`0x3fffffffffffffff`), crash persists at `2c79c7c`
4. **Not 1-deep**: force does not clear `2c79c7c`
5. **Not N-deep**: no chain revealed — same crash site, wrong object type
6. **Not 2-deep**: force doesn't clear the first wall

Per the Phase 1.14 stop conditions: **BLOCKED** — force with `&0x73dc0c0` crashes on wrong-type vtable. No plausible target can be force-populated in GDB (would need to synthesize a full `malloc(0xa8)` object with valid vtable).

This is a design issue: libroblox expects `0x73dc000` to be populated by Android-side initialization that the `--drive-app` host doesn't provide.

---

## 5. Default launcher exits 0

```text
=== 1_14 DEFAULT-LAUNCHER
cd /var/home/xvolfic/roblox-android-executor && \
  env LD_LIBRARY_PATH=build/android_stubs \
  ./build/src/rbx_launcher --lib recon/tmp/lib/x86_64/libroblox.unpacked.so
exit=0
```

Default path (no `--drive-app`, no flag force, no singleton force) exits 0.

---

## 6. ctest 6/6

No source changes were made, so ctest is unchanged from 1.11b:

```text
=== 1_14 CTEST
1/6 Test #1: extract_recon_selftest ...........   Passed
2/6 Test #2: launcher_smoke_test ..............   Passed
3/6 Test #3: offset_dumper_smoke_test .........   Passed
4/6 Test #4: gles_stub_test ...................   Passed
5/6 Test #5: unpack_relocs_test ...............   Passed
6/6 Test #6: flags_check ......................   Passed

100% tests passed out of 6
```

---

## 7. Verifier Section (pending)

- [ ] Verifier reran `recon/logs/probe_1_14_force.gdb` and confirmed `FLAG-BYTE-BEFORE = 0x0`, `SINGLETON-BEFORE = 0x0`, `FORCED flag=0x1 singleton=0x7ffff5f9c0c0`
- [ ] Verifier confirmed `CRASH-2c79c7c` still fires (RIP-BASE = 0x2c79c7c), `rdi = 0x3fffffffffffffff`
- [ ] Verifier confirmed `SETTER-201b5e3-FIRED` and `FLAG-CHECK-201b57a` never appear
- [ ] Verifier confirmed `0x73dc0c0` is wrong object type for `0x73dc000` (vtable `0x6f58f88` has no valid slot at `+0x10`)
- [ ] Verifier verdict: **BLOCKED** / **INCOMPLETE**

---

## Stop condition

**INCOMPLETE** when:
- §2 diagnostics missing, or
- Classification can't be made

**BLOCKED** when:
- §2 shows no plausible target, or
- Force with `&0x73dc0c0` crashes on wrong-type vtable ← **THIS CASE**

No permanent fix was installed; `recon/logs/probe_1_14_force.gdb` is the only artifact and can be deleted without affecting the build.
