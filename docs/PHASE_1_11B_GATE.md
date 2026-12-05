# Phase 1.11b — Targeted Re-Probe to Close 1.11 Evidence Gap

**Status:** builder observation complete; verifier rerun pending.
**Classification:** `D-object-lifecycle` (`SingleSurfaceAppImpl+0x450`, `std::__ndk1::shared_ptr<UserController>`, is null at `$b + 0x242cc9c` because `EnableAppBridgeComponents` at `$b + 0x708c1f0` is `0` during `nativeAppBridgeV2InitWithParams`).
**Scope:** evidence-only phase. **No code changes.**

This document is the builder record for Phase 1.11b. It is not a PASSED stamp;
§8 is intentionally left for the verifier.

---

## 1. Provenance

Repository: `/var/home/xvolfic/roblox-android-executor`

```text
=== 1_11b PROVENANCE
$ git rev-parse HEAD
1ca32204962d4531f5f8830dcf4aec12a5f9b55c

$ git log --oneline -3
1ca3220 (HEAD -> main) 1.11: thread-local JNIEnv fixes thread-7 ExceptionCheck proxy recursion
9df1ca2 1.10: Android app-lifecycle driver; NEXT-WALL=startup-crashed
9a62abb 1.9: Android JNI capability surface; class-loader HardAssert cleared, NEXT-WALL=other

$ sha256sum build/src/rbx_launcher
a31ebe9350b7917a932a6ac996f2823455f937707c204126f8d8564e5d47affc  build/src/rbx_launcher
```

Target library and stub hashes (unchanged from 1.11):

```text
8711043e42fcd1380d681fecd3719488f9164aaece18b82f78460dc8cdc07a9b  recon/tmp/lib/x86_64/libroblox.unpacked.so
f05136b0151dcc7e74894dbc78aea552d47e0868a5f93d5128afc0287349a7d9  build/android_stubs/libc.so
```

---

## 2. Log Enumeration and Crash-Log Identification (§3.1)

`recon/logs/probe_1_11_post.log` does **not** exist in `recon/logs/`. The full
enumeration of `recon/logs/probe_1_11_*` is:

```text
=== 1_11b LOG-ENUMERATION
file                                  lines  SIGSEGV  242cc9c  T7-REENTRIES
recon/logs/probe_1_11_discovery.gdb     197        1        0             0
recon/logs/probe_1_11_discovery.log     326        1        0             0
recon/logs/probe_1_11_envwrite.gdb       29        1        0             0
recon/logs/probe_1_11_envwrite.log       74        1        0             0
recon/logs/probe_1_11_exc.gdb           199        1        0             0
recon/logs/probe_1_11_exc.log           244        1        0             0
recon/logs/probe_1_11_postfix.log       263        1        1             0
recon/logs/probe_1_11_table.gdb          83        1        0             0
recon/logs/probe_1_11_table.log          73        1        0             0
recon/logs/probe_1_11_verify.gdb        196        1        0             1
recon/logs/probe_1_11_verify.log        142        1        1             1
```

**Gate-doc correction:** `recon/logs/probe_1_11_verify.log` is the primary
1.11 crash log (142 lines; contains `SIGSEGV`, `0x242cc9c`, and `T7-REENTRIES=0`),
and `recon/logs/probe_1_11_postfix.log` is the earlier post-fix crash log (263
lines; contains `SIGSEGV` and `0x242cc9c`). Both were captured with `--drive-app`
active.

---

## 3. Disassembly of `242cb5e..242cc70` and `r14` Provenance (§3.2)

```text
=== 1_11b DISASM 242cb5e..242cca5
$ objdump -d recon/tmp/lib/x86_64/libroblox.unpacked.so \
    --start-address=0x242cb5e --stop-address=0x242cca5

000000000242cb5e <Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2StartAppWithParams@@LIBROBLOX+0x5e4a0>:
 242cb5e:	55                   	push   %rbp
 242cb5f:	48 89 e5             	mov    %rsp,%rbp
 242cb62:	41 57                	push   %r15
 242cb64:	41 56                	push   %r14
 242cb66:	41 55                	push   %r13
 242cb68:	41 54                	push   %r12
 242cb6a:	53                   	push   %rbx
 242cb6b:	48 81 ec b8 02 00 00 	sub    $0x2b8,%rsp
 242cb72:	49 89 f7             	mov    %rsi,%r15
 242cb75:	49 89 fe             	mov    %rdi,%r14
 242cb78:	4c 8b 2d 81 9a bc 04 	mov    0x4bc9a81(%rip),%r13        # 6ff6600 <strncat@plt+0x534ea0>
 242cb7f:	49 8b 45 00          	mov    0x0(%r13),%rax
 242cb83:	48 89 45 d0          	mov    %rax,-0x30(%rbp)
 242cb87:	48 8d 9d 70 fe ff ff 	lea    -0x190(%rbp),%rbx
 242cb8e:	48 89 df             	mov    %rbx,%rdi
 242cb91:	e8 9a 21 c9 ff       	call   20bed30 <Java_com_roblox_universalapp_logging_JNILoggingProtocol_nativeLogRobloxTelemetryEvent@@LIBROBLOX+0x58fc>
 242cb96:	48 8b 1b             	mov    (%rbx),%rbx
 242cb99:	48 8b 7b 18          	mov    0x18(%rbx),%rdi
 242cb9d:	49 8b 37             	mov    (%r15),%rsi
 242cba0:	e8 c1 02 00 00       	call   242ce66 <Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2StartAppWithParams@@LIBROBLOX+0x5e7a8>
 242cba5:	80 3d 34 6d c6 04 00 	cmpb   $0x0,0x4c66d34(%rip)        # 70938e0 <strncat@plt+0x5d2180>
 242cbac:	0f 84 b2 00 00 00    	je     242cc64 <Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2StartAppWithParams@@LIBROBLOX+0x5e5a6>
 242cbb2:	49 8b 07             	mov    (%r15),%rax
 242cbb5:	48 85 c0             	test   %rax,%rax
 242cbb8:	0f 8e a6 00 00 00    	jle    242cc64 <Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2StartAppWithParams@@LIBROBLOX+0x5e5a6>
 242cbbe:	48 8b 3d 0b 6d c6 04 	mov    0x4c66d0b(%rip),%rdi        # 70938d0 <strncat@plt+0x5d2170>
 242cbc5:	40 80 ff 06          	cmp    $0x6,%dil
 242cbc9:	0f 92 c1             	setb   %cl
 242cbcc:	f7 c7 00 fc 00 00    	test   $0xfc00,%edi
 242cbd2:	0f 94 c2             	sete   %dl
 242cbd5:	08 ca                	or     %cl,%dl
 242cbd7:	75 48                	jne    242cc21 <Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2StartAppWithParams@@LIBROBLOX+0x5e563>
 242cbd9:	48 8b 35 f8 6c c6 04 	mov    0x4c66cf8(%rip),%rsi        # 70938d8 <strncat@plt+0x5d2178>
 242cbe0:	48 8d 4d c0          	lea    -0x40(%rbp),%rcx
 242cbe4:	48 89 01             	mov    %rax,(%rcx)
 242cbe7:	48 c7 85 70 fe ff ff 	movq   $0x3,-0x190(%rbp)
 242cbee:	03 00 00 00 
 242cbf2:	48 89 8d 78 fe ff ff 	mov    %rcx,-0x188(%rbp)
 242cbf9:	0f 10 85 70 fe ff ff 	movups -0x190(%rbp),%xmm0
 242cc00:	0f 11 04 24          	movups %xmm0,(%rsp)
 242cc04:	48 8d 0d d9 c7 eb fd 	lea    -0x2143827(%rip),%rcx        # 2e93e4 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x1828e0c>
 242cc0b:	41 b8 48 00 00 00    	mov    $0x48,%r8d
 242cc11:	ba 04 00 00 00       	mov    $0x4,%edx
 242cc16:	41 b9 01 00 00 00    	mov    $0x1,%r9d
 242cc1c:	e8 e4 15 ba ff       	call   1fce205 <Java_com_roblox_engine_jni_NativeSettingsInterface_nativeInitFastLog@@LIBROBLOX+0xb11>
 242cc21:	e8 b6 50 c9 ff       	call   20c1cdc <Java_com_roblox_universalapp_logging_JNILoggingProtocol_nativeLogRobloxTelemetryEvent@@LIBROBLOX+0x88a8>
 242cc26:	49 8b 17             	mov    (%r15),%rdx
 242cc29:	48 8b 08             	mov    (%rax),%rcx
 242cc2c:	48 8d 7d b0          	lea    -0x50(%rbp),%rdi
 242cc30:	48 89 c6             	mov    %rax,%rsi
 242cc33:	ff 51 50             	call   *0x50(%rcx)
 242cc36:	4c 8b 65 b8          	mov    -0x48(%rbp),%r12
 242cc3a:	4d 85 e4             	test   %r12,%r12
 242cc3d:	74 25                	je     242cc64 <Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2StartAppWithParams@@LIBROBLOX+0x5e5a6>
 242cc3f:	48 c7 c0 ff ff ff ff 	mov    $0xffffffffffffffff,%rax
 242cc46:	f0 49 0f c1 44 24 08 	lock xadd %rax,0x8(%r12)
 242cc4d:	48 85 c0             	test   %rax,%rax
 242cc50:	75 12                	jne    242cc64 <Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2StartAppWithParams@@LIBROBLOX+0x5e5a6>
 242cc52:	49 8b 04 24          	mov    (%r12),%rax
 242cc56:	4c 89 e7             	mov    %r12,%rdi
 242cc59:	ff 50 10             	call   *0x10(%rax)
 242cc5c:	4c 89 e7             	mov    %r12,%rdi
 242cc5f:	e8 3c 38 7f 00       	call   2c204a0 <Java_com_google_androidgamesdk_GameActivity_initializeNativeCode@@LIBROBLOX+0x22750>
 242cc64:	48 8b 3d 65 6c c6 04 	mov    0x4c66c65(%rip),%rdi        # 70938d0 <strncat@plt+0x5d2170>
 242cc6b:	89 f8                	mov    %edi,%eax
 242cc6d:	c1 e8 08             	shr    $0x8,%eax
 242cc70:	40 80 ff 06          	cmp    $0x6,%dil
 242cc74:	0f 92 c1             	setb   %cl
 242cc77:	3c 03                	cmp    $0x3,%al
 242cc79:	0f 92 c0             	setb   %al
 242cc7c:	08 c8                	or     %cl,%al
 242cc7e:	75 1c                	jne    242cc9c <Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2StartAppWithParams@@LIBROBLOX+0x5e5de>
 242cc80:	48 8b 35 51 6c c6 04 	mov    0x4c66c51(%rip),%rsi        # 70938d8 <strncat@plt+0x5d2178>
 242cc87:	41 8b 8e 40 01 00 00 	mov    0x140(%r14),%ecx
 242cc8e:	48 8d 15 5c 6f 0e fe 	lea    -0x1f190a4(%rip),%rdx        # 513bf1 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x15fe5ff>
 242cc95:	31 c0                	xor    %eax,%eax
 242cc97:	e8 51 2f cc ff       	call   20efbed <Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2InitWithParams@@LIBROBLOX+0x3bb8>
 242cc9c:	41 83 be 40 01 00 00 	cmpl   $0x0,0x140(%r14)
 242cca3:	00
```

- **Prologue:** `242cb5e..242cb6b` saves `rbp`, `r15`, `r14`, `r13`, `r12`, `rbx` and allocates `0x2b8` bytes on stack. `rsi` is saved to `r15` (`242cb72`), and `rdi` is saved to `r14` (`242cb75`).
- **Decisive `r14` write:** `242cb75` is the **only** instruction that writes `r14` before `242cc70`. There is no `call` return moved into `r14` and no conditional branch that zeroes `r14`:

```text
 242cb6b:	48 81 ec b8 02 00 00 	sub    $0x2b8,%rsp
 242cb72:	49 89 f7             	mov    %rsi,%r15
 242cb75:	49 89 fe             	mov    %rdi,%r14
 242cb78:	4c 8b 2d 81 9a bc 04 	mov    0x4bc9a81(%rip),%r13
```

- **Caller provenance (`242cacd..242cadc`):** In caller `242c91a`, `rdi` is loaded from `0x450(%rbx)` (the `SingleSurfaceAppImpl` `UserController` `shared_ptr` data pointer), while `rsi` is `rbx + 0x148` (`mov %r14,%rsi`):

```text
=== 1_11b CALLER-242cacd
 242cacd:	48 8b bb 50 04 00 00 	mov    0x450(%rbx),%rdi
 242cad4:	4c 89 f6             	mov    %r14,%rsi
 242cad7:	e8 82 00 00 00       	call   242cb5e
```

---

## 4. Register and Memory State at Crash (§3.3)

Captured from `recon/logs/probe_1_11b_crash.log` using `recon/logs/probe_1_11b_crash.gdb`
(`--lib recon/tmp/lib/x86_64/libroblox.unpacked.so --drive-app`):

```text
=== 1_11b CALLEE-ENTRY tid=2
=== 1_11b CALLEE-ENTRY rdi=0x0 rsi=0x7fffaeed01e0 rbx=0x7fffaeed0098 rbp=0x7fffae00eb30 r14=0x7fffaeed01e0
=== 1_11b CALLEE-ENTRY x/2gx rbx+0x450 (rdi source):
0x7fffaeed04e8:	0x0000000000000000	0x0000000000000000
=== 1_11b CALLEE-ENTRY x/4gx rsi (caller rbx+0x148):
0x7fffaeed01e0:	0x0000000000000000	0x0000000000000000
0x7fffaeed01f0:	0x5a5a5a5a5a5a0000	0x00007fffae858180

=== 1_11b AT-CRASH ===
rax            0x1                 1
rbx            0x7ffff5faade0      140737320234464
rcx            0x7ffff55bb701      140737309816577
rdx            0x7fffee709b00      140737193745152
rsi            0x7fffae00e390      140736112681872
rdi            0x300               768
rbp            0x7fffae00e870      0x7fffae00e870
rsp            0x7fffae00e590      0x7fffae00e590
r8             0x7fffae00e2c0      140736112681664
r9             0xc                 12
r10            0xc                 12
r11            0x246               582
r12            0x7fffeeb91050      140737198493776
r13            0x7fffeeb91050      140737198493776
r14            0x0                 0
r15            0x7fffaeed01e0      140736128156128
rip            0x7ffff0fecc9c      0x7ffff0fecc9c
eflags         0x10202             [ IF RF ]
cs             0x33                51
ss             0x2b                43
ds             0x0                 0
es             0x0                 0
fs             0x0                 0
gs             0x0                 0
fs_base        0x7fffae00f6c0      140736112686784
gs_base        0x0                 0
=== 1_11b RIP-BASE = 0x242cc9c
=== 1_11b DISASM-AT-RIP ===
   0x7ffff0fecc8c:	add    %al,(%rax)
   0x7ffff0fecc8e:	lea    -0x1f190a4(%rip),%rdx        # 0x7fffef0d3bf1
   0x7ffff0fecc95:	xor    %eax,%eax
   0x7ffff0fecc97:	call   0x7ffff0cafbed
=> 0x7ffff0fecc9c:	cmpl   $0x0,0x140(%r14)
   0x7ffff0fecca4:	jne    0x7ffff0fece01
   0x7ffff0feccaa:	lea    -0x188(%rbp),%r12
   0x7ffff0feccb1:	movl   $0x0,-0x8(%r12)
=== 1_11b r14 = 0x0
=== 1_11b bt ===
#0  0x00007ffff0fecc9c in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#1  0x00007ffff0fecadc in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#2  0x00007ffff183a4c0 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#3  0x00007ffff0ba04ae in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#4  0x00007ffff0ba0327 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#5  0x00007ffff0ba01e8 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#6  0x00007ffff7aa5c42 in start_thread () from /lib64/libc.so.6
#7  0x00007ffff7b2b19c in __clone3 () from /lib64/libc.so.6
=== 1_11b x/4gx rbx+0x148 ===
0x7ffff5faaf28:	0x0000000000000000	0x0000000000000000
0x7ffff5faaf38:	0x0000000000000000	0x0000000000000000
=== 1_11b x/4gx rsi ===
0x7fffae00e390:	0x00007fffae00e378	0x0000000000000000
0x7fffae00e3a0:	0x00007fffae00e7f0	0x00007ffff0b82434
=== 1_11b saved caller rbx at rbp-0x28 ===
0x7fffae00e848:	0x00007fffaeed0098
=== 1_11b caller rbx+0x450 ===
0x7fffaeed04e8:	0x0000000000000000	0x0000000000000000
```

---

## 5. Driver-Harness Activation (§3.4)

From `src/loader/main.cpp:169-182` and `227-229`:

- `--drive-app` sets `drive_app_flag = true` (`drive_start_only = false`) and
  invokes `drive_app(handle, env, true)` after `JNI_OnLoad` returns `JNI_VERSION_1_6`.
- `--drive-app-start` sets `drive_app_flag = true` and `drive_start_only = true`.
- Without `--drive-app` / `--drive-app-start`, `rbx_launcher` exits `0` after `JNI_OnLoad`.

Exact reproduction command:

```text
=== 1_11b REPRO-COMMAND
distrobox enter rbx-dev -- bash -lc 'cd /var/home/xvolfic/roblox-android-executor && \
  timeout 120 gdb -q -batch -x recon/logs/probe_1_11b_crash.gdb build/src/rbx_launcher'
```

With `LD_LIBRARY_PATH=build/android_stubs` and inferior arguments
`--lib recon/tmp/lib/x86_64/libroblox.unpacked.so --drive-app`.

---

## 6. 1.11 Gate-Doc Addendum (§3.5)

Added the following blockquote to `docs/PHASE_1_11_GATE.md` §2:

```diff
 `JNI_OnLoad` is therefore `0x1fa85ad`; `0x1fa9f74` is `JNI_OnLoad+0x19c7`,
 `0x1fa90eb` is `JNI_OnLoad+0xb3e`, `0x1fa9e02` is `JNI_OnLoad+0x1855`.
 
+> **Note (1.11b addendum):** the Exception family reads/writes the file-scope
+> `thread_local jthrowable g_pending_exception` declared at `jni_shim.cpp:38`.
+> A body-local grep for `thread_local` does not see it. Confirmed coherent:
+> ThrowNew writes, ExceptionCheck reads, ExceptionOccurred returns, ExceptionClear zeros.
+
 ### 2.1 The branch body at `0x1fa9f74`
```

---

## 7. Classification of `r14 = 0` (§4.7)

**Classification: `D-object-lifecycle`**

`r14` at `$b + 0x242cc9c` is null because `SingleSurfaceAppImpl+0x450`
(`std::__ndk1::shared_ptr<UserController>`) is never populated during
`nativeAppBridgeV2InitWithParams` (`0x20ee1a6`), and no unimplemented JNI mock
runs prior to the skip:

1. **Constructor zeroes `+0x450`:** `SingleSurfaceAppImpl` constructor (`0x20ed9be`)
   zeroes `+0x448` and `+0x458`; `+0x450` starts `0`.
2. **Enclosing init method IS entered, but skips `UserController` creation:**
   `recon/logs/probe_1_11b_trace2.log` shows `0x20ee1a6` (`CREATE-USERCTRL-ENTER`)
   is entered on Thread 2 during `nativeAppBridgeV2InitWithParams`:

```text
=== 1_11b TRACE2-ORDER
=== 1_11b CREATE-USERCTRL-ENTER tid=2 rdi=0x7ffff5fab610 rsi=0x7fffae0b3780 rdx=0x7fffae0b3858
[1.10] driver: return nativeAppBridgeV2InitWithParams
...
=== 1_11b METHOD-242c91a tid=2
=== 1_11b METHOD-242cb5e tid=2 rdi=0x0
Thread 2 "Main" received signal SIGSEGV, Segmentation fault.
```

3. **Why `0x20ee1a6` skips the setter (`0x20eee11: mov %r14,0x450(%rbx)`):**
   At `0x20eeca6..0x20eecb2`, `0x20ee1a6` tests `*(uint8_t*)($b + 0x708c1f0) == 0`
   and jumps over `UserController` allocation (`0x20eecb8..0x20eee4e`) to `0x20eeef2`.
   In `.data.rel.ro` (`$b + 0x6f58d10..0x6f58d28`), `$b + 0x708c1f0` is the flag
   `EnableAppBridgeComponents` (`0x4651c7`), whose runtime value is `0x00`:

```text
=== 1_11b FLAG-708c1f0
0x7ffff5b18d10:	0x00007fffef0251c7	0x0000000000000019
0x7ffff5b18d20:	0x00007ffff5c4c1f0	0x0000000000000001
0x7ffff5c4c1f0:	0x00
.rodata 4651c7: "EnableAppBridgeComponents"
```

4. **Not `A-jni-mock-miss`:** `recon/logs/probe_1_11b_unimpl2.log` confirms
   `host_native_Unimplemented()` is hit **0 times** during `nativeAppBridgeV2InitWithParams`
   (`UNIMPL-TOTAL=1` occurs only later during `nativeAppBridgeV2StartAppWithParams`).
5. **Lifecycle mismatch at `0x2c7a425`:** When `EnableAppBridgeComponents` (`0x708c1f0`)
   is `0`, `0x2c7a425` takes `je 0x2c7a488` and still dispatches `call *0x140(%rcx)`
   (`0x2c7a4ba`) → `0x242c91a` → `0x242cacd` (`mov 0x450(%rbx),%rdi`) → `0x242cb5e`
   → `0x242cc9c` (`cmpl $0x0,0x140(%r14)` with `r14 = 0`).

---

## 8. Verifier Section (pending)

- [ ] Verifier reran `probe_1_11b_crash.gdb` and verified `RIP-BASE = 0x242cc9c`, `r14 = 0x0`
- [ ] Verifier confirmed `docs/PHASE_1_11_GATE.md` §3.5 addendum
- [ ] Verifier verdict: **PASSED** / **INCOMPLETE** / **BLOCKED**
