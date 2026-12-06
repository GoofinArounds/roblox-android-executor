# Phase 1.26 — Real ALooper + bootstrap + pump (looper gate)

**Status:** COMPLETE. **Classification: `1.26 PUMP-NO-DISPATCH`** (a PASS per the
1.26 stop conditions).
**Outcome:** The real epoll-backed ALooper is implemented and verified end to end.
A looper is prepared before the lifecycle, a wake fd is registered, and a pump
thread runs for 5 s. **50 iterations, 0 events, 0 dispatches.** No EGL, no
`[trace] SIG`, exit 0. The §5.4 diagnostic shows why: libroblox's first-frame
work is *not* delivered through ALooper. `nativeScheduleOnFirstFrame` appends a
refcounted task (`run` = `0x2c7ce04`) to the `singleton(4)` queue at
`*(0x73ded80)`; the only `ALooper_addFd` sites in the binary are the two
GameActivity input pipes and AppHangMonitor. A looper pump therefore cannot drain
the render task.

---

## 1. Provenance

```text
=== 1_26 PROVENANCE
$ git rev-parse HEAD
2ad0c65bec5ae3c2066b304c3948c0f79dd333f9

$ git log --oneline -2
2ad0c65 1.25: SignalGame/ConfigChanged + non-null V2Init/extra tests all NO-CHANGE; escalate to looper/task-pump design decision
e66fac1 1.24b: sentinel 0x5A5A5A5A = stack canary, not libroblox status; populate weak-ref slots 226/227; add SIGNAL tracer

$ sha256sum build/src/rbx_launcher
5ecb1bdde09c2bdfa0afac584c3b2639f127e1f8ca6f207085298e7cf31063be  build/src/rbx_launcher

$ sha256sum recon/tmp/lib/x86_64/libroblox.unpacked.so \
             build/android_stubs/libc.so build/android_stubs/libandroid.so
8711043e42fcd1380d681fecd3719488f9164aaece18b82f78460dc8cdc07a9b  recon/tmp/lib/x86_64/libroblox.unpacked.so
f05136b0151dcc7e74894dbc78aea552d47e0868a5f93d5128afc0287349a7d9  build/android_stubs/libc.so
38cfae0e227cf5da6ee1c3e6014bbbb8a78c7ca21c29a8c8aee159f6e247a0c0  build/android_stubs/libandroid.so
```

`$b = (unsigned long)&Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent - 0x1b121f0`
is unchanged; all offsets below are file/vaddr values from the unpacked `.so`.

---

## 2. STEP 1 — Recon

### 2.1 — fd source for `*(rbx+0x120)`: a plain `pipe()`

```text
=== 1_26 §2.1 FD CREATION (GameActivity_initializeNativeCode + 0x3340)
2c0108b: 48 8d 7c 24 38       lea    0x38(%rsp),%rdi
2c01090: e8 3b 01 ec 03       call   6ac11d0 <pipe@plt>
2c01095: 85 c0                test   %eax,%eax
2c01097: 74 30                je     2c010c9
... (failure path logs strerror) ...
2c010c9: 8b 44 24 38          mov    0x38(%rsp),%eax
2c010cd: 89 83 20 01 00 00    mov    %eax,0x120(%rbx)   ; fd[0] = read end
2c010d3: 8b 44 24 3c          mov    0x3c(%rsp),%eax
2c010d7: 89 83 24 01 00 00    mov    %eax,0x124(%rbx)   ; fd[1] = write end
```

Teardown closes both (`0x2c012ea: mov 0x120(%rbx),%edi; call close`, then
`0x2c012f5` for `+0x124`). So `+0x120` is the **read end of an ordinary
`pipe()`** — not epoll/signalfd/eventfd/socket.

### 2.2 — `GameActivity_initializeNativeCode`: 6-register thunk vs 4-arg descriptor

```text
=== 1_26 §2.2 ENTRY 0x2bfdd50 (preserves SIX argument registers)
2bfdd50: 55                push   %rbp
2bfdd51: 41 57             push   %r15
2bfdd53: 41 56             push   %r14
2bfdd55: 41 55             push   %r13
2bfdd57: 41 54             push   %r12
2bfdd59: 53                push   %rbx
2bfdd5a: 50                push   %rax
2bfdd5b: 4d 89 ce          mov    %r9,%r14
2bfdd5e: 4d 89 c7          mov    %r8,%r15
2bfdd61: 49 89 cc          mov    %rcx,%r12
2bfdd64: 49 89 d5          mov    %rdx,%r13
2bfdd67: 48 89 f3          mov    %rsi,%rbx
2bfdd6a: 48 89 fd          mov    %rdi,%rbp
2bfdd6d: e8 8e ef ff ff    call   2bfcd00
...
2bfdd92: e9 09 00 00 00    jmp    2bfdda0          ; 6-arg tail jump
```

The only matching native-method name/descriptor in `.rodata` is:

```text
=== 1_26 §2.2 DESCRIPTOR (.rodata @ 0x3f8b9e)
0x3f8b9e  initializeNativeCode
0x3f8bb3  (JLcom/google/androidgamesdk/gametextinput/State;)V
```

i.e. **four C arguments** `(JNIEnv*, jobject, jlong, jobject)`. The exported thunk
preserves **six**. The body also has hard preconditions:

```text
=== 1_26 §2.2 BODY PRECONDITIONS
2bfde9b: e8 40 17 ec 03    call   ALooper_forThread@plt
2bfdea0: 48 89 83 58 01 00 00 mov %rax,0x158(%rbx)
2bfdea7: 48 85 c0          test   %rax,%rax
2bfdeaa: 0f 84 87 00 00 00 je     2bfdf37        ; NULL -> failure/error path
...
2bfe1ac: e8 2f 13 ec 03    call   AAssetManager_fromJava@plt
```

So 3-A is **not** safely callable as `(env, activity)`: the argument count is
contradictory (6-preserved thunk vs 4-arg descriptor), it requires
`ALooper_forThread() != NULL` before entry, and it consumes an AssetManager
jobject. **3-A is rejected; 3-B chosen.**

### 2.3 — Pump callback dispatch target: drains the GameActivity pipe

```text
=== 1_26 §2.3 BOOTSTRAP REGISTRATION (0x2c020c9..0x2c0212b)
2c020c9: bf 00 01 00 00       mov    $0x100,%edi
2c020ce: e8 fb 77 ee fe       call   operator new(0x100)      ; buffer -> +0xa8
2c020e1: c7 83 30 01 00 00 01 00 00 00  movl $0x1,0x130(%rbx)   ; refcount
2c020eb: 48 89 9b 38 01 00 00 mov    %rbx,0x138(%rbx)         ; self
2c020f2: 48 8d 05 e7 00 00 00 lea    0x2c021e0(%rip),%rax
2c020f9: 48 89 83 40 01 00 00 mov    %rax,0x140(%rbx)         ; callback
2c02100: bf 01 00 00 00       mov    $0x1,%edi
2c02105: e8 f6 d3 eb 03       call   ALooper_prepare@plt      ; opts=1
2c0210d: 8b b3 20 01 00 00    mov    0x120(%rbx),%esi         ; fd = pipe read end
2c02113: 48 89 c7             mov    %rax,%rdi
2c02116: ba 01 00 00 00       mov    $0x1,%edx                ; ident=1
2c0211b: b9 01 00 00 00       mov    $0x1,%ecx                ; events=INPUT
2c02120: 45 31 c0             xor    %r8d,%r8d                ; callback=NULL
2c02123: 4d 89 f1             mov    %r14,%r9                 ; data=&rbx+0x130
2c02126: e8 15 d5 eb 03       call   ALooper_addFd@plt
```

Pump dispatch:

```text
=== 1_26 §2.3 PUMP (nativeEnableVersionBFlagCache+0x486c)
2ca2d87: e8 d4 c8 e1 03       call   ALooper_pollOnce@plt
2ca2d8c: 85 c0                test   %eax,%eax
2ca2d8e: 78 1c                js     2ca2dac
2ca2d90: 48 8b 75 c8          mov    -0x38(%rbp),%rsi        ; outData
2ca2d94: 48 85 f6             test   %rsi,%rsi
2ca2d97: 74 07                je     2ca2da0
2ca2d99: 48 8b 7b 18          mov    0x18(%rbx),%rdi
2ca2d9d: ff 56 10             call   *0x10(%rsi)             ; *(outData+0x10)
```

`outData` is `&state+0x130`, so `*(outData+0x10)` = `state+0x140` = `0x2c021e0`.
That callback:

```text
=== 1_26 §2.3 CALLBACK 0x2c021e0
2c021f9: 8b bf 20 01 00 00    mov    0x120(%rdi),%edi        ; pipe read fd
2c02209: e8 02 de eb 03       call   read@plt
2c0220e: 48 83 f8 01          cmp    $0x1,%rax
2c02218: 3c 0d                cmp    $0xd,%al                ; '\r' wake byte
2c02226: e8 15 d7 eb 03       call   pthread_mutex_lock@plt  ; +0xc8
2c02238: e8 d6 c7 fe fe       call   <release +0x20 buffer>
2c02247: e8 b4 d6 eb 03       call   pthread_mutex_unlock@plt
```

So the pump dispatches **GameActivity's input/wake pipe**, not MessageBus. A
fabricated state struct for this callback would fault (it dereferences
`state+0x120`, `state+0xc8`, `state+0x20`), which is why 3-B registers a
callback-less fd instead (see §4.1).

### 2.4 — STEP 1 SELF-AUDIT

- [x] I know where `*(rbx+0x120)` is created: **`pipe()`** at `0x2c01090`;
      `+0x120` = read end, `+0x124` = write end (§2.1).
- [x] I know `GameActivity_initializeNativeCode`'s callable signature **and
      confirmed it is NOT `(env, activity)`**: exported thunk preserves six
      registers; matching descriptor is `(J…State;)V` = four C args; body
      requires `ALooper_forThread() != NULL` and an AssetManager (§2.2).
- [x] I know what the pump's callback dispatch does: `*(outData+0x10)` =
      `0x2c021e0`, which drains the GameActivity pipe and clears a buffer
      (§2.3). It does **not** call MessageBus.
- [x] **Approach chosen: 3-B** (custom looper + pipe). 3-A is rejected as
      unverifiable/unsafe (contradictory arity + hard looper/AssetManager
      preconditions).
- [x] Choice documented with the evidence above and in the code comment at
      `src/loader/main.cpp` `drive_app()` / `looper_bootstrap()`.

**Result: GATE-1 PASS (3-B chosen).**

---

## 3. STEP 2 — Real ALooper implementation

### 3.1 — Replacement diff (core)

The old stubs had wrong return types (`int` for `prepare`/`forThread`) and wrong
argument lists (`addFd` 5 args, `pollOnce` 4 args but with `void*` in the wrong
positions). They were **replaced**, not patched.

```diff
-extern "C" int ALooper_prepare(int looperThreads) { ... return 0; }
-extern "C" int ALooper_addFd(void* looper, int fd, int events, void* data, void* fn) { ... }
-extern "C" int ALooper_pollOnce(void* looper, int timeoutMillis, void* data, void* fn) { ... }
-extern "C" void* ALooper_forThread(int threadId) { ... return nullptr; }
+struct ALooperImpl { int epoll_fd; int wake_read_fd, wake_write_fd;
+                     ALooperFdReg fds[64]; int fd_count; pthread_mutex_t mu; };
+thread_local ALooperImpl* tls_looper = nullptr;
+ALooperImpl* g_looper = nullptr;
+
+extern "C" void* ALooper_prepare(int opts);      // epoll_create1 + wake pipe
+extern "C" void  ALooper_acquire(void*);          // NDK returns void
+extern "C" void  ALooper_release(void*);
+extern "C" void* ALooper_forThread(void);         // TLS, global fallback
+extern "C" int   ALooper_addFd(void*, int fd, int ident, int events,
+                               void* callback, void* data); // 6 args
+extern "C" int   ALooper_removeFd(void*, int fd);
+extern "C" int   ALooper_pollOnce(int timeoutMillis, int* outFd,
+                                  int* outEvents, void** outData);
+extern "C" int   ALooper_pollAll(int, int*, int*, void**);
+extern "C" void  ALooper_wake(void*);
```

Semantics implemented: `-1` WAKE, `-2` CALLBACK (callback invoked in-process),
`-3` TIMEOUT, `-4` ERROR, `>=0` registered `ident` for callback-less fds. This
matches the `test %eax,%eax; js` and `call *0x10(outData)` shape at `0x2ca2d87`
and the callback-less registration at `0x2c02126`.

Full diff: `recon/logs/phase_1_26.diff`.

Exported ABI check:

```text
=== 1_26 §3.1 EXPORTED ALooper SYMBOLS
0000000000004620 T ALooper_prepare
0000000000004e70 T ALooper_forThread
0000000000004840 T ALooper_addFd
0000000000004b40 T ALooper_pollOnce
0000000000004d50 T ALooper_pollAll
0000000000004d80 T ALooper_wake
00000000000045e0 T ALooper_acquire
0000000000004600 T ALooper_release
00000000000049f0 T ALooper_removeFd
0000000000004810 T ALooper_loop
```

### 3.2 — STEP 2 SELF-AUDIT (standalone test)

Source: `recon/logs/probe_1_26_step2_selftest.cpp` (the prompt's `/tmp/al_test.cpp`).

Build (note: **do not** use `-L build/android_stubs`, it shadows the real libc):

```bash
g++ -O1 -g -o /tmp/al_test recon/logs/probe_1_26_step2_selftest.cpp \
    "$PWD/build/android_stubs/libandroid.so" \
    -Wl,-rpath,"$PWD/build/android_stubs" -pthread
LD_LIBRARY_PATH=build/android_stubs /tmp/al_test
```

```text
=== 1_26 §3.2 SELFTEST
[stub] libandroid: ALooper_prepare(opts=1) -> 0x3e068020 epoll=3 wake=4/5
[stub] libandroid: ALooper_forThread -> 0x3e068020
[stub] libandroid: ALooper_addFd looper=0x3e068020 fd=6 ident=0x1234 events=0x1 cb=(nil) data=0xdeadbeef -> 1
[stub] libandroid: ALooper_removeFd fd=6 -> 1
[stub] libandroid: ALooper_wake(0x3e068020) called
POLL r=0x1234 fd=6 data=0xdeadbeef ev=0x1
REMOVE rm=1
WAKE-POLL r=0xffffffff (expect -0x1)
RESULT rc=0
selftest exit=0
```

Expected `POLL r=<ident> fd=<pipe> data=0xdeadbeef` and exit 0. **GATE-2 PASS.**
Log: `recon/logs/probe_1_26_step2_selftest.log`.

---

## 4. STEP 3 — Bootstrap (3-B)

### 4.1 — Bootstrap diff

```diff
+void looper_bootstrap(void* handle) {
+    if (!resolve_looper_api(handle)) { ... return; }
+    g_looper = g_looper_api.prepare(1);          // opts=1, matches 0x2c02100
+    int p[2] = {-1, -1};
+    pipe(p);
+    g_looper_read_fd = p[0]; g_looper_write_fd = p[1];
+    fcntl(...FD_CLOEXEC);
+    // ALOOPER_EVENT_INPUT == 1; ident == 1; callback == NULL; data == NULL
+    int add = g_looper_api.add_fd(g_looper, g_looper_read_fd, 1, 1,
+                                  nullptr, nullptr);
+    void* ft = g_looper_api.for_thread();
+    fprintf(stderr, "[driver] 1.26 STEP3-B looper=%p readfd=%d writefd=%d addFd=%d forThread=%p\n", ...);
+}
+
 void drive_app(void* handle, JNIEnv env, bool full_chain) {
+    looper_bootstrap(handle);   // before any lifecycle call
     if (full_chain) { ... }
```

**Documented deviation from the prompt's 3-B snippet:** the prompt registers
libroblox's callback `0x2c021e0` with a fake `WakeHandler`. That callback reads
`fd` from `state+0x120`, locks `state+0xc8` and clears `state+0x20` (§2.3), so a
4-field fake struct would fault immediately. We instead register a
callback-less fd (`data=NULL`), which is safe and still exercises the full
prepare/forThread/addFd/pollOnce path. This deviation is the only way to run
3-B without fabricating a GameActivity state object.

### 4.2 — STEP 3 SELF-AUDIT

```text
=== 1_26 §4.2 BOOTSTRAP (from probe_1_26_step5.log)
[stub] libandroid: ALooper_prepare(opts=1) -> 0x42dcf0 epoll=5 wake=6/7
[stub] libandroid: ALooper_addFd looper=0x42dcf0 fd=8 ident=0x1 events=0x1 cb=(nil) data=(nil) -> 1
[stub] libandroid: ALooper_forThread -> 0x42dcf0
[driver] 1.26 STEP3-B looper=0x42dcf0 readfd=8 writefd=9 addFd=1 forThread=0x42dcf0
```

- [x] `[driver] 1.26 STEP3-B ...` printed
- [x] `ALooper_prepare` called with `opts=1`
- [x] `addFd` returned 1
- [x] No crash
- [x] Default exit still 0 (see §7)

**GATE-3 PASS.** Log: `recon/logs/probe_1_26_step5.log`.

---

## 5. STEP 4 — Pump thread

### 5.1 — Pump diff

```diff
+void* looper_pump_thread(void*) {
+    fprintf(stderr, "[pump] started\n");
+    while (g_pump_running) {
+        int fd = 0, ev = 0; void* data = nullptr;
+        int r = g_looper_api.poll_once(100, &fd, &ev, &data);
+        ++iters;
+        if (r >= 0) {
+            ++events;
+            if (data != nullptr) {
+                // replicates 0x2ca2d9d: call *0x10(outData)
+                auto cb = reinterpret_cast<void (*)(void*)>(((void**)data)[2]);
+                if (cb) { cb(data); ++dispatches; }
+            }
+        }
+    }
+    fprintf(stderr, "[pump] exiting iters=%d events=%d dispatches=%d\n", ...);
+}
...
+    looper_pump_start();
+    for (int i = 0; i < 50; ++i) usleep(100000);   // 5 s
+    looper_pump_stop();
```

### 5.2 — STEP 4 SELF-AUDIT

```text
=== 1_26 §5.2 PUMP (probe_1_26_step5.log)
[pump] started
[driver] 1.26 STEP4 pump spawned=1
[pump] exiting iters=50 events=0 dispatches=0
[driver] 1.26 STEP4 pump joined iters=50 events=0 dispatches=0
```

- [x] `[pump] started` present
- [x] `[pump] exiting ...` present
- [x] Process exits 0
- [x] ctest 6/6 (§7)
- [x] `dispatches = 0` → §5.4 diagnostic (below)

**No libroblox ALooper call occurred during the whole lifecycle.** The only
three `ALooper_*` log lines are our own bootstrap (`prepare`, `addFd`,
`forThread`). Nothing registered an fd with the driver's looper, so there was
nothing to dispatch.

### 5.3 — Why 3-B could not have dispatched (scope note)

3-B creates a *host* looper. Libroblox only registers fds on a looper created by
its own GameActivity bootstrap, which we did not run. The empirical result is
therefore a **negative control**, and the actual conclusion rests on the static
evidence in §5.4: the render work is not routed through ALooper at all.

### 5.4 — MessageBus delivery diagnostic (dispatches = 0)

`nativeScheduleOnFirstFrame` does **not** write to a pipe. It builds a task and
appends it to the `singleton(4)` queue:

```text
=== 1_26 §5.4 SCHEDULEONFIRSTFRAME ENQUEUE (0x2c78deb)
2c78e18: bf 04 00 00 00       mov    $0x4,%edi
2c78e1d: e8 60 e9 46 ff       call   20e7782                 ; singleton(4)
2c78e22: 49 89 c7             mov    %rax,%r15
2c78e3a: bf 30 00 00 00       mov    $0x30,%edi
2c78e3f: e8 2c 14 34 ff       call   operator new(0x30)      ; task object
2c78e44: 48 b9 00 00 00 00 01 00 00 00  movabs $0x100000000,%rcx
2c78e4e: 48 89 08             mov    %rcx,(%rax)             ; refcounts
2c78e51: 48 8d 0d ac 3f 00 00 lea    0x2c7ce04(%rip),%rcx
2c78e58: 48 89 48 08          mov    %rcx,0x8(%rax)          ; run() = 0x2c7ce04
2c78e83: 4c 89 70 28          mov    %r14,0x28(%rax)         ; weak ref (frameTimeNs)
2c78e87: 49 8b 37             mov    (%r15),%rsi             ; queue = *(singleton(4))
2c78e8a: 48 8d 7d c0          lea    -0x40(%rbp),%rdi
2c78e8e: 48 89 c2             mov    %rax,%rdx
2c78e91: e8 18 ca dd 03       call   6a558ae                 ; enqueue
```

`6a558ae` is not a MessageBus-only routine: it is a generic refcounted pointer
store with **2532 call sites** across the binary. It stores the task into the
destination and adjusts refcounts; it does not `write()` to any fd.

The `singleton(4)` accessor returns the global base `0x73ded80`:

```text
=== 1_26 §5.4 SINGLETON ACCESSOR 0x20e7782
20e779e: 83 fb 03          cmp    $0x3,%ebx
20e77a1: 48 8d 0d 40 78 2f 05 lea 0x73defe8(%rip),%rcx
20e77a8: 48 8d 05 d1 75 2f 05 lea 0x73ded80(%rip),%rax
20e77af: 48 0f 44 c1       cmove  %rcx,%rax
```

So the first-frame task sits on `*(0x73ded80)`, a **task-scheduler queue**.

The task's run function resolves a JNI env and a weak global, i.e. it is a
JNI-bound task, not a looper callback:

```text
=== 1_26 §5.4 TASK RUN 0x2c7ce04
2c7ce26: 4c 89 f7          mov    %r14,%rdi
2c7ce29: e8 4c c2 32 ff    call   1fa907a                 ; JNI env scope
2c7ce31: 48 8b 73 28       mov    0x28(%rbx),%rsi         ; weak ref
2c7ce35: 48 8b 07          mov    (%rdi),%rax
2c7ce38: ff 90 c8 00 00 00 call   *0xc8(%rax)             ; NewLocalRef
...
1fa908e: 48 8b 3d cb 0e 79 05 mov 0x7739f60(%rip),%rdi      ; JavaVM*
1fa90a5: ff 50 30          call   *0x30(%rax)             ; GetEnv(vm, &env, 1.6)
```

All `ALooper_addFd` call sites are unrelated to this queue:

```text
=== 1_26 §5.4 ALL ALooper_addFd SITES
0x209b113   AppHangMonitor thread pipe (callback 0x643b330, gettid via syscall 186)
0x2bfe05f   GameActivity pipe #1 (created 0x2bfdebd)
0x2c02126   GameActivity pipe #2 (created 0x2c01090)
```

**Delivery gap identified:** the render/first-frame task is delivered through the
task-scheduler queue `*(0x73ded80)` (run = `0x2c7ce04`), not through ALooper.
Implementing and pumping ALooper cannot drain it. 1.27 must either pump that
scheduler or invoke/capture task `0x2c7ce04` directly.

---

## 6. STEP 5 — Full lifecycle + observation

### 6.1 — Full lifecycle probe

`recon/logs/probe_1_26_step5.log` (EGL breakpoints only; gdb batch completes):

```text
=== 1_26 §6.1 LIFECYCLE
[driver] 1.26 STEP3-B looper=0x42dcf0 readfd=8 writefd=9 addFd=1 forThread=0x42dcf0
[driver] call UpdateSurfaceGame(env=..., surface=0x75000000, params=0x76010008, extra=0x76010000)
[driver] call ResumeGameWithPlatformParams(env=..., surface=0x75000000, params=0x76010008, extra=0x76010000)
[driver] call SignalGameStreamingResolutionReady(fn=0x7ffff1842005)
[driver] return TriggerAppConfigurationChanged
[driver] frame loop complete
[pump] started
[driver] 1.26 STEP4 pump spawned=1
[pump] exiting iters=50 events=0 dispatches=0
[driver] 1.26 STEP4 pump joined iters=50 events=0 dispatches=0

EGL breakpoint hits          = 0
[trace] SIG lines            = 0
[New Thread] notices         = 7   (1.25 baseline: 6 + our pump thread)
=== 1_26 EXITCODE=0 ===
```

### 6.2 — Classification

| Class | Result |
|---|---|
| EGL-FIRED | no (0 hits) |
| RENDER-THREAD | no (only the pump thread was added) |
| NEW-CRASH | no (`[trace] SIG` = 0) |
| STILL-NO-RENDER | **yes** |

**Final: `1.26 PUMP-NO-DISPATCH`** — pump ran (50 iters), 0 dispatches, §5.4
identifies the delivery gap. This matches the prompt's first predicted outcome
and is a PASS per the stop conditions.

Direct run (no gdb) confirms the same: `recon/logs/probe_1_26_direct.log`,
exit 0, 50/0/0.

---

## 7. Default launcher + ctest

```text
=== 1_26 §7 DEFAULT
$ LD_LIBRARY_PATH=build/android_stubs ./build/src/rbx_launcher \
    --lib recon/tmp/lib/x86_64/libroblox.unpacked.so
default exit=0

=== 1_26 §7 CTEST
100% tests passed out of 6
Total Test time (real) =   7.98 sec
```

Only two files changed:

```text
 src/android_stubs/android_stub.cpp | 252 +++++++++++++++++++++++++++++++-----
 src/loader/main.cpp                | 175 ++++++++++++++++++++++++++++++
 2 files changed, 400 insertions(+), 27 deletions(-)
```

No EGL implementation, no `UserDidLogin`, no changes outside
`src/android_stubs/android_stub.cpp` and `src/loader/main.cpp`.

---

## 8. Recommended 1.27 target

The looper gate is closed as **not the render path**. The immediate next
experiment should target the queue identified in §5.4:

1. Capture the task pointer built in `nativeScheduleOnFirstFrame` (it is visible
   between `0x2c78e3f` and `0x2c78e91`) with a gdb watchpoint.
2. Identify the scheduler that owns `*(0x73ded80)` and what wakes it.
3. If no scheduler thread exists, invoke the task's `run` (`0x2c7ce04`) directly
   with a real task object and observe EGL.

The ALooper implementation from this phase is still required (GameActivity and
AppHangMonitor need it if/when `GameActivity_initializeNativeCode` is called),
but it is not the render gate.

---

## Verifier Section (pending — leave unchecked)

- [ ] Verifier confirmed `+0x120` is a plain `pipe()` read end and `+0x124` the write end
- [ ] Verifier confirmed the GameActivity init arity contradiction (6-reg thunk vs 4-arg descriptor) and the `ALooper_forThread`/AssetManager preconditions
- [ ] Verifier confirmed the pump callback `*0x10(outData)` targets `0x2c021e0` (GameActivity pipe drain, not MessageBus)
- [ ] Verifier reran the Step 2 standalone test (exit 0, `POLL r=0x1234 … data=0xdeadbeef`)
- [ ] Verifier reran `probe_1_26_step5.log` (0 EGL, 0 `[trace] SIG`, 7 threads, exit 0, 50/0/0)
- [ ] Verifier confirmed the §5.4 enqueue target `*(0x73ded80)` and task run `0x2c7ce04`
- [ ] Verifier confirmed default exit 0 and ctest 6/6
- [ ] Verifier verdict: `1.26 PUMP-NO-DISPATCH` / `INCOMPLETE`
