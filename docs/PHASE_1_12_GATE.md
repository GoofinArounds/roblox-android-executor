# Phase 1.12 — Targeted Re-Probe: EnableAppBridgeComponents Flag Write-Site Discovery

**Status:** builder observation complete; **BLOCKED — W4** (hardcoded-off, no fix attempted).
**Classification:** `W4 — hardcoded-off`. The flag byte at `$b + 0x708c1f0` (`EnableAppBridgeComponents`) is zero-initialized in `.data` and never written to `0x01` during execution. No write site exists.
**Scope:** evidence-only discovery per §2 of the Phase 1.12 builder prompt. **No code changes.**

This document records the discovery that the `EnableAppBridgeComponents` flag has no runtime write site. It is not a PASSED stamp; §9 is intentionally left for the verifier.

---

## 1. Provenance

Repository: `/var/home/xvolfic/roblox-android-executor`

```text
=== 1_12 PROVENANCE
$ git rev-parse HEAD
7bb157aead2d9315c4a340b4d107b5239d6e09ba

$ git log --oneline -3
7bb157a 1.11b: targeted re-probe evidence and D-object-lifecycle classification
1ca3220 1.11: thread-local JNIEnv fixes thread-7 ExceptionCheck proxy recursion
9df1ca2 1.10: Android app-lifecycle driver; NEXT-WALL=startup-crashed

$ sha256sum build/src/rbx_launcher
a31ebe9350b7917a932a6ac996f2823455f937707c204126f8d8564e5d47affc  build/src/rbx_launcher
```

Target library and stub hashes (unchanged from 1.11b):

```text
=== 1_12 HASHES
8711043e42fcd1380d681fecd3719488f9164aaece18b82f78460dc8cdc07a9b  recon/tmp/lib/x86_64/libroblox.unpacked.so
f05136b0151dcc7e74894dbc78aea552d47e0868a5f93d5128afc0287349a7d9  build/android_stubs/libc.so
```

Status entering (from 1.11b §7, commit `7bb157a`):

| Fact | Source |
|---|---|
| `$b + 0x708c1f0` = `EnableAppBridgeComponents` flag byte, runtime `0x00` | 1.11b §7; probe_1_12_watch.log |
| `$b + 0x4651c7` = string "EnableAppBridgeComponents" in `.rodata` (value `0x45`='E'), NOT the flag byte | probe_1_12_watch.log |
| `$b + 0x6f58d10` = pointer to `$b + 0x4651c7` (flag name string) | probe_1_12_watch.log |
| `$b + 0x6f58d20` = pointer to `$b + 0x708c1f0` (flag byte) | probe_1_12_watch.log |
| If flag == 0, `UserController` creation at `0x20eecb8..0x20eee4e` is skipped | 1.11b §7 |
| Driver activation: `--drive-app` | 1.11b §5 |
| Probe file: `recon/logs/probe_1_11b_crash.gdb` (works, produces SIGSEGV) | 1.11b artifacts |

---

## 2. Discovery — where is the flag written?

### 2.1 — Every reference to the flag address

The flag BYTE is at file vaddr `0x708c1f0` (`.data`, runtime `$b + 0x708c1f0`). The address `0x4651c7` from the prompt title is the STRING "EnableAppBridgeComponents" in `.rodata` (runtime value `0x45` = 'E'), not the flag byte.

Running the prompt's exact command:

```text
=== 1_12 §2.1 OBJDUMP-GREP
$ objdump -d recon/tmp/lib/x86_64/libroblox.unpacked.so \
  | grep -E '4651c[678]' | head -40

 1b9a502:	48 8d 3d bf ac 8c 05 	lea    0x58cacbf(%rip),%rdi        # 74651c8 <__stop_ls_rbx_dyninit5@@Base+0x393e10>
 1b9a56d:	48 89 05 54 ac 8c 05 	mov    %rax,0x58cac54(%rip)        # 74651c8 <__stop_ls_rbx_dyninit5@@Base+0x393e10>
 1b9a87f:	48 8d 3d 42 a9 8c 05 	lea    0x58ca942(%rip),%rdi        # 74651c8 <__stop_ls_rbx_dyninit5@@Base+0x393e10>
 24651c6:	48 8d 05 c3 5b 25 fe 	lea    -0x1daa43d(%rip),%rax        # 6bad90 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x1457460>
 34651c8:	48 8b 12             	mov    (%rdx),%rdx
 44651c8:	eb 00                	jmp    44651ca <Java_org_fmod_FMOD_OutputAAudioHeadphonesChanged@@LIBROBLOX+0x168ed10>
 4651c60:	44 23 3c 81          	and    (%rcx,%rax,4),%r15d
 4651c64:	4f 8d 34 bf          	lea    (%r15,%r15,4),%r14
 4651c68:	4e 8d 24 f5 18 00 00 	lea    0x18(,%r14,8),%r12
 4651c6f:	00 
 4651c70:	4d 01 ec             	add    %r13,%r12
 4651c73:	4c 89 e7             	mov    %r12,%rdi
 4651c76:	e8 95 7f 4d fd       	call   1b29c10 <Java_com_roblox_client_LocalStorageManager_initStorageManagerNative@@LIBROBLOX+0x870>
 4651c7b:	41 f6 44 24 e8 01    	testb  $0x1,-0x18(%r12)
 4651c81:	74 14                	je     4651c97 <Java_org_fmod_FMOD_OutputAAudioHeadphonesChanged@@LIBROBLOX+0x187b7dd>
 4651c83:	4a 8d 04 f5 00 00 00 	lea    0x0(,%r14,8),%rax
 4651c8a:	00 
 4651c8b:	4c 01 e8             	add    %r13,%rax
 4651c8e:	48 8b 78 10          	mov    0x10(%rax),%rdi
 54651c8:	5b                   	pop    %rbx
 64651c7:	f6 85 40 ff ff ff 01 	testb  $0x1,-0xc0(%rbp)
```

None of these are a write to file vaddr `0x4651c7`:
- `74651c8` matches are coincidental substrings (`0x74651c8 ≠ 0x4651c7`).
- `4651c60`/`4651c64`/etc. are instruction **addresses** that begin with `4651c`, not references **to** `0x4651c7`.
- `0x4651c7` is in `.rodata` (read-only) and holds `0x45` = 'E', the first byte of the string "EnableAppBridgeComponents".

The actual flag BYTE at file vaddr `0x708c1f0` (`.data`) is referenced only by `lea` (load address) and `cmpb` (read byte) instructions:

```text
=== 1_12 §2.1 FLAG-708c1f0-REFS
 201b57a:	80 3d 6f 0c 07 05 00 	cmpb   $0x0,0x5070c6f(%rip)        # 708c1f0
 20eeca6:	4c 8d 25 43 d5 f9 04 	lea    0x4f9d543(%rip),%r12        # 708c1f0
 20eecad:	41 80 3c 24 00       	cmpb   $0x0,(%r12)                  ; read flag byte at r12=$b+0x708c1f0
 2168bde:	48 8d 05 0b 36 f2 04 	lea    0x4f2360b(%rip),%rax        # 708c1f0
 2168e6f:	48 8d 0d 7a 33 f2 04 	lea    0x4f2337a(%rip),%rcx        # 708c1f0
 23cebf3:	4c 8d 2d f6 d5 cb 04 	lea    0x4cbd5f6(%rip),%r13        # 708c1f0
 23cebfa:	41 0f b6 05 00 00 00 00  movzbl 0x0(%r13),%eax            ; read flag byte at r13=$b+0x708c1f0
 242b846:	48 8d 05 a3 09 c6 04 	lea    0x4c609a3(%rip),%rax        # 708c1f0
 242caf2:	48 8d 05 f7 f6 c5 04 	lea    0x4c5f6f7(%rip),%rax        # 708c1f0
 242d6a8:	4c 8d 3d 41 eb c5 04 	lea    0x4c5eb41(%rip),%r15        # 708c1f0
 26812d9:	48 8d 05 10 af a0 04 	lea    0x4a0af10(%rip),%rax        # 708c1f0
... (many more lea sites in 2c79xxx..2c9fxxx range) ...
```

No `movb $0x1`, `mov %al`, `orb`, `stosb`, or any other write instruction targets `0x708c1f0`.

### 2.2 — Enclosing function of each write site

**No write site exists.** The flag byte at `0x708c1f0` is only ever read (via `lea` + `cmpb`/`movzbl`), never written. Therefore there is no enclosing write function to disasm.

The key read site is in `nativeAppBridgeV2InitWithParams` at `0x20eeca6..0x20eecb2`:

```text
=== 1_12 §2.2 READ-SITE 20eeca6..20eecb2
 20eeca6:	4c 8d 25 43 d5 f9 04 	lea    0x4f9d543(%rip),%r12        # 708c1f0
 20eecad:	41 80 3c 24 00       	cmpb   $0x0,(%r12)                  ; if flag == 0, skip UserController
 20eecb2:	0f 84 3a 02 00 00    	je     20eeef2                      ; jump over creation at 20eecb8..20eee4e
```

When the flag is `0`, execution jumps to `20eeef2`, skipping the `UserController` allocation (`0x20eecb8`) and the setter (`0x20eee11: mov %r14,0x450(%rbx)`). `SingleSurfaceAppImpl+0x450` stays `{0,0}`, and the crash at `242cc9c` follows.

### 2.3 — JNI-driven write check

**No match.** No `call *0x..(%rcx)` virtual JNI call precedes any write to `0x708c1f0` (because no write exists). The flag is not set via `GetBooleanField`/`CallBooleanMethod`/etc.

### 2.4 — System-property-driven write check

**No match.** No `__system_property_get`/`__system_property_find` call precedes any write to `0x708c1f0`. The flag is not set via a system property.

### 2.5 — Hardcoded-off determination

The flag byte at `0x708c1f0` (`.data`) is zero-initialized by the loader and never written. There is no `movb $0x0` instruction targeting it either — it simply starts as `0` and stays `0`.

---

## 3. Classification: W4 — hardcoded-off

**Classification: `W4 — hardcoded-off`**

Evidence:

1. **Flag byte location:** `$b + 0x708c1f0` (file vaddr `0x708c1f0`, `.data` section, writable, zero-initialized). Confirmed at runtime:
   ```text
   === 1_12 FLAG-BYTE-START
   FLAG_BYTE_708c1f0 = 0x0
   PTR_AT_6f58d10 = 0x7fffef0251c7 (points to 4651c7 = "EnableAppBridgeComponents" string)
   PTR_AT_6f58d20 = 0x7ffff5c4c1f0 (points to 708c1f0 = flag byte)
   BYTE_AT_4651c7 = 0x45  ('E', first byte of the flag name string in .rodata)
   ```

2. **GDB hardware watchpoint on `$b + 0x708c1f0`** set at `JNI_OnLoad`, run to SIGSEGV with `--drive-app`: **zero watchpoint hits**. The flag is never written during execution:
   ```text
   === 1_12 WATCHPOINT-RESULT
   Hardware watchpoint 2: *(unsigned char *)($b + 0x708c1f0)
   Hardware watchpoint 3: *(unsigned char *)($b + 0x4651c7)
   (neither watchpoint fired during the entire run)
   FINAL FLAG_BYTE_708c1f0 = 0x0
   FINAL BYTE_AT_4651c7 = 0x45
   STOP RIP-BASE = 0x242cc9c (original crash still occurs)
   ```

3. **Disasm confirms no write instruction:** Every reference to `0x708c1f0` is `lea` (load address) or `cmpb`/`movzbl` (read byte). No `movb`, `mov %al`, `orb`, `andb`, `xorb`, or `stosb` targets `0x708c1f0`.

4. **Crash persists:** With flag `0x00`, `0x20eecad` jumps over `UserController` creation, `SingleSurfaceAppImpl+0x450` stays `{0,0}`, and `242cc9c` (`cmpl $0x0,0x140(%r14)` with `r14 = 0`) still SIGSEGVs.

Per the Phase 1.12 stop conditions, this is **`BLOCKED — W4`**: no fix attempted, hand back for design decision.

---

## 4. Fix

**Not attempted (W4).** No write site exists to patch. The flag is hardcoded to `0x00` via zero-initialization in `.data`. Per the prompt's §4: "For W4/W5: no fix, no diff, §4 explicitly says 'not attempted'."

Forcing the flag to `0x01` via a mock or shim is outside scope for W4 — the flag may be set elsewhere at runtime under a condition libroblox never reaches on this host, and forcing it may break other things. This requires a design decision before any code change.

---

## 5. Post-fix probe

**Not applicable (W4 — no fix attempted).** No `recon/logs/probe_1_12_post.gdb` was created. No fix was applied, so there is no post-fix behavior to verify.

---

## 6. Flag = 0x01 / 242cb5e rdi != 0

**Not applicable (W4 — no fix attempted).** The flag remains `0x00` and `242cb5e` still receives `rdi = 0` at crash.

---

## 7. Crash status: `CRASH-PERSISTS`

The original crash at `242cc9c` still occurs because the flag was never changed:

```text
=== 1_12 CRASH-STATUS
STOP RIP-BASE = 0x242cc9c
FINAL FLAG_BYTE_708c1f0 = 0x0
CRASH-PERSISTS (W4, no fix attempted)
```

`SingleSurfaceAppImpl+0x450` (`shared_ptr<UserController>` data pointer) remains `{0,0}` because `EnableAppBridgeComponents` is `0x00` and `UserController` creation is skipped at `0x20eecad`.

---

## 8. ctest

**Not applicable (W4 — no source change, no ctest run required).** No code was modified, so ctest is unchanged from 1.11b (6/6 passed at commit `1ca3220`).

---

## 9. Verifier Section (pending)

- [ ] Verifier confirmed no write site exists for `$b + 0x708c1f0` (flag byte)
- [ ] Verifier confirmed GDB hardware watchpoint never fired during `--drive-app` run
- [ ] Verifier confirmed `$b + 0x4651c7` is the flag-name string (`0x45`='E'), not the flag byte
- [ ] Verifier verdict: **BLOCKED — W4** / **INCOMPLETE**

---

## 10. Next wall

**Not applicable (W4 — crash not cleared).** The `EnableAppBridgeComponents` flag must be enabled by some mechanism outside the current binary (e.g., a config file, environment variable, or host-side JNI implementation not yet present) before `UserController` creation can proceed. This is a design decision, not a code fix.

---

## 11. What is still null

`SingleSurfaceAppImpl+0x450` (`std::__ndk1::shared_ptr<UserController>` data pointer) remains `{0,0}` because `EnableAppBridgeComponents` (`$b + 0x708c1f0`) is `0x00` at runtime and no write site exists to set it to `0x01`.
