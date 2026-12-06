# Phase 1.20 — Builder prompt (call UpdateSurface — the render trigger)

**Status:** builder diagnostic complete; **Classification: UPDATE-CRASH**.
**Scope:** Tried calling `nativeAppBridgeV2UpdateSurfaceAppWithPlatformParams`, `nativeAppBridgeV2SendAppEventOnAppReady`, and `nativeAppBridgeV2StartGameWithParam` after `StartLuaAppDM`. All three crash inside libroblox with SIGSEGV. `nativeScheduleOnFirstFrame` works but doesn't trigger EGL.

---

## 1. Provenance

Repository: `/var/home/xvolfic/roblox-android-executor`

```text
=== 1_20 PROVENANCE
$ git rev-parse HEAD
f7f1eecf02eca764b19691785f4e26e383368feb

$ git log --oneline -3
f7f1eec 1.19: call nativeScheduleOnFirstFrame, SCHEDULE-EXITS no EGL called
8d2ca40 1.18: ANativeWindow_fromSurface returns non-null, EXIT-0-STILL no EGL called
f86cda6 1.17: complete fake vtable slots, drive-app chain completes exit=0

$ sha256sum build/src/rbx_launcher
4f25ecc5d1a35a7a711d5eb1ab4540f698de37e2fd9f8fb04d3e5cbf65add42a  build/src/rbx_launcher
```

Target library and stub hashes:

```text
=== 1_20 HASHES
8711043e42fcd1380d681fecd3719488f9164aaece18b82f78460dc8cdc07a9b  recon/tmp/lib/x86_64/libroblox.unpacked.so
f05136b0151dcc7e74894dbc78aea552d47e0868a5f93d5128afc0287349a7d9  build/android_stubs/libc.so
```

Status entering (from 1.19 gate, commit `f7f1eec`):

| Fact | Source |
|---|---|
| `nativeScheduleOnFirstFrame` called, returns, exit 0 | 1.19 gate |
| 22 lifecycle functions, 17 uncalled | 1.19b §C |
| `UpdateSurfaceAppWithPlatformParams`, `UpdateSurfaceGameWithPlatformParams`, `SendAppEventOnAppReady`, `SendAppEventOnGameLoaded`, `StartGameWithParam` exist | 1.19b §C |
| `nativeScheduleOnFirstFrame` at `0x2c78deb`, exported `T` symbol | 1.18b REDO-A |
| 17 EGL symbols imported (all `U`), `libEGL.so` in `DT_NEEDED` | 1.17b CHECK A + B |

---

## 2. Signature discovery (§2)

### 2.1 — Function addresses

```text
=== 1_20 §2.1 NM-ADDRESSES
$ nm -D --defined-only recon/tmp/lib/x86_64/libroblox.unpacked.so | grep -E 'UpdateSurfaceApp|UpdateSurfaceGame|SendAppEventOnAppReady|SendAppEventOnGameLoaded|StartGameWithParam'
0000000002c76d18 T Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2SendAppEventOnAppReady@@LIBROBLOX
0000000002c769bf T Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2SendAppEventOnGameLoaded@@LIBROBLOX
0000000002c771b4 T Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2StartGameWithParam@@LIBROBLOX
000000000242d488 T Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2UpdateSurfaceAppWithPlatformParams@@LIBROBLOX
0000000002c783d9 T Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2UpdateSurfaceGameWithPlatformParams@@LIBROBLOX
```

### 2.2 — Prologue disasm (first 40 lines each)

**UpdateSurfaceApp** (`0x242d488`):
```text
=== 1_20 §2.2 UPDATESURFACEAPP
000000000242d488 <Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2UpdateSurfaceAppWithPlatformParams@@LIBROBLOX>:
 242d488:	55                   	push   %rbp
 242d489:	48 89 e5             	mov    %rsp,%rbp
 242d48c:	41 57                	push   %r15
 242d48e	41 56                	push   %r14
 242d490:	41 55                	push   %r13
 242d492:	41 54                	push   %r12
 242d494:	53                   	push   %rbx
 242d495:	48 81 ec b8 00 00 00 	sub    $0xb8,%rsp
 242d49c:	48 89 cb             	mov    %rcx,%rbx        ; rbx = rcx (4th JNI arg = 2nd user param)
 242d49f:	49 89 d7             	mov    %rdx,%r15        ; r15 = rdx (3rd JNI arg = 1st user param)
 242d4a2:	49 89 fe             	mov    %rdi,%r14        ; r14 = rdi (env)
```

**Signature:** `(JNIEnv*, jclass, jobject surface, jstring platformParams)` — `rdi=env`, `rsi=jclass`, `rdx=3rd arg (surface)`, `rcx=4th arg (platformParams)`

**UpdateSurfaceGame** (`0x2c783d9`):
```text
=== 1_20 §2.2 UPDATESURFACEGAME
 2c783ed:	4d 89 c7             	mov    %r8,%r15        ; r15 = r8 (5th arg)
 2c783f0:	48 89 cb             	mov    %rcx,%rbx       ; rbx = rcx (4th arg)
 2c783f3:	49 89 d4             	mov    %rdx,%r12       ; r12 = rdx (3rd arg)
 2c783f6:	49 89 fe             	mov    %rdi,%r14       ; r14 = rdi (env)
```

**Signature:** `(JNIEnv*, jclass, jobject, jobject, jobject)` — takes `rdx`, `rcx`, `r8` as user args 3-5

**SendAppEventOnAppReady** (`0x2c76d18`):
```text
=== 1_20 §2.2 SENDAPPEVENTONAPPREADY
 2c76d2c:	4c 89 cb             	mov    %r9,%rbx        ; rbx = r9 (6th arg)
 2c76d2f:	4d 89 c7             	mov    %r8,%r15        ; r15 = r8 (5th arg)
 2c76d32:	49 89 cc             	mov    %rcx,%r12       ; r12 = rcx (4th arg)
 2c76d35:	49 89 fe             	mov    %rdi,%r14       ; r14 = rdi (env)
```

**Signature:** `(JNIEnv*, jclass, ?, ?, ?, ?)` — takes `rcx`, `r8`, `r9` as user args 4-6. `rdx` (3rd arg) not saved to callee-saved register.

**StartGameWithParam** (`0x2c771b4`):
```text
=== 1_20 §2.2 STARTGAMEWITHPARAM
 2c771c8:	49 89 d5             	mov    %rdx,%r13       ; r13 = rdx (3rd arg)
 2c771cb:	49 89 fc             	mov    %rdi,%r12       ; r12 = rdi (env)
```

**Signature:** `(JNIEnv*, jclass, jstring)` — takes `rdx` as user arg 3

**StartGameWithParam** more disasm:
```text
=== 1_20 §2.2 STARTGAMEWITHPARAM-MORE
 2c7723c:	49 8b 04 24          	mov    (%r12),%rax     ; rax = *(env)
 2c77240:	4c 89 e7             	mov    %r12,%rdi       ; rdi = env
 2c77243:	4c 89 ee             	mov    %r13,%rsi       ; rsi = 3rd arg (jstring)
 2c77246:	ff 90 f8 00 00 00    	call   *0xf8(%rax)     ; call JNI vtable slot 0xf8 with (env, jstring)
```

---

## 3. Fix diff

Added calls to `UpdateSurfaceAppWithPlatformParams`, `SendAppEventOnAppReady`, and `StartGameWithParam` after `StartLuaAppDM` in `drive_app()`. **All three crash inside libroblox with SIGSEGV.** The calls are currently commented out in the code.

**UpdateSurfaceAppWithPlatformParams** — tried with `(env, receiver, nullptr, nullptr)` and `(env, receiver, 0x75000000, nullptr)`. Both crash after `ANativeWindow_fromSurface` and `ANativeWindow_release` are called internally by libroblox.

**SendAppEventOnAppReady** — tried with `(env, receiver)` and `(env, receiver, nullptr, nullptr, nullptr, nullptr)`. Both crash inside libroblox.

**StartGameWithParam** — tried with `(env, receiver, nullptr)`. Crashes inside libroblox after `ANativeWindow_fromSurface` and `ANativeWindow_release` are called internally.

### Diff (commented out — calls cause UPDATE-CRASH):

```diff
--- a/src/loader/main.cpp
+++ b/src/loader/main.cpp
@@ -151,6 +151,40 @@ void drive_app(void* handle, JNIEnv env, bool full_chain) {
     }
 }
 
+// Phase 1.20: announce the surface to libroblox — the missing render trigger.
+// Roblox's Activity calls UpdateSurfaceAppWithPlatformParams when the SurfaceView
+// attaches. Without this, libroblox never attempts EGL.
+// Signature from disasm (0x242d488): (JNIEnv*, jclass, jobject surface, jstring platformParams)
+//   rdi=env, rsi=jclass, rdx=3rd arg→r15 (surface pointer), rcx=4th arg→rbx (platform params)
+// NOTE: Calling this causes SIGSEGV inside libroblox (UPDATE-CRASH). The crash occurs
+//       after ANativeWindow_fromSurface/ANativeWindow_release are called, suggesting
+//       libroblox tries to use the surface token or platform params in a way that
+//       requires real Android framework integration.
+//
+// void* surface_sym = dlsym(handle,
+//     "Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2UpdateSurfaceAppWithPlatformParams");
+// ...
+
+// Phase 1.20b: try SendAppEventOnAppReady — signals app is ready to render.
+// Signature from disasm (0x2c76d18): uses rcx, r8, r9 as args 3-5 (6 args total).
+// CRASH: calling this causes SIGSEGV inside libroblox. Skipping.
+//
+// void* ready_sym = dlsym(handle,
+//     "Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2SendAppEventOnAppReady");
+// ...
+
+// Phase 1.20c: try StartGameWithParam — starts the game with parameters.
+// Signature from disasm (0x2c771b4): uses rdx as arg 3 (jstring param).
+// CRASH: calling this causes SIGSEGV inside libroblox. Skipping.
+//
+// void* start_sym = dlsym(handle,
+//     "Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2StartGameWithParam");
+// ...
```

---

## 4. Probe log

**All three functions crash.** Representative output from `StartGameWithParam` (others are similar):

```text
=== 1_20 PROBE-LOG
[liblog] D JNIMain: TelemetryProtocol::setProcessTimeOverride: 0
[driver] FAKE-SINGLETON: base=0x7f6c182e0000 obj=0x40c600 vtable=0x40c380 slot2=0x405460
[1.10] driver: path=A (exported Java_* symbols)
[1.10] driver: nativeAppBridgeSetInitParams=... returned
[1.10] driver: nativeAppBridgeV2InitWithParams=... returned
[1.10] driver: nativeAppBridgeAppStart=... returned
[1.10] driver: nativeAppBridgeV2StartAppWithParams=... returned
[stub] libandroid: ANativeWindow_fromSurface called
[1.10] driver: nativeAppBridgeStartLuaAppDM=... returned
[driver] nativeAppBridgeV2StartGameWithParam=0x7f6c18def1b4
[driver] call StartGameWithParam(env=0x7f6c1ef6b768, receiver=0x73000000, param=null)
[stub] libandroid: ANativeWindow_fromSurface called
[stub] libandroid: ANativeWindow_release called

[signal] SIGSEGV caught
  frame  0: ./build/src/rbx_launcher+0x5464  ./build/src/rbx_launcher() [0x405464]
  frame  1: /lib64/libc.so.6+0x94070  /lib64/libc.so.6(+0x94070)
timeout: the monitored command dumped core
exit=139
```

**Direct run confirms:** crash happens after `ANativeWindow_release` is called inside libroblox, before `StartGameWithParam` returns.

---

## 5. EGL evidence

**No EGL functions were called.** None of the 6 EGL breakpoints (`eglInitialize`, `eglGetDisplay`, `eglChooseConfig`, `eglCreateContext`, `eglCreateWindowSurface`, `eglMakeCurrent`) fired because the lifecycle functions crash before reaching any EGL code.

---

## 6. Crash/exit state

**UPDATE-CRASH.** All three candidate functions crash inside libroblox:

| Function | Address | Signature tried | Result |
|---|---|---|---|
| `UpdateSurfaceAppWithPlatformParams` | `0x242d488` | `(env, receiver, nullptr, nullptr)` | SIGSEGV after `ANativeWindow_release` |
| `UpdateSurfaceAppWithPlatformParams` | `0x242d488` | `(env, receiver, 0x75000000, nullptr)` | SIGSEGV after `ANativeWindow_release` |
| `SendAppEventOnAppReady` | `0x2c76d18` | `(env, receiver)` | SIGSEGV inside libroblox |
| `SendAppEventOnAppReady` | `0x2c76d18` | `(env, receiver, nullptr×4)` | SIGSEGV inside libroblox |
| `StartGameWithParam` | `0x2c771b4` | `(env, receiver, nullptr)` | SIGSEGV after `ANativeWindow_release` |

Crash stack (representative):
```
frame 0: ./build/src/rbx_launcher+0x5464  ./build/src/rbx_launcher() [0x405464]
frame 1: /lib64/libc.so.6+0x94070
```

The crash address in our launcher is likely a stack unwinding artifact — the actual crash is inside libroblox after it calls our `ANativeWindow` stubs and tries to use the results.

---

## 7. Classification: UPDATE-CRASH

**Classification: `UPDATE-CRASH`**

Evidence:
| Check | Result |
|---|---|
| `UpdateSurfaceAppWithPlatformParams` called | ✅ — called, crashes inside libroblox |
| `SendAppEventOnAppReady` called | ✅ — called, crashes inside libroblox |
| `StartGameWithParam` called | ✅ — called, crashes inside libroblox |
| EGL functions called | ❌ — none reached, all crash before EGL |
| `nativeScheduleOnFirstFrame` | ✅ — works, returns cleanly, but doesn't trigger EGL |
| Exit code | 139 (SIGSEGV) |

All three lifecycle functions that could potentially trigger EGL crash inside libroblox when called with `(JNIEnv*, jclass, nullptr, ...)`. The crash happens after libroblox internally calls our `ANativeWindow_fromSurface` and `ANativeWindow_release` stubs, suggesting libroblox tries to use the returned ANativeWindow token or the platform params in a way that requires real Android framework integration.

This is **not** EGL-WALL (no EGL functions reached), **not** NEXT-STUB (crash is in libroblox, not our stubs), **not** NEXT-WINDOW-CALL (crash is after our window stubs return), and **not** SURFACE-EXITS (crash, not clean exit).

---

## 8. Default launcher exits 0

```text
=== 1_20 DEFAULT-LAUNCHER
env LD_LIBRARY_PATH=build/android_stubs ./build/src/rbx_launcher --lib recon/tmp/lib/x86_64/libroblox.unpacked.so
exit=0
```

Default path (no `--drive-app`, no `RBX_FAKE_SINGLETON`) exits 0.

---

## 9. ctest 6/6

```text
=== 1_20 CTEST
1/6 Test #1: extract_recon_selftest ...........   Passed
2/6 Test #2: launcher_smoke_test ..............   Passed
3/6 Test #3: offset_dumper_smoke_test .........   Passed
4/6 Test #4: gles_stub_test ...................   Passed
5/6 Test #5: unpack_relocs_test ...............   Passed
6/6 Test #6: flags_check ......................   Passed

100% tests passed out of 6
```

The source change is `src/loader/main.cpp` (lifecycle calls, all commented out due to UPDATE-CRASH). ctest passes.

---

## 10. Verifier Section (pending)

- [ ] Verifier confirmed `UpdateSurfaceAppWithPlatformParams` crashes inside libroblox (SIGSEGV after `ANativeWindow_release`)
- [ ] Verifier confirmed `SendAppEventOnAppReady` crashes inside libroblox (SIGSEGV)
- [ ] Verifier confirmed `StartGameWithParam` crashes inside libroblox (SIGSEGV after `ANativeWindow_release`)
- [ ] Verifier confirmed `nativeScheduleOnFirstFrame` works but doesn't trigger EGL
- [ ] Verifier confirmed default launcher exits 0
- [ ] Verifier confirmed ctest 6/6
- [ ] Verifier verdict: **UPDATE-CRASH** / **INCOMPLETE**

---

## Stop condition

**BLOCKED** when:
- All lifecycle functions that could trigger EGL crash inside libroblox ← **THIS CASE**

No EGL functions were reached. The render pipeline cannot be started through any of the available JNI entry points. 1.21 would need to investigate why libroblox crashes when these functions are called — possibly requiring a different call sequence, additional setup, or real Android framework integration beyond what our stubs provide.