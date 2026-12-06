# Phase 1.22 — Builder prompt (test UpdateSurfaceGame in isolation + diagnostics if it fails)

**Status:** builder diagnostic complete; **Classification: DEEPER-GATE**.
**Scope:** Step 1 tested `UpdateSurfaceGame` in isolation — returned cleanly, no EGL. Step 2 found no render thread. Step 3 not applicable (UpdateSurfaceApp not called when testing UpdateSurfaceGame).

---

## 1. Provenance

Repository: `/var/home/xvolfic/roblox-android-executor`

```text
=== 1_22 PROVENANCE
$ git rev-parse HEAD
a7ee7e7ed9cb7dd70256e1c1b5516f67fb45bc64

$ git log --oneline -3
a7ee7e7 1.21: BAD-TOKEN-FIXED - real ANativeWindow struct with full vtable clears UpdateSurface crash
8d2ca40 1.18: ANativeWindow_fromSurface returns non-null, EXIT-0-STILL no EGL called
f86cda6 1.17: complete fake vtable slots, drive-app chain completes exit=0

$ sha256sum build/src/rbx_launcher
4f25ecc5d1a35a7a711d5eb1ab4540f698de37e2fd9f8fb04d3e5cbf65add42a  build/src/rbx_launcher
```

Target library and stub hashes:

```text
=== 1_22 HASHES
8711043e42fcd1380d681fecd3719488f9164aaece18b82f78460dc8cdc07a9b  recon/tmp/lib/x86_64/libroblox.unpacked.so
f05136b0151dcc7e74894dbc78aea552d47e0868a5f93d5128afc0287349a7d9  build/android_stubs/libc.so
```

Status entering (from 1.21 gate, commit `a7ee7e7`):

| Fact | Source |
|---|---|
| `UpdateSurfaceGame` at `0x2c783d9`, 5+ arg signature | 1.22 §2.1 |
| `UpdateSurfaceApp` has 8 vtable calls | 1.21e §E |
| Driver makes 0 Call*Method across lifetime | 1.21e §A |
| `nativeScheduleOnFirstFrame` called, returns, exit 0 | 1.19 gate |
| `ANativeWindow_fromSurface` returns `&g_fake_window` with 64-slot vtable | 1.21 gate |
| `UpdateSurfaceAppWithPlatformParams` crashes (UPDATE-CRASH) | 1.20 gate |

---

## 2. Step 1 (mandatory) — test `UpdateSurfaceGame` in isolation

### 2.1 — UpdateSurfaceGame disasm

```text
=== 1_22 §2.1 UPDATESURFACEGAME-DISASM
0000000002c783d9 <Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2UpdateSurfaceGameWithPlatformParams@@LIBROBLOX>:
 2c783d9:	55                   	push   %rbp
 2c783da:	48 89 e5             	mov    %rsp,%rbp
 2c783dd:	41 57                	push   %r15
 2c783df:	41 56                	push   %r14
 2c783e1:	41 55                	push   %r13
 2c783e3:	41 54                	push   %r12
 2c783e5:	53                   	push   %rbx
 2c783e6:	48 81 ec c8 00 00 00 	sub    $0xc8,%rsp
 2c783ed:	4d 89 c7             	mov    %r8,%r15
 2c783f0:	48 89 cb             	mov    %rcx,%rbx
 2c783f3:	49 89 d4             	mov    %rdx,%r12
 2c783f6:	49 89 fe             	mov    %rdi,%r14
  ...
 2c78474:	e8 50 64 75 ff       	call   23ce8c9 <...nativeAppBridgeV2StartAppWithParams@@LIBROBLOX+0x20b>
 2c78489:	ff 90 10 07 00 00    	call   *0x710(%rax)
 2c784a2:	e8 63 65 75 ff       	call   23cea0a <...nativeAppBridgeV2StartAppWithParams@@LIBROBLOX+0x34c>
```

**Signature analysis:**
- `rdi` (arg1 = JNIEnv*) → saved to `%r14`
- `rsi` (arg2 = jclass) → used directly  
- `rdx` (arg3) → saved to `%r12`, passed as jobject arg to calls
- `rcx` (arg4) → saved to `%rbx`, passed as jobject arg to calls
- `r8` (arg5) → saved to `%r15`, passed as jobject arg to JNI table call

**Signature: `(JNIEnv*, jclass, jobject surface, jobject platformParams, jobject extra)`** — 5 args.

### 2.2 — Diff (UpdateSurfaceGame only)

Added `UpdateSurfaceGameWithPlatformParams` call to `drive_app()` after `StartLuaAppDM`, **before** `nativeScheduleOnFirstFrame`. `UpdateSurfaceApp`, `SendAppEventOnAppReady`, and `StartGameWithParam` all remain commented out.

```diff
--- a/src/loader/main.cpp
+++ b/src/loader/main.cpp
@@ -160,6 +160,24 @@ void drive_app(void* handle, JNIEnv env, bool full_chain) {
+    // Phase 1.22 Step 1: test UpdateSurfaceGame as an alternative render trigger.
+    // Signature from disasm (0x2c783d9): (JNIEnv*, jclass, jobject surface, jobject platformParams, jobject extra)
+    //   rdi=env, rsi=jclass, rdx=arg3→r12 (surface), rcx=arg4→rbx (platformParams), r8=arg5→r15 (extra)
+    void* game_sym = dlsym(handle,
+        "Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2UpdateSurfaceGameWithPlatformParams");
+    if (game_sym != nullptr) {
+        using UpdateGameFn = int (*)(JNIEnv, jclass, jobject, jobject, jobject);
+        auto fn_game = reinterpret_cast<UpdateGameFn>(game_sym);
+        const jobject receiver = ls::shim_shared_object();
+        jobject fake_surface = (jobject)0x75000000ULL;
+        jobject fake_params = nullptr;
+        jobject fake_extra = nullptr;
+        fprintf(stderr, "[driver] nativeAppBridgeV2UpdateSurfaceGameWithPlatformParams=%p\n",
+                (void*)fn_game);
+        fprintf(stderr, "[driver] call UpdateSurfaceGame(env=%p, receiver=%p, surface=%p, params=%p, extra=%p)\n",
+                static_cast<void*>(env), (void*)receiver, (void*)fake_surface, (void*)fake_params, (void*)fake_extra);
+        int rv = fn_game(env, (jclass)receiver, fake_surface, fake_params, fake_extra);
+        fprintf(stderr, "[driver] return UpdateSurfaceGame rv=%d\n", rv);
+    } else {
+        fprintf(stderr, "[driver] nativeAppBridgeV2UpdateSurfaceGameWithPlatformParams not found via dlsym\n");
+    }
+
     // Phase 1.21: announce the surface to libroblox — SKIPPED for Step 1
     // UpdateSurfaceApp caused UPDATE-CRASH in 1.20; testing UpdateSurfaceGame alone first.
```

### 2.3 — Step 1 probe log

Probe file: `recon/logs/probe_1_22_step1.gdb`

```text
=== 1_22 §2.3 PROBE-LOG
Breakpoint 1, 0x00007ffff0b685be in JNI_OnLoad () from recon/tmp/lib/x86_64/libroblox.unpacked.so
=== 1_22 BASE = 0x7fffeebc0000
Breakpoint 2 at 0x7ffff0fed729  (eglChooseConfig)
...
Breakpoint 17 at 0x7ffff0fed8f8  (eglTerminate)
[liblog] D JNIMain: TelemetryProtocol::setProcessTimeOverride: 0
[driver] FAKE-SINGLETON: base=0x7fffeebc0000 obj=0x40c600 vtable=0x40c380 slot2=0x405420
[1.10] driver: path=A (exported Java_* symbols)
[1.10] driver: nativeAppBridgeSetInitParams=... returned
[1.10] driver: nativeAppBridgeV2InitWithParams=... returned
[1.10] driver: nativeAppBridgeAppStart=... returned
[1.10] driver: nativeAppBridgeV2StartAppWithParams=... returned
[stub] libandroid: ANativeWindow_fromSurface called
[1.10] driver: nativeAppBridgeStartLuaAppDM=... returned
[driver] nativeAppBridgeV2UpdateSurfaceGameWithPlatformParams=0x7ffff18383d9
[driver] call UpdateSurfaceGame(env=0x7ffff79b3768, receiver=0x73000000, surface=0x75000000, params=(nil), extra=(nil))
[stub] libandroid: ANativeWindow_fromSurface called
[stub] libandroid: ANativeWindow_release called
[driver] return UpdateSurfaceGame rv=1515870810
[driver] nativeScheduleOnFirstFrame=0x7ffff1838deb
[driver] call nativeScheduleOnFirstFrame(env=0x7ffff79b3768, receiver=0x73000000, frameTimeNs=16666667)
[driver] return nativeScheduleOnFirstFrame
[Inferior 1 (process ...) exited normally]
```

**Direct run confirms:** `exit=0`, all 5 driver steps + `nativeScheduleOnFirstFrame` + `UpdateSurfaceGame` complete. No EGL breakpoints fired.

---

## 2.4 — Step 1 classification: ST1-NO-EGL

**Classification: `ST1-NO-EGL`**

Evidence:
- `UpdateSurfaceGame` called with `(env, receiver, surface=0x75000000, params=nullptr, extra=nullptr)` ✓
- `UpdateSurfaceGame` returned `rv=1515870810` ✓
- No EGL breakpoints fired ✓
- `nativeScheduleOnFirstFrame` called and returned ✓
- Program exited normally ✓

---

## 3. Step 2 (conditional) — name all worker threads

### 3.1 — Thread probe log

Probe file: `recon/logs/probe_1_22_step2.gdb`

```text
=== 1_22 §3.1 PROBE-LOG
Breakpoint 1 (pthread_setname_np) pending.
Breakpoint 2 (pthread_create) pending.
=== 1_22 ST2 THREAD-NAME rdi=0x7ffff79b3780 rsi(name)=Main
=== 1_22 ST2 THREAD-CREATE rdi=0x7fffffffc948 rsi(attr)=0x0 rdx(start_routine)=0x7ffff0ba01af rcx(arg)=0x7fffae6c1580
[New Thread 0x7fffae00f6c0 (LWP 206511) (id 2)]
=== 1_22 ST2 THREAD-CREATE rdi=0x7fffaf002678 rsi(attr)=0x0 rdx(start_routine)=0x7ffff4c642eb rcx(arg)=0x7fffaf500140
[New Thread 0x7fffad80e6c0 (LWP 206512) (id 3)]
=== 1_22 ST2 THREAD-CREATE rdi=0x7fffaf1d0428 rsi(attr)=0x0 rdx(start_routine)=0x7ffff1881e90 rcx(arg)=0x7fffaf1d0400
[New Thread 0x7fffad00d6c0 (LWP 206513) (id 4)]
=== 1_22 ST2 THREAD-CREATE rdi=0x7fffae00e6c8 rsi(attr)=0x0 rdx(start_routine)=0x7ffff5566a3c rcx(arg)=0x7fffaeea7b00
[New Thread 0x7fffac80c6c0 (LWP 206514) (id 5)]
=== 1_22 ST2 THREAD-NAME rdi=0x7fffad00d6c0 rsi(name)=EventIngest TimerThread
[Inferior 1 (process ...) exited normally]
```

**Threads created:**
| Thread | start_routine (rel) | Function name | Name |
|---|---|---|---|
| 2 | `0x1fe01af` | `nativeGameGlobalInit+0xd5b` | (unnamed) |
| 3 | `0x50a42eb` | FMOD audio function | (unnamed) |
| 4 | `0x2cc1e90` | `getRecentlyPlayedWidgetVariant+0x12ad5` | `EventIngest TimerThread` |
| 5 | `0x6aa6a3c` | `TelemetryBridge_telemetryData+0x5fcd9a` | (unnamed) |

**Named threads:** `Main`, `EventIngest TimerThread`. **No render thread exists.**

### 3.2 — Start routine disasm

| Thread | Rel addr | Function |
|---|---|---|
| 2 | `0x1fe01af` | `nativeGameGlobalInit+0xd5b` |
| 3 | `0x50a42eb` | FMOD `OutputAAudioHeadphonesChanged+0x22cde31` |
| 4 | `0x2cc1e90` | `JNIWidgetDataProtocol_getRecentlyPlayedWidgetVariant+0x12ad5` |
| 5 | `0x6aa6a3c` | `TelemetryBridge_telemetryData+0x5fcd9a` |

None of these are render-related. All are init/audio/widgets/telemetry functions.

### 3.3 — Step 2 classification: ST2-NO-RENDER

**Classification: `ST2-NO-RENDER`**

No thread named anything render-related ("Render", "Graphics", "Draw", "RbxRender"). The render thread never spawns during `--drive-app`.

---

## 4. Step 3 (conditional) — not applicable

Step 3 captures vtable return values inside `UpdateSurfaceApp`. However, Step 1 tests `UpdateSurfaceGame`, not `UpdateSurfaceApp`. Since `UpdateSurfaceApp` is not called in the `--drive-app` path with `UpdateSurfaceGame` active, the vtable breakpoints inside `UpdateSurfaceApp` never fire. Step 3 cannot provide data.

---

## 5. Ask Builder

None needed — the classification is clear from Steps 1-2.

---

## 6. Overall classification: DEEPER-GATE

| Step 1 | Step 2 | Step 3 | Overall |
|---|---|---|---|
| NO-EGL | NO-RENDER | N/A | **1.22 DEEPER-GATE** |

**Classification: `DEEPER-GATE`**

Evidence:
| Check | Result |
|---|---|
| `UpdateSurfaceGame` called, returns `rv=1515870810` | ✅ |
| No EGL functions called | ✅ |
| No render thread exists | ✅ |
| `nativeScheduleOnFirstFrame` completes | ✅ |
| Program exits 0 | ✅ |

Render is gated *after* `UpdateSurfaceGame` returns successfully. The render thread never spawns, and no EGL calls are attempted. 1.23 will need to diagnose the internal state that gates render thread creation — possibly a config flag, a surface validation check, or a dependency on another subsystem that isn't initialized in the `--drive-app` host.

---

## 7. Default launcher exits 0

```text
=== 1_22 DEFAULT-LAUNCHER
env LD_LIBRARY_PATH=build/android_stubs ./build/src/rbx_launcher --lib recon/tmp/lib/x86_64/libroblox.unpacked.so
exit=0
```

Default path (no `--drive-app`, no `RBX_FAKE_SINGLETON`) exits 0.

---

## 8. ctest 6/6

```text
=== 1_22 CTEST
1/6 Test #1: extract_recon_selftest ...........   Passed
2/6 Test #2: launcher_smoke_test ..............   Passed
3/6 Test #3: offset_dumper_smoke_test .........   Passed
4/6 Test #4: gles_stub_test ...................   Passed
5/6 Test #5: unpack_relocs_test ...............   Passed
6/6 Test #6: flags_check ......................   Passed

100% tests passed out of 6
```

Source changes: `src/loader/main.cpp` (UpdateSurfaceGame call added, UpdateSurfaceApp commented out). ctest passes.

---

## Verifier Section (pending)

- [ ] Verifier reran with `RBX_FAKE_SINGLETON=1` and confirmed exit=0
- [ ] Verifier confirmed `UpdateSurfaceGame` called and returned `rv=1515870810`
- [ ] Verifier confirmed no EGL breakpoints hit
- [ ] Verifier confirmed no render thread exists (threads: Main, EventIngest TimerThread, +3 unnamed)
- [ ] Verifier confirmed default launcher exits 0
- [ ] Verifier confirmed ctest 6/6
- [ ] Verifier verdict: **DEEPER-GATE** / **INCOMPLETE**

---

## Stop condition

**PASS as "1.22 DEEPER-GATE"** when:
- `RBX_FAKE_SINGLETON=1` run exits 0 ✓
- `UpdateSurfaceGame` called and returned ✓
- No EGL functions called ✓
- No render thread exists ✓
- Default launcher exits 0 ✓
- ctest 6/6 ✓

**BLOCKED** when:
- UpdateSurfaceGame crashes

**INCOMPLETE** when:
- Step 1 signature can't be determined
- Probe log missing thread names or vtable returns
- ctest fails

The only source change is `src/loader/main.cpp` (UpdateSurfaceGame call added, UpdateSurfaceApp commented out). No EGL implementation attempted. No 2b started.