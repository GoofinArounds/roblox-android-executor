# Phase 1.25 — Final lifecycle tests + design escalation

**Status:** COMPLETE. **Classification: `1.25 DESIGN-DECISION`.**
**Outcome:** All three new lifecycle probes are NO-CHANGE. No EGL, no render thread, no crash, no masked crash. The Step-3 null anomaly is explained and fixed (nulls are our own `extra`/`params` arguments) but does not unblock render. Escalating to a design decision: the missing piece is a **looper/task-pump bootstrap**, not another JNI call.

---

## 1. Provenance

```text
=== 1_25 PROVENANCE
$ git rev-parse HEAD
e66fac17d8d1bfe0b1c30040923c44d66494d9c8

$ git log --oneline -3
e66fac1 1.24b: sentinel 0x5A5A5A5A = stack canary, not libroblox status; populate weak-ref slots 226/227; add SIGNAL tracer
82f6f89 1.24: UpdateSurfaceApp-first + frame-loop + sentinel traced to JNIEnv.vtable[0x710] returning NULL
c8660ea 1.23: full lifecycle sequence tested, NO-CHANGE - no EGL, no render thread

$ sha256sum build/src/rbx_launcher
dc64431ad812544e1de36170043d84e35c3b868a168c7a025806e05d45aaf749  build/src/rbx_launcher

$ sha256sum recon/tmp/lib/x86_64/libroblox.unpacked.so build/android_stubs/libc.so
8711043e42fcd1380d681fecd3719488f9164aaece18b82f78460dc8cdc07a9b  recon/tmp/lib/x86_64/libroblox.unpacked.so
f05136b0151dcc7e74894dbc78aea552d47e0868a5f93d5128afc0287349a7d9  build/android_stubs/libc.so
```

---

## 2. Step 1 — SignalGameStreamingResolutionReady + TriggerAppConfigurationChanged

### 2.1 — Signatures (verified by `nm -D` and prologue disasm)

```text
=== 1_25 §2.1 SYMBOLS
0000000002c82005 T Java_com_roblox_engine_jni_NativeInputInterface_nativeSignalGameStreamingResolutionReady@@LIBROBLOX
0000000002c8d3c8 T Java_com_roblox_engine_jni_dev_DevBranchAndCommitInterface_nativeTriggerAppConfigurationChanged@@LIBROBLOX
```

```text
=== 1_25 §2.1 SIGNALGAMESTREAMINGRESOLUTIONREADY @0x2c82005
2c82005: 55             push   %rbp
2c82006: 48 89 e5       mov    %rsp,%rbp
2c82009: bf 04 00 00 00 mov    $0x4,%edi
2c8200e: e8 6f 57 46 ff call   20e7782                  ; singleton accessor(4)
2c82013: 48 89 c7       mov    %rax,%rdi
2c82016: 5d             pop    %rbp
2c82017: e9 b4 f6 18 03 jmp    5e116d0                  ; tail-call real impl
```

```text
=== 1_25 §2.1 TRIGGERAPPCONFIGURATIONCHANGED @0x2c8d3c8
2c8d3c8: 48 8d 3d e9 75 5b 04 lea 0x45b75e9(%rip),%rdi   # 72449b8
2c8d3cf: e9 08 18 4e ff       jmp 216ebdc                  ; tail-call real impl
```

Both are **argument-less thunks** — the JNI `env`/`jclass` registers are never read. Signature used:

```cpp
using SignalFn = void (*)(JNIEnv, jclass);
using ConfigFn = void (*)(JNIEnv, jclass);
```

### 2.2 — Diff (calls added after AppReady, before the frame loop)

```diff
+    // Phase 1.25 Step 1: the two "ready to render" calls never tested before.
+    // Both are argument-less thunks (JNI env/jclass are unused).
+    void* signal_sym = dlsym(handle,
+        "Java_com_roblox_engine_jni_NativeInputInterface_nativeSignalGameStreamingResolutionReady");
+    if (signal_sym != nullptr) {
+        using SignalFn = void (*)(JNIEnv, jclass);
+        auto fn_signal = reinterpret_cast<SignalFn>(signal_sym);
+        const jobject receiver = ls::shim_shared_object();
+        fprintf(stderr, "[driver] call SignalGameStreamingResolutionReady(fn=%p)\n", signal_sym);
+        fn_signal(env, (jclass)receiver);
+        fprintf(stderr, "[driver] return SignalGameStreamingResolutionReady\n");
+    }
+
+    void* config_sym = dlsym(handle,
+        "Java_com_roblox_engine_jni_dev_DevBranchAndCommitInterface_nativeTriggerAppConfigurationChanged");
+    if (config_sym != nullptr) {
+        using ConfigFn = void (*)(JNIEnv, jclass);
+        auto fn_config = reinterpret_cast<ConfigFn>(config_sym);
+        const jobject receiver = ls::shim_shared_object();
+        fprintf(stderr, "[driver] call TriggerAppConfigurationChanged(fn=%p)\n", config_sym);
+        fn_config(env, (jclass)receiver);
+        fprintf(stderr, "[driver] return TriggerAppConfigurationChanged\n");
+    }
```

### 2.3 — Step 1 probe log (`recon/logs/probe_1_25_step1.log`)

Step 1 was built with the Step-2 substitution **disabled** (pass `nullptr`) so this log is uncontaminated.

```text
=== 1_25 §2.3 STEP1
[driver] call SignalGameStreamingResolutionReady(fn=0x7ffff1842005)
[driver] return SignalGameStreamingResolutionReady
[driver] call TriggerAppConfigurationChanged(fn=0x7ffff184d3c8)
[driver] return TriggerAppConfigurationChanged
...
[driver] frame loop complete

EGL breakpoint hits = 0
[New Thread] notices  = 6   (same set as 1.24b)
[trace] SIG lines     = 0
=== 1_25 EXITCODE=0 ===
```

### 2.4 — Step 1 classification: `ST1-NO-CHANGE`

Both calls execute and return; no EGL, no new thread, no crash. Proceed to Step 2.

---

## 3. Step 2 — V2InitWithParams with a non-null argument

### 3.1 — What V2InitWithParams actually consumes

The prompt hypothesised separate string struct fields. The disasm shows **one jobject only**, passed straight to `GetObjectClass`:

```text
=== 1_25 §3.1 V2INITWITHPARAMS @0x20ec035
20ec049: 48 89 d3          mov    %rdx,%rbx          ; rbx = arg1 (JNI arg 3)
20ec04c: 49 89 fe          mov    %rdi,%r14          ; r14 = env
...
20ec0c0: 49 8b 06          mov    (%r14),%rax        ; env->functions
20ec0c3: 4c 89 f7          mov    %r14,%rdi
20ec0c6: 48 89 de          mov    %rbx,%rsi          ; arg1
20ec0c9: ff 90 f8 00 00 00 call   *0xf8(%rax)        ; slot 31 = GetObjectClass
```

`GetObjectClass(nullptr)` returns `nullptr` in our shim, so the null path fed a null class onward. The realistic test is therefore a **non-null jobject**, not separate strings. We still build the three requested string tokens (and log them) and pass `deviceModel` as `arg1`.

### 3.2 — Diff (non-null arg1 for V2InitWithParams)

```diff
-void drive_steps(void* handle, JNIEnv env, const DriverStep* steps, size_t count) {
+void drive_steps(void* handle, JNIEnv env, const DriverStep* steps, size_t count,
+                 jobject v2_init_arg1 = nullptr) {
...
+        jobject arg1 = nullptr;
+        if (v2_init_arg1 != nullptr &&
+            std::strcmp(step.label, "nativeAppBridgeV2InitWithParams") == 0) {
+            arg1 = v2_init_arg1;
+        }
...
-        fn(env, receiver, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr);
+        fn(env, receiver, arg1, nullptr, nullptr, nullptr, nullptr, nullptr);

     if (full_chain) {
+        using NewStringUTFN = jstring (*)(JNIEnv, const char*);
+        auto new_utf = reinterpret_cast<NewStringUTFN>(env->functions->slots[167]);
+        jstring device_model = new_utf ? new_utf(env, "Linux-Android-Emulator") : nullptr;
+        jstring platform_name = new_utf ? new_utf(env, "Android") : nullptr;
+        jstring app_version = new_utf ? new_utf(env, "2.748.1527") : nullptr;
+        fprintf(stderr, "[driver] V2InitWithParams non-null arg1: deviceModel=%p platform=%p version=%p\n", ...);
         drive_steps(handle, env, kFullStartupSteps,
-                    sizeof(kFullStartupSteps) / sizeof(kFullStartupSteps[0]));
+                    sizeof(kFullStartupSteps) / sizeof(kFullStartupSteps[0]), device_model);
```

`NewStringUTF` is invoked through the JNI table (slot 167) because `host_native_NewStringUTF` is a static symbol and not available via `dlsym(RTLD_DEFAULT, ...)`.

### 3.3 — Step 2 probe log (`recon/logs/probe_1_25_step2.log`)

```text
=== 1_25 §3.3 STEP2
[driver] V2InitWithParams non-null arg1: deviceModel=0x74000080 platform=0x74000090 version=0x74000030
[1.10] driver: call nativeAppBridgeV2InitWithParams(env=0x7ffff79b3768, receiver=0x73000000, arg1=0x74000080)
...
[driver] frame loop complete

EGL breakpoint hits = 0
[New Thread] notices  = 6
[trace] SIG lines     = 0
=== 1_25 EXITCODE=0 ===
```

### 3.4 — Step 2 classification: `ST2-NO-CHANGE`

Non-null `arg1` reaches `V2InitWithParams`; no EGL, no new thread, no crash. Proceed to Step 3.

---

## 4. Step 3 — NewWeakGlobalRef(obj=0x0) caller

### 4.1 — Caller trace (`recon/logs/probe_1_25_step3.log`)

Breakpoint on `ls::(anonymous namespace)::host_native_NewWeakGlobalRef(JNIEnv_*, void*)`, printing `obj` (`$rsi`), the return address, and a backtrace. All 14 calls share the same internal wrapper at libroblox offset `0x1fca1f7`:

```text
=== 1_25 §4.1 NEWWEAK CALLS
obj=0x73000000  liboff=0x1fca1f7
obj=0x0         liboff=0x1fca1f7   <-- null #1
obj=0x73000000  liboff=0x1fca1f7
obj=0x0         liboff=0x1fca1f7   <-- null #2
obj=0xfe502b    liboff=0x1fca1f7   = 16666667  (frameTimeNs 1)
obj=0x1fca056   liboff=0x1fca1f7   = 33333334  (frameTimeNs 2)
obj=0x2faf081   liboff=0x1fca1f7   = 50000001  (frameTimeNs 3)
obj=0x3f940ac   liboff=0x1fca1f7   = 66666668  (frameTimeNs 4)
... (remaining frameTimeNs values) ...
```

The two null calls:

```text
=== 1_25 §4.1 NULL #1
#0 host_native_NewWeakGlobalRef
#1 0x...f0b8a1f7  (libroblox +0x1fca1f7)
#2 Java_..._nativeAppBridgeV2UpdateSurfaceGameWithPlatformParams
#3 main
=== 1_25 §4.1 NULL #2
#0 host_native_NewWeakGlobalRef
#1 0x...f0b8a1f7  (libroblox +0x1fca1f7)
#2 Java_..._nativeAppBridgeV2ResumeGameWithPlatformParams
#3 main
```

Contrast — non-null calls come from the frame scheduler:

```text
=== 1_25 §4.1 NON-NULL CONTRAST (0xfe502b)
#0 host_native_NewWeakGlobalRef
#1 libroblox +0x1fca1f7
#2 Java_..._nativeScheduleOnFirstFrame
#3 main
```

Also note: `0xfe502b` is `16666667`, the first `frameTimeNs`. `nativeScheduleOnFirstFrame` weak-refs the `jlong frameTimeNanos` **as if it were a jobject**; our shim accepts it. That is expected given its disasm (`mov %rdx,%rsi; call *0x710(%rax)`).

### 4.2 — Step 3 classification: `ST3-NULL-FROM-DRIVER-ARG`

The nulls are **our own driver arguments**: `UpdateSurfaceGame` and `ResumeGame` are called with `platformParams=nullptr` and `extra=nullptr` (lines 263–264 / 301–302 before this phase). Not a `FindClass`/`GetObjectClass`/internal-state null. This is a variant of `ST3-NULL-FROM-INTERNAL-STATE` where the "state" is the driver-supplied `extra`.

### 4.3 — Targeted fix (non-null params/extra) — `ST3-FIX-NO-CHANGE`

```diff
-        jobject fake_params = nullptr;
-        jobject fake_extra = nullptr;
+        jobject fake_params = (jobject)0x76010008ULL;
+        jobject fake_extra = (jobject)0x76010000ULL;
```

Applied to both `UpdateSurfaceGame` and `ResumeGame`. Result (`recon/logs/probe_1_25_step3_fix.log`):

```text
=== 1_25 §4.3 FIX RUN
[driver] call UpdateSurfaceGame(env=..., surface=0x75000000, params=0x76010008, extra=0x76010000)
[driver] call ResumeGameWithPlatformParams(env=..., surface=0x75000000, params=0x76010008, extra=0x76010000)

NewWeakGlobalRef(obj=0x0) count = 0     (was 2)
EGL breakpoint hits            = 0
[New Thread] notices           = 6
[trace] SIG lines              = 0
=== 1_25 EXITCODE=0 ===
```

The null anomaly is eliminated, but render is still gated elsewhere.

---

## 5. Design Decision

### 5.1 — What 9 phases have ruled out

| Ruled out | Evidence |
|---|---|
| Missing JNI lifecycle call | 1.17–1.25: SetInitParams, V2Init, AppStart, V2StartApp, StartLuaAppDM, UpdateSurfaceApp/Game, StartGame, ResumeGame, GameLoaded, AppReady, ScheduleOnFirstFrame, SignalGameStreaming, TriggerAppConfigurationChanged — all execute, all return |
| Crashes / masked crashes | 1.24b + 1.25: `[trace] SIG` = 0; canary check passes |
| Null driver arguments | 1.25 §4.3: non-null `params`/`extra`/`arg1` — nulls gone, no change |
| The `0x5A5A5A5A` "sentinel" | 1.24b: it is our `__stack_chk_guard`, not a status |
| EGL being attempted and failing | 0 `[stub] libEGL` calls and 0 EGL breakpoint hits |
| Render thread spawning | 6 threads every run; no render thread |

### 5.2 — State of evidence: the queue has no pump

1. **`nativeScheduleOnFirstFrame` only enqueues.** Disasm at `0x2c78deb`: it weak-refs `frameTimeNanos` (`0xfe502b` = 16666667), builds a callback object, calls `6a558ae` (in the MessageBus region), then decrements a refcount. It does **not** spawn a thread and does **not** call ALooper.
2. **`ALooper_*` is never called on our path.** `grep ALooper` across all 1.25 logs = 0 hits. Our libandroid stubs are no-ops anyway (`ALooper_forThread` returns `nullptr`, `ALooper_prepare` returns `0`).
3. **The looper bootstrap lives inside a function we never call.** `ALooper_prepare(1)` + `ALooper_addFd(...)` + `pthread_mutex_lock`/`pthread_cond_broadcast` at `0x2c02105` sit inside `Java_com_google_androidgamesdk_GameActivity_initializeNativeCode` (`0x2bfdd50`). We drive the AppBridge directly and never invoke GameActivity init.
4. **The pump loop is never entered.** The `ALooper_pollOnce` loop at `0x2ca2d87` (inside `Java_com_roblox_client_startup_MainGameActivity_nativeEnableVersionBFlagCache`, `0x2c9e4d4`) polls and checks state flags at `+0x8/+0x9/+0xa` before dispatching callbacks. It never runs because no looper was prepared on our threads.

**Conclusion:** the render callback is queued onto a task/message subsystem that our host never pumps. No further bridge call can help; the missing substrate is the looper/task pump.

### 5.3 — Options for 1.26

- **Option A — implement real ALooper + start the pump (epoll_wait + per-thread dispatcher).** 3–5 turns. Directly addresses the missing substrate. Caveat: since libroblox never calls ALooper on our path, implementing the functions alone is insufficient — we must also reach or replicate the GameActivity bootstrap (`ALooper_prepare` + `addFd` + a thread running the `pollOnce` loop).
- **Option B — find and set libroslox's internal "render enabled" flag via disasm.** 2–4 turns. Invasive, and the pump evidence suggests a flag alone won't dispatch queued work.
- **Option C — call the internal render loop / GameActivity init directly (bypass bridge lifecycle).** 2–4 turns. Most invasive; `GameActivity_initializeNativeCode` is a very large function with many host dependencies.

### 5.4 — Recommendation

**Option A, scoped as "real ALooper + actually run the pump," with a 0.5-turn recon first.** Before writing epoll code, 1.26 should disassemble the `GameActivity_initializeNativeCode` looper block (`0x2c020d0–0x2c02160`) and the pump loop (`0x2ca2d50–0x2ca2de0`) to decide whether to (a) invoke the GameActivity init path with our fake Activity, or (b) replicate just the `ALooper_prepare/addFd` + pump thread. The queued-MessageBus evidence makes the pump, not the bridge, the highest-probability gate.

---

## 6. Ask Builder — answers

**Q1 — Architecture: Activity-lifecycle driven or a different subsystem?**
A different subsystem. The bridge lifecycle is complete but only *enqueues* work (`ScheduleOnFirstFrame` → MessageBus publish at `0x6a558ae`). A looper/task pump is required to dispatch it, and that pump is never created or run on our host.

**Q2 — Where is the "should we render" decision?**
It is gated by the pump, not by a bridge call. The `ALooper_prepare(1)` + `addFd` + `pthread_cond_broadcast` block at `0x2c02105` (inside `GameActivity_initializeNativeCode`) is the bootstrap; the `ALooper_pollOnce` loop at `0x2ca2d87` is the dispatcher, and it checks state flags at `+0x8/+0x9/+0xa` before dispatch. With no prepared looper, the queued first-frame callback never runs, so the render-thread creation code behind it never executes.

**Q3 — Which option first?**
**Option A**, scoped as above. It is the only option that addresses the observed missing substrate. B (a flag) and C (direct render loop) both depend on the same pump or bypass it destructively; A is the least invasive path to the actual gate.

**Q4 — Render-related callables never tried?**
1. `Java_com_google_androidgamesdk_GameActivity_initializeNativeCode` (`0x2bfdd50`) — contains the ALooper bootstrap (`0x2c02105`) and the networking/task setup around it.
2. The pump loop inside `Java_com_roblox_client_startup_MainGameActivity_nativeEnableVersionBFlagCache` (`0x2c9e4d4`), specifically the `ALooper_pollOnce` dispatcher at `0x2ca2d87`.
3. The `ALooper_*` Android API itself (`prepare`/`forThread`/`addFd`/`pollOnce`), currently no-op stubs.
4. The MessageBus publish target `6a558ae` reached from `ScheduleOnFirstFrame` — it owns the queued callback that should lead to render-thread creation.

---

## 7. Default launcher + ctest

```text
=== 1_25 §7 DEFAULT
$ LD_LIBRARY_PATH=build/android_stubs ./build/src/rbx_launcher \
    --lib recon/tmp/lib/x86_64/libroblox.unpacked.so
default exit=0

=== 1_25 §7 CTEST
1/6 Test #1: extract_recon_selftest ...........   Passed
2/6 Test #2: launcher_smoke_test ..............   Passed
3/6 Test #3: offset_dumper_smoke_test .........   Passed
4/6 Test #4: gles_stub_test ...................   Passed
5/6 Test #5: unpack_relocs_test ...............   Passed
6/6 Test #6: flags_check ......................   Passed

100% tests passed out of 6
```

Only `src/loader/main.cpp` changed (65 insertions, 9 deletions). No 1.8–1.24b code outside that file was touched; no ALooper implementation was added (per §9 of the prompt).

---

## Verifier Section (pending — leave unchecked)

- [ ] Verifier confirmed both thunk prologues and the argument-less signatures
- [ ] Verifier confirmed Step 1 calls execute (ST1-NO-CHANGE)
- [ ] Verifier confirmed `V2InitWithParams` consumes one jobject via `GetObjectClass` and the non-null run (ST2-NO-CHANGE)
- [ ] Verifier confirmed the `obj=0x0` callers are UpdateSurfaceGame + ResumeGame and that non-null params/extra remove them (ST3-FIX-NO-CHANGE)
- [ ] Verifier confirmed 0 EGL hits, 0 `[trace] SIG`, 6 threads, exit 0 in all three runs
- [ ] Verifier confirmed `ALooper_*` is never called and the GameActivity bootstrap is never reached
- [ ] Verifier confirmed default exit 0 and ctest 6/6
- [ ] Verifier verdict: `1.25 DESIGN-DECISION` / `INCOMPLETE`
