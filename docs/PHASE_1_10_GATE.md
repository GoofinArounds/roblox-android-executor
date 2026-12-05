# Phase 1.10 — Android app-lifecycle driver harness

**Status:** builder observation complete; verifier rerun pending.
**Entering state:** 1.9 OBSERVATION COMPLETE — class-loader HardAssert cleared,
`JNI_OnLoad` returns, launcher exits 0. Evidence commit `9a62abb`.
**Scope:** build the Android-Activity-lifecycle driver in the launcher;
discover `nativeAppBridge*` and call it in the plausible Roblox Android startup
order; observe the next wall. Hard stop at EGL / `jmp_buf` / media / binder.

The 1.10 amendment supplied §2 (discovery paths) and §13 (predictions). The
remaining sections follow the 1.9 gate layout: provenance, round reports,
what-was-built, what-was-not-built, final wall class, build/tests, verifier.

---

## 1. Provenance

The driver was developed on top of `9a62abb`. The evidence commit records the
diff.

```text
$ git rev-parse HEAD
9a62abb6c819d3493845ede24ffa598546e81275
```

```text
$ git log --oneline -8
9a62abb 1.9: Android JNI capability surface; class-loader HardAssert cleared, NEXT-WALL=other
e5f7508 1.8rst evidence: Track A ABI audit (7 settled, jmp_buf BLOCKED), Track B=B2, 1.9 kickoff
a6ea6ae 1.8rst: translate bionic sigset_t/sigaction to host widths
f5b221e Phase 1.8q evidence: NEXT-WALL=OTHER (JNI HardAssert); C1-C4 and C5 FILE* fixed
584428f 1.8q: settle host-symbol resolution and bionic ABI forwarding
8b9213d Phase 1.8p evidence: H1-CONFIRMED bionic __sF FILE* into glibc fflush; verifier reprobe pending
8ddfeca Phase 1.8p: stub fflush must translate bionic __sF standard streams
04734cf Phase 1.8o evidence: H1-CONFIRMED pthread_t truncation; fix verified, new wall in fflush
```

```text
$ sha256sum build/src/rbx_launcher
5e6781a5a009ac6efe8053789bc60d5593363083e66b0e87d030f87fda06f2fc  build/src/rbx_launcher
$ sha256sum build/android_stubs/libc.so
f05136b0151dcc7e74894dbc78aea552d47e0868a5f93d5128afc0287349a7d9  build/android_stubs/libc.so
```

The target library is unchanged from 1.9:

```text
$ sha256sum recon/tmp/lib/x86_64/libroblox.unpacked.so
8711043e42fcd1380d681fecd3719488f9164aaece18b82f78460dc8cdc07a9b  recon/tmp/lib/x86_64/libroblox.unpacked.so
```

Load bases in the final (Round 4) run:

```text
=== 1_10 R4 BASE = 0x7fffeebc0000
```

```text
=== 1_10 SOLIB ===
From                To                  Syms Read   Shared Object Library
0x00007ffff7fc1000  0x00007ffff7fff000  Yes         /lib64/ld-linux-x86-64.so.2
0x00007ffff7d00000  0x00007ffff7fb2000  Yes (*)     /lib64/libstdc++.so.6
0x00007ffff7be4000  0x00007ffff7d00000  Yes (*)     /lib64/libm.so.6
0x00007ffff7bb6000  0x00007ffff7be4000  Yes (*)     /lib64/libgcc_s.so.1
0x00007ffff79b8000  0x00007ffff7bb6000  Yes (*)     /lib64/libc.so.6
0x00007fffeebc0000  0x00007ffff79b2000  Yes (*)     recon/tmp/lib/x86_64/libroblox.unpacked.so
0x00007fffeebba000  0x00007fffeebc0000  Yes (*)     build/android_stubs/libandroid.so
0x00007fffeebb6000  0x00007fffeebba000  Yes (*)     build/android_stubs/liblog.so
0x00007fffeebb2000  0x00007fffeebb6000  Yes (*)     build/android_stubs/libOpenMAXAL.so
0x00007fffeebad000  0x00007fffeebb2000  Yes (*)     build/android_stubs/libmediandk.so
0x00007fffeeba6000  0x00007fffeebad000  Yes (*)     build/android_stubs/libGLESv2.so
0x00007fffeeba2000  0x00007fffeeba6000  Yes (*)     build/android_stubs/libEGL.so
0x00007fffeeb9e000  0x00007fffeeba2000  Yes (*)     build/android_stubs/libOpenSLES.so
0x00007fffeeb9a000  0x00007fffeeb9e000  Yes (*)     build/android_stubs/libdl.so
0x00007fffeeb93000  0x00007fffeeb9a000  Yes (*)     build/android_stubs/libm.so
0x00007fffeeb5e000  0x00007fffeeb93000  Yes (*)     build/android_stubs/libc.so
(*): Shared library is missing debugging information.
```

So `$b = 0x7fffeebc0000`, `SOLIB(stub libc) = 0x7fffeeb5e000`,
`SOLIB(libEGL) = 0x7fffeeba2000`, `SOLIB(libmediandk) = 0x7fffeebad000`,
`SOLIB(libandroid) = 0x7fffeebba000`.

Per-round launcher hashes:

| Round | launcher sha256 | build |
|-------|-----------------|-------|
| 1–2 | `989d0bad8560d6b02465c9e05728f6868b70e85e910789bc1020cc84fcfcae6b` | start-only harness (intermediate) |
| 3–4 | `5e6781a5a009ac6efe8053789bc60d5593363083e66b0e87d030f87fda06f2fc` | full startup order (final) |

Rounds 1–2 were developed with the intermediate start-only binary. Their
probes were then regenerated with the final `5e6781a…` binary using
`--drive-app-start`, so the quoted Round 1–2 logs come from the same committed
binary as Rounds 3–4; the `989d0…` hash records only the development binary for
those two rounds.

Full net diff: `recon/logs/diff_1_10.txt` (149 insertions, 0 deletions across
3 files).

---

## 2. Discovery

### Path A — exported via the Java naming convention

```text
=== 1_10 PATH-A nm -D --defined-only recon/tmp/lib/x86_64/libroblox.unpacked.so
=== 1_10 PATH-A filter nativeAppBridge|StartLuaApp
0000000002ca4eca T Java_com_roblox_client_startup_MainGameActivity_nativeAppBridgeSetInitParams@@LIBROBLOX
00000000020b8f75 T Java_com_roblox_engine_jni_NativeAppBridgeInterface_nativeAppBridgeAppStart__Ljava_lang_String_2Ljava_lang_String_2ZLjava_lang_String_2Ljava_lang_String_2Ljava_lang_String_2@@LIBROBLOX
00000000020ec035 T Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2InitWithParams@@LIBROBLOX
0000000002168a6d T Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeStartLuaAppDM@@LIBROBLOX
00000000023ce6be T Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2StartAppWithParams@@LIBROBLOX
=== 1_10 PATH-A END
```

```text
=== 1_10 PATH-A count of T Java_* exports
588
=== 1_10 PATH-A nativeAppBridgeStartup check
(none)
=== 1_10 PATH-A END
```

Path A succeeds. The library exports its Activity/JNI bridge entry points with
Java-mangled names, so the driver resolves them with `dlsym(handle, <name>)`.
The dynamic symbol table holds 588 `Java_*` exports; the five startup entries
above are the ones the driver needs. There is no `nativeAppBridgeStartup`
export, so the `startup-failed` prediction has no entry point to test.

Argument counts were confirmed from the disassembly before calling:

```text
=== 1_10 DISASM SetInitParams 0x2ca4eca
 2ca4ede:	49 89 d4             	mov    %rdx,%r12
 2ca4ee1:	49 89 fe             	mov    %rdi,%r14
=== 1_10 DISASM V2InitWithParams 0x20ec035
 20ec049:	48 89 d3             	mov    %rdx,%rbx
 20ec04c:	49 89 fe             	mov    %rdi,%r14
=== 1_10 DISASM AppStart 0x20b8f75
 20b8f87:	49 89 ce             	mov    %rcx,%r14
 20b8f8a:	49 89 d7             	mov    %rdx,%r15
 20b8f8d:	48 89 fb             	mov    %rdi,%rbx
=== 1_10 DISASM V2StartAppWithParams 0x23ce6be
 23ce6d2:	49 89 d6             	mov    %rdx,%r14
 23ce6d5:	48 89 fb             	mov    %rdi,%rbx
=== 1_10 DISASM StartLuaAppDM 0x2168a6d
 2168a6d:	55                   	push   %rbp
 2168a6e:	48 89 e5             	mov    %rsp,%rbp
 2168a71:	53                   	push   %rbx
 2168a72:	48 83 ec 48          	sub    $0x48,%rsp
 2168a76:	48 8b 1d 83 db e8 04 	mov    0x4e8db83(%rip),%rbx        # 6ff6600 <strncat@plt+0x534ea0>
 2168a7d:	48 8b 03             	mov    (%rbx),%rax
 2168a80:	48 89 45 f0          	mov    %rax,-0x10(%rbp)
 2168a84:	48 8b 3d 2d 8f e9 04 	mov    0x4e98f2d(%rip),%rdi        # 70019b8 <strncat@plt+0x540258>
 2168a8b:	40 80 ff 06          	cmp    $0x6,%dil
 2168a8f:	0f 92 c0             	setb   %al
 2168a92:	f7 c7 00 fc 00 00    	test   $0xfc00,%edi
 2168a98:	0f 94 c1             	sete   %cl
 2168a9b:	08 c1                	or     %al,%cl
 2168a9d:	75 3c                	jne    2168adb <Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeStartLuaAppDM@@LIBROBLOX+0x6e>
 2168a9f:	48 8b 35 1a 8f e9 04 	mov    0x4e98f1a(%rip),%rsi        # 70019c0 <strncat@plt+0x540260>
 2168aa6:	48 c7 45 c0 00 00 00 	movq   $0x0,-0x40(%rbp)
 2168aad:	00	
 2168aae:	48 8d 45 e0          	lea    -0x20(%rbp),%rax
 2168ab2:	48 89 45 c8          	mov    %rax,-0x38(%rbp)
 2168ab6:	0f 10 45 c0          	movups -0x40(%rbp),%xmm0
 2168aba:	0f 11 04 24          	movups %xmm0,(%rsp)
 2168abe:	48 8d 0d c6 60 25 fe 	lea    -0x1da9f3a(%rip),%rcx        # 3beb8b <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x1753665>
 2168ac5:	41 b8 5b 00 00 00    	mov    $0x5b,%r8d
 2168acb:	ba 04 00 00 00       	mov    $0x4,%edx
 2168ad0:	41 b9 01 00 00 00    	mov    $0x1,%r9d
 2168ad6:	e8 2a 57 e6 ff       	call   1fce205 <Java_com_roblox_engine_jni_NativeSettingsInterface_nativeInitFastLog@@LIBROBLOX+0xb11>
 2168adb:	0f                   	.byte 0xf
```

`StartLuaAppDM` overwrites `rdi`/`rsi`/`rdx`/`rcx`/`r8`/`r9` before its first
call (`0x2168ad6`), so it consumes no third JNI argument: the call takes
`(JNIEnv*, jobject)` and nothing else. `AppStart` carries the long-form
signature `(String, String, Z, String, String, String)` — six parameters after
`(JNIEnv*, jobject)`. The other three read one pointer-sized argument (`rdx`).

### Path B — `RegisterNatives`

Path B is implemented but was not required: Path A covers every entry point the
driver calls. `JNIEnv::RegisterNatives` (slot 215) now records every
`(name, signature, fnPtr)` triplet during `JNI_OnLoad`, and
`ls::shim_lookup_registered_native(name)` exposes the map. No entry point used
in this phase depends on it.

### Path C — discovery failure

Not reached. Path A found the bridge family.

---

## 3. Startup order, budget, hard stops

Plausible Android startup order used by the driver:

| # | Entry point | Call shape | Round |
|---|-------------|------------|-------|
| 1 | `nativeAppBridgeSetInitParams` | `(JNIEnv*, jobject, ptr)` | 3 |
| 2 | `nativeAppBridgeV2InitWithParams` | `(JNIEnv*, jobject, ptr)` | 3 |
| 3 | `nativeAppBridgeAppStart` | `(JNIEnv*, jobject, s, s, z, s, s, s)` | 3 |
| 4 | `nativeAppBridgeV2StartAppWithParams` | `(JNIEnv*, jobject, ptr)` | 3 |
| 5 | `nativeAppBridgeStartLuaAppDM` | `(JNIEnv*, jobject)` | 1 |

**Budget:** 1–5 observe→implement→reprobe rounds. This report used 4.
**Hard stops:** `setjmp`/`longjmp`, real EGL/GLES context, `AMediaCodec_*`,
libbinder, loading `/system/lib64/*.so`, `Runtime.exec()` for ART. None was
hit.

Rounds 1–2 call `StartLuaAppDM` alone (the gap named by 1.9). Round 3 switches
to the full order. Round 4 classifies the Round-3 fault.

---

## 4. Round 1 — Path A harness, `StartLuaAppDM` only

Probe: `recon/logs/probe_1_10_round1.gdb` (uses `--drive-app-start`).
Build: `recon/logs/build_1_10_round1.log`.

The driver resolves the entry point and calls it with the shim's shared opaque
object token:

```diff
+using AppBridgeFn = void (*)(JNIEnv, jobject, void*, void*, void*, void*, void*, void*);
+
+const DriverStep kStartOnlySteps[] = {
+    {"nativeAppBridgeStartLuaAppDM",
+     "Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeStartLuaAppDM"},
+};
+
+void drive_steps(void* handle, JNIEnv env, const DriverStep* steps, size_t count) {
+    const jobject receiver = ls::shim_shared_object();
+    for (size_t i = 0; i < count; ++i) {
+        void* sym = dlsym(handle, steps[i].symbol);
+        auto fn = reinterpret_cast<AppBridgeFn>(sym);
+        fn(env, receiver, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr);
+    }
+}
```

The shim exposes the token and the Path-B map:

```diff
+// Phase 1.10 app-lifecycle driver support.
+jobject shim_shared_object();
+void* shim_lookup_registered_native(const char* name);
```

Observed on the start-only path:

```text
=== 1_10 R1-ENTER nativeAppBridgeStartLuaAppDM env=0x40c348 receiver=0x73000000
[New Thread 0x7fffae00f6c0 (LWP 59878) (id 2)]
Thread 2 "Main" received signal SIGSEGV, Segmentation fault.
[Switching to thread 2 (Thread 0x7fffae00f6c0 (LWP 59878))]
0x00007ffff17c32f4 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
=== 1_10 R1 STOP-SIGNAL = 11
=== 1_10 R1 RIP = 0x7ffff17c32f4 RIP-BASE = 0x2c032f4
=== 1_10 R1 FAULT-ADDR = 0x7fffad80fff8 RSP = 0x7fffad810000 FAULT-MINUS-RSP = -8
```

The entry point spawns a thread named `Main`; that thread faults at
`$b + 0x2c032f4`. `FAULT-ADDR` is `RSP - 8`: the fault happens on the
return-address push at the bottom of the thread stack. No EGL/media call
precedes it.

**Next-wall decision:** the call itself is wired correctly (it reaches the
exported function). The crash is inside the native startup, so Round 2
classifies it before changing anything.

---

## 5. Round 2 — classify the start-only crash

Probe: `recon/logs/probe_1_10_round2.gdb`. It arms breakpoints on the shim
entry points, the EGL context calls, the media codec calls, and
`setjmp`/`longjmp` at the moment `StartLuaAppDM` is entered.

```text
=== 1_10 R2-ARMED at StartLuaAppDM entry
[New Thread 0x7fffae00f6c0 (LWP 57283) (id 2)]
Thread 2 "Main" received signal SIGSEGV, Segmentation fault.
=== 1_10 R2 STOP-SIGNAL = 11
=== 1_10 R2 RIP = 0x7ffff17c32f4 RIP-BASE = 0x2c032f4
=== 1_10 R2 HARDSTOP-HITS = []
=== 1_10 R2 JNI-COUNT = {}
=== 1_10 R2 LAST-JNI = []
```

Zero JNI calls and zero hard-stop hits after entry. The crash is therefore not
a shim refusal and not an EGL/media/`setjmp` demand; it is native code on a
worker thread.

**Next-wall decision:** `startup-crashed` is a candidate, but the start-only
call skips the Activity initialization the real Java side performs first.
Round 3 runs the full plausible order before accepting that classification.

---

## 6. Round 3 — full plausible startup order

Probe: `recon/logs/probe_1_10_round3.gdb` (uses `--drive-app`).
Build: `recon/logs/build_1_10_round3.log`.

The driver now walks the five-step order:

```diff
+const DriverStep kFullStartupSteps[] = {
+    {"nativeAppBridgeSetInitParams",
+     "Java_com_roblox_client_startup_MainGameActivity_nativeAppBridgeSetInitParams"},
+    {"nativeAppBridgeV2InitWithParams",
+     "Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2InitWithParams"},
+    {"nativeAppBridgeAppStart",
+     "Java_com_roblox_engine_jni_NativeAppBridgeInterface_nativeAppBridgeAppStart__"
+     "Ljava_lang_String_2Ljava_lang_String_2ZLjava_lang_String_2Ljava_lang_String_2"
+     "Ljava_lang_String_2"},
+    {"nativeAppBridgeV2StartAppWithParams",
+     "Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2StartAppWithParams"},
+    {"nativeAppBridgeStartLuaAppDM",
+     "Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeStartLuaAppDM"},
+};
+
+if (full_chain) {
+    drive_steps(handle, env, kFullStartupSteps, ...);
+} else {
+    drive_steps(handle, env, kStartOnlySteps, ...);
+}
```

The first three calls return. The fourth reaches the Android window/surface
stub, and the wall moves:

```text
=== 1_10 R3-ENTER SetInitParams
=== 1_10 R3-ENTER V2InitWithParams
[New Thread 0x7fffae00f6c0 (LWP 57454) (id 2)]
[New Thread 0x7fffad80e6c0 (LWP 57455) (id 3)]
[Thread 0x7fffad80e6c0 (LWP 57455) (id 3) exited]
=== 1_10 R3-ENTER AppStart
[New Thread 0x7fffad00d6c0 (LWP 57456) (id 4)]
[New Thread 0x7fffac80c6c0 (LWP 57457) (id 5)]
[New Thread 0x7fffa7fff6c0 (LWP 57458) (id 6)]
=== 1_10 R3-ENTER V2StartAppWithParams
[New Thread 0x7fffad80e6c0 (LWP 57459) (id 7)]
=== 1_10 R3-HARDSTOP-HIT ANativeWindow_fromSurface
[stub] libandroid: ANativeWindow_fromSurface called
Thread 2 "Main" received signal SIGSEGV, Segmentation fault.
=== 1_10 R3 STOP-SIGNAL = 11
=== 1_10 R3 RIP = 0x7ffff17c3362 RIP-BASE = 0x2c03362
=== 1_10 R3 STEPS-ENTERED = ['SetInitParams', 'V2InitWithParams', 'AppStart', 'V2StartAppWithParams']
=== 1_10 R3 HARDSTOP-HITS = ['ANativeWindow_fromSurface']
```

`ANativeWindow_fromSurface` is not an EGL context request; it is the window
stub (`src/android_stubs/android_stub.cpp:60`) returning `nullptr`. The crash
moved from `$b + 0x2c032f4` to `$b + 0x2c03362` and now happens on a worker
thread while the driver's main thread is blocked in `V2StartAppWithParams`.

**Next-wall decision:** the full order advances the startup, so the wall is no
longer "no driver". Round 4 pins the fault address and the JNI/hard-stop
counters to classify it.

---

## 7. Round 4 — classify the full-order crash

Probe: `recon/logs/probe_1_10_round4.gdb`. It arms JNI and hard-stop
breakpoints when `V2StartAppWithParams` is entered, and prints the faulting
address.

```text
=== 1_10 R4-ARMED at V2StartAppWithParams
[New Thread 0x7fffad80e6c0 (LWP 60060) (id 7)]
=== 1_10 R4-HIT ANativeWindow_fromSurface
Thread 7 "HttpClient" received signal SIGSEGV, Segmentation fault.
[Switching to thread 7 (Thread 0x7fffad80e6c0 (LWP 60060))]
=== 1_10 R4 STOP-SIGNAL = 11
=== 1_10 R4 FAULT-ADDR = 0x7fffad00ef98
=== 1_10 R4 RIP = 0x7ffff0b69f9b RIP-BASE = 0x1fa9f9b
=== 1_10 R4 RSP = 0x7fffad00efa0 RBP = 0x7fffad00f070
=== 1_10 R4 FAULT-MINUS-RSP = -8
=== 1_10 R4 HARDSTOP-HITS = ['ANativeWindow_fromSurface']
=== 1_10 R4 JNI-COUNT = {'GetMethodID': 3, 'CallObject': 3, 'GetFieldID': 3}
=== 1_10 R4 LAST-JNI = ['GetMethodID(mid=0x7fffeee7807b)', 'CallObject(obj=0x0 mid=0x71000470)', 'GetMethodID(mid=0x7fffeede71be)', 'CallObject(obj=0x0 mid=0x710003e0)', 'GetMethodID(mid=0x7fffeee03de3)', 'CallObject(obj=0x0 mid=0x71000480)']
```

The fault address `0x7fffad00ef98` is exactly `rsp - 8`
(`FAULT-MINUS-RSP = -8`): the return-address push of the call at
`$b + 0x1fa9f9b` hits the exhausted thread stack. The disassembly of that call
site is:

```text
=== 1_10 R4 DISASM $b+0x1fa9f9b
 1fa9f90:	48 8d bd 40 ff ff ff 	lea    -0xc0(%rbp),%rdi
 1fa9f97:	31 f6                	xor    %esi,%esi
 1fa9f99:	31 d2                	xor    %edx,%edx
 1fa9f9b:	e8 90 fe c5 00       	call   2c09e30 <Java_com_google_androidgamesdk_GameActivity_initializeNativeCode@@LIBROBLOX+0xc0e0>
 1fa9fa0:	84 c0                	test   %al,%al
```

The backtrace repeats the same return address, which is the stack-exhaustion
signature:

```text
=== 1_10 R4 ALL-BT
Thread 7 (Thread 0x7fffad80e6c0 (LWP 60060) "HttpClient"):
#0  0x00007ffff0b69f9b in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#1  0x00007ffff0b6a01a in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#2  0x00007ffff0b6a01a in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#3  0x00007ffff0b6a01a in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#4  0x00007ffff0b6a01a in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#5  0x00007ffff0b6a01a in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
```

Other threads are healthy: the second `HttpClient` thread is in `poll`, the
driver's main thread is in `syscall`, and the remaining `Main` threads are in
`futex`/`syscall`. Only the recursing worker dies.

Classification:

| Candidate | Ruled in/out | Evidence |
|-----------|--------------|----------|
| `jni-mock-miss` | **out** | only 9 JNI calls after arming (`GetMethodID` 3, `CallObject` 3, `GetFieldID` 3); the crashing backtrace is libroblox frames only, with no shim frame |
| `hard-stop-egl` | **out** | no `eglCreateContext`/`eglMakeCurrent`/EGL surface hit; the only stub hit is `ANativeWindow_fromSurface` |
| `hard-stop-media` | **out** | no `AMediaCodec_*` hit |
| `jmp_buf` | **out** | no `setjmp`/`longjmp` hit |
| `startup-crashed` | **in** | SIGSEGV (stack exhaustion) in a worker thread spawned by `V2StartAppWithParams`; `FAULT-ADDR = rsp - 8`; repeated return address |

**Next-wall decision:** `startup-crashed`. The driver is correct — the entry
points are found and the first four calls run — but `V2StartAppWithParams`
starts a worker that recurses until its stack is exhausted. That is a new
native-startup problem, not a JNI capability gap and not one of the hard stops.

---

## 8. What was built

| Area | Verdict | Evidence |
|------|---------|----------|
| Path A discovery | WORKING | 5 startup entries resolved from 588 exported `Java_*` symbols |
| Driver harness | WORKING | `--drive-app` walks the 5-step order; `--drive-app-start` holds the Round 1/2 start-only path |
| Path B recorder | IMPLEMENTED, UNUSED | `RegisterNatives` slot 215 records `(name, signature, fnPtr)`; `shim_lookup_registered_native` exposes it |
| Shared receiver token | WORKING | `ls::shim_shared_object()` returns `0x73000000`; the shim never dereferences it |
| Start-only call | REACHED WALL | `StartLuaAppDM` spawns a `Main` thread that faults at `$b + 0x2c032f4` |
| Full startup order | REACHED WALL | `SetInitParams`/`V2InitWithParams`/`AppStart` return; `V2StartAppWithParams` reaches `ANativeWindow_fromSurface`, then a worker faults at `$b + 0x1fa9f9b` |
| Default launcher | UNCHANGED | no `--drive-app*` flag → plain `JNI_OnLoad`, exit 0 |

The default path is preserved: `launcher_smoke_test` and the 1.9 behaviour do
not depend on the driver.

---

## 9. What was NOT built

| Area | Verdict | Reason / evidence |
|------|---------|-------------------|
| Non-null `ANativeWindow` / real surface | NOT BUILT | the stub returns `nullptr`; building a real window is the next phase |
| Real EGL/GLES context | NOT BUILT (hard stop) | no EGL context call observed; `HARDSTOP-HITS` contains only `ANativeWindow_fromSurface` |
| `AMediaCodec_*` / `AMediaExtractor_*` | NOT BUILT (hard stop) | no media call observed |
| libbinder / `IPCThreadState` | NOT BUILT (hard stop) | no binder call observed |
| Real `/system/lib64` `.so` load | NOT BUILT (hard stop) | not attempted |
| ART / DEX parsing / DEX execution | NOT BUILT | out of scope for every phase |
| App main loop / message pump | NOT BUILT | the worker fault happens before a loop exists |
| Recursion fix | NOT ATTEMPTED | 1.10 is an observation phase; the fault is reported, not patched |

The driver does not fabricate an Activity, does not call `RegisterNatives`
entries it did not need, and does not alter the 1.8q/1.8rst code.

---

## 10. Final NEXT-WALL-CLASS

```text
NEXT-WALL-CLASS = startup-crashed
```

The app-lifecycle driver is in place and the startup order advances through
`SetInitParams`, `V2InitWithParams`, and `AppStart`. `V2StartAppWithParams`
then calls `ANativeWindow_fromSurface` (stub returns null) and a worker thread
recurses to stack exhaustion:

```text
=== 1_10 R4 STOP-SIGNAL = 11
=== 1_10 R4 FAULT-ADDR = 0x7fffad00ef98
=== 1_10 R4 RIP = 0x7ffff0b69f9b RIP-BASE = 0x1fa9f9b
=== 1_10 R4 RSP = 0x7fffad00efa0 RBP = 0x7fffad00f070
=== 1_10 R4 FAULT-MINUS-RSP = -8
=== 1_10 R4 HARDSTOP-HITS = ['ANativeWindow_fromSurface']
=== 1_10 R4 JNI-COUNT = {'GetMethodID': 3, 'CallObject': 3, 'GetFieldID': 3}
```

`FAULT-ADDR` is `rsp - 8`, the return-address push of the `call` at
`$b + 0x1fa9f9b`; the backtrace repeats `$b + 0x1faa01a`. This is a native
stack-exhaustion crash, not a JNI mock miss and not an EGL/media/`jmp_buf`
demand.

**Input for the next phase:** decide whether the surface path (`ANativeWindow`
returning null, then `V2StartAppWithParams`) must be supplied with a fake
window/surface before the worker recursion can be studied; if a real EGL
surface is required, that is the Wayland/X11 hard stop and must be a separate
phase.

---

## 11. Build and tests

Final build (`recon/logs/build_1_10_round3.log`):

```text
[ 97%] Built target dump_offsets
[100%] Linking CXX executable rbx_launcher
[100%] Built target rbx_launcher
```

Default launcher (no driver):

```text
[liblog] D JNIMain: TelemetryProtocol::setProcessTimeOverride: 0
exit=0
```

Full suite (`recon/logs/ctest_1_10.log`):

```text
100% tests passed out of 6
```

```text
    Start 5: unpack_relocs_test
5/6 Test #5: unpack_relocs_test ...............   Passed    6.16 sec
    Start 6: flags_check
6/6 Test #6: flags_check ......................   Passed    0.23 sec

100% tests passed out of 6

Total Test time (real) =   8.11 sec
```

The driver tests are probes, not CTest cases: they intentionally fault the
library, so they are not part of the 6-test suite.

---

## 12. Verifier rerun (must be completed by the verifier)

- [ ] `git rev-parse HEAD` is the 1.10 evidence commit (the commit containing
      this document).
- [ ] `sha256sum build/src/rbx_launcher` is
      `5e6781a5a009ac6efe8053789bc60d5593363083e66b0e87d030f87fda06f2fc`.
- [ ] `sha256sum build/android_stubs/libc.so` is
      `f05136b0151dcc7e74894dbc78aea552d47e0868a5f93d5128afc0287349a7d9`.
- [ ] `ctest --test-dir build --output-on-failure` prints
      `100% tests passed out of 6`.
- [ ] `gdb -q -batch -x recon/logs/probe_1_10_round1.gdb build/src/rbx_launcher`
      reproduces `STOP-SIGNAL = 11`, `RIP-BASE = 0x2c032f4` on the start-only
      path.
- [ ] `gdb -q -batch -x recon/logs/probe_1_10_round4.gdb build/src/rbx_launcher`
      reproduces `HARDSTOP-HITS = ['ANativeWindow_fromSurface']`,
      `JNI-COUNT = {'GetMethodID': 3, 'CallObject': 3, 'GetFieldID': 3}`, and
      `RIP-BASE = 0x1fa9f9b`.
- [ ] The verifier confirms `0x7fffad00ef98 == rsp - 8` (stack exhaustion) and
      accepts `NEXT-WALL-CLASS = startup-crashed`; 1.11 is not pre-written by
      the builder.

The builder leaves this section unchecked and does **not** stamp PASSED.

---

## 13. Predictions validated

| # | Prediction | Actual |
|---|------------|--------|
| 1 | `startup-failed` — `nativeAppBridgeStartup` returns error | **No.** No `nativeAppBridgeStartup` symbol exists; the `nativeAppBridge*` family is the V2/legacy Activity API. The first three called entries return; the fourth faults. |
| 2 | `startup-crashed` — SIGSEGV/SIGABRT inside startup | **Yes.** `STOP-SIGNAL = 11`, stack exhaustion on a worker thread (`RIP-BASE = 0x1fa9f9b`, `FAULT-ADDR = rsp - 8`). |
| 3 | `hard-stop-egl` — EGL context during startup | **No.** No `eglCreateContext`/`eglMakeCurrent`/EGL surface hit. Only `ANativeWindow_fromSurface` (null window stub). |
| 4 | `jni-mock-miss` — a JNI return the library cannot handle | **Ruled out.** Nine JNI calls after arming; the recursion is native and does not go through the shim. |
| 5 | `driver-discovery-failed` — neither path finds natives | **No.** Path A found the full `nativeAppBridge*` family. |
| 6 | `driver-complete` — startup returns to main | **No.** The process faults before `V2StartAppWithParams` returns. |

Actual outcome: **`startup-crashed`**. The crash is a native stack exhaustion,
not a JNI mock miss, and not the EGL hard stop.
