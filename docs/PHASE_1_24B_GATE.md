# Phase 1.24b — Evidence correction + safe fixes

**Status:** COMPLETE. **Classification: `RC-SENTINEL-SOURCE`** (with `RC-SLOTS-FIXED` corroboration).
**Summary:** The 1.24 diagnosis was wrong. `0x5A5A5A5A` is **not** a libroblox "surface-invalid" status and **not** a NULL-vtable deref. It is the low 32 bits of **our own stub libc's stack canary** (`__stack_chk_guard = 0x5a5a5a5a5a5a5a5a`), leaked into `%rax` by `void` JNI bridge functions that the driver wrongly casts to `int (*)(...)`. The surface functions execute normally and return; no crash is being masked.

---

## 1. Provenance

```text
=== 1_24b PROVENANCE
$ git rev-parse HEAD
82f6f890c017f137c69f6d63e07cfcf3c674d7c3

$ git log --oneline -3
82f6f89 1.24: UpdateSurfaceApp-first + frame-loop + sentinel traced to JNIEnv.vtable[0x710] returning NULL
c8660ea 1.23: full lifecycle sequence tested, NO-CHANGE - no EGL, no render thread
5b35f89 1.22: UpdateSurfaceGame tested, DEEPER-GATE - no render thread, no EGL

$ sha256sum build/src/rbx_launcher
0b3949f52f8895a073a93e1e75d6b2122c0a3660e82ed0e560ff923593ca4ecb  build/src/rbx_launcher

$ sha256sum recon/tmp/lib/x86_64/libroblox.unpacked.so build/android_stubs/libc.so
8711043e42fcd1380d681fecd3719488f9164aaece18b82f78460dc8cdc07a9b  recon/tmp/lib/x86_64/libroblox.unpacked.so
f05136b0151dcc7e74894dbc78aea552d47e0868a5f93d5128afc0287349a7d9  build/android_stubs/libc.so
```

The culprit constant lives in our own tree:

```text
src/android_stubs/libc_provider_extra.cpp:47:
unsigned long __stack_chk_guard = 0x5a5a5a5a5a5a5a5aUL;
```

---

## 2. Part A — Evidence correction

### 2.1 — The 1.24 "probe logs" did not exist

```text
=== 1_24b §2.1 EXISTENCE
$ ls -la /tmp/probe_1_24_step1.log /tmp/probe_1_24_step2.log
ls: cannot access '/tmp/probe_1_24_step1.log': No such file or directory
ls: cannot access '/tmp/probe_1_24_step2.log': No such file or directory
```

The 1.24 gate pasted driver lines that were never written to those files. Re-run logs are committed as `recon/logs/probe_1_24b_step1.log` (gdb, full run) and `recon/logs/probe_1_24b_step2.log` (direct run, full run).

```text
=== 1_24b §2.1 STEP1 DRIVER (head)
[driver] FAKE-SINGLETON: base=0x7fffeebc0000 obj=0x40e600 vtable=0x40e380 slot2=0x406860
[1.10] driver: path=A (exported Java_* symbols)
[1.10] driver: call nativeAppBridgeSetInitParams(env=0x7ffff79b3768, receiver=0x73000000)
[1.10] driver: return nativeAppBridgeSetInitParams
[1.10] driver: call nativeAppBridgeV2InitWithParams(env=0x7ffff79b3768, receiver=0x73000000)
[1.10] driver: return nativeAppBridgeV2InitWithParams
[1.10] driver: call nativeAppBridgeAppStart(env=0x7ffff79b3768, receiver=0x73000000)
[1.10] driver: return nativeAppBridgeAppStart
[1.10] driver: call nativeAppBridgeV2StartAppWithParams(env=0x7ffff79b3768, receiver=0x73000000)
[1.10] driver: return nativeAppBridgeV2StartAppWithParams
[1.10] driver: call nativeAppBridgeStartLuaAppDM(env=0x7ffff79b3768, receiver=0x73000000)
[1.10] driver: return nativeAppBridgeStartLuaAppDM
[driver] nativeAppBridgeV2UpdateSurfaceAppWithPlatformParams=0x7ffff0fed488
[driver] call UpdateSurfaceApp(env=0x7ffff79b3768, receiver=0x73000000, surface=0x75000000, params=(nil))
[driver] return UpdateSurfaceApp rv=1515870810
[driver] call UpdateSurfaceGame(env=0x7ffff79b3768, receiver=0x73000000, surface=0x75000000, params=(nil), extra=(nil))
[driver] return UpdateSurfaceGame rv=1515870810
[driver] return StartGameWithParam rv=1
[driver] return ResumeGameWithPlatformParams rv=1515870810
[driver] return SendAppEventOnGameLoaded rv=1515870810
[driver] return SendAppEventOnAppReady rv=1515870810
[driver] frame loop complete
=== 1_24b EGL EXITCODE=0 ===
```

```text
=== 1_24b §2.1 STEP2 DRIVER (head)
[driver] FAKE-SINGLETON: base=0x7f7e7ebc4000 obj=0x40e600 vtable=0x40e380 slot2=0x406860
[1.10] driver: path=A (exported Java_* symbols)
[1.10] driver: call nativeAppBridgeSetInitParams(env=0x7f7e879b8768, receiver=0x73000000)
[1.10] driver: return nativeAppBridgeSetInitParams
[1.10] driver: call nativeAppBridgeV2InitWithParams(env=0x7f7e879b8768, receiver=0x73000000)
[1.10] driver: return nativeAppBridgeV2InitWithParams
[1.10] driver: call nativeAppBridgeAppStart(env=0x7f7e879b8768, receiver=0x73000000)
[1.10] driver: return nativeAppBridgeAppStart
[1.10] driver: call nativeAppBridgeV2StartAppWithParams(env=0x7f7e879b8768, receiver=0x73000000)
[1.10] driver: return nativeAppBridgeV2StartAppWithParams
[1.10] driver: call nativeAppBridgeStartLuaAppDM(env=0x7f7e879b8768, receiver=0x73000000)
[1.10] driver: return nativeAppBridgeStartLuaAppDM
[driver] nativeAppBridgeV2UpdateSurfaceAppWithPlatformParams=0x7f7e80ff1488
[driver] call UpdateSurfaceApp(env=0x7f7e879b8768, receiver=0x73000000, surface=0x75000000, params=(nil))
[driver] return UpdateSurfaceApp rv=1515870810
[driver] call UpdateSurfaceGame(env=0x7f7e879b8768, receiver=0x73000000, surface=0x75000000, params=(nil), extra=(nil))
[driver] return UpdateSurfaceGame rv=1515870810
[driver] return StartGameWithParam rv=1
...
[driver] tick 1 frameTimeNs=16666667
...
[driver] tick 10 frameTimeNs=166666670
[driver] frame loop complete
```

**Conclusion §2.1:** `UpdateSurfaceApp` is called **before** `UpdateSurfaceGame`, and the 10-tick loop runs. Both tests genuinely execute. The 1.24 logs were missing because they were never written; the driver lines existed only in the direct run.

### 2.2 — Correct disasm and the true sentinel source

The 1.24 claim that `0x2c7854b` is `mov (%r15),%rax` (a vtable deref) is **false**. Actual bytes:

```text
=== 1_24b §2.2 DISASM (UpdateSurfaceGame, 0x2c78480..0x2c7856d)
 2c78480: 49 8b 06              mov    (%r14),%rax            ; rax = env->functions (JNI table)
 2c78483: 4c 89 f7              mov    %r14,%rdi
 2c78486: 4c 89 fe              mov    %r15,%rsi              ; arg = extra (nullable)
 2c78489: ff 90 10 07 00 00     call   *0x710(%rax)           ; functions[226] = NewWeakGlobalRef
 2c7848f: 49 89 c7              mov    %rax,%r15              ; r15 = weak ref result
 2c78492: 4c 8d a5 48 ff ff ff  lea    -0xb8(%rbp),%r12
 2c78499: 4c 89 e7              mov    %r12,%rdi
 ...
 2c78538: 31 f6                 xor    %esi,%esi
 2c7853a: e8 d8 50 00 00        call   2c7d617
 2c7853f: 48 8d bd 28 ff ff ff  lea    -0xd8(%rbp),%rdi
 2c78546: e8 55 e0 ff ff        call   2c765a0
 2c7854b: 48 8b 05 ae e0 37 04  mov    0x437e0ae(%rip),%rax    ; rax = &__stack_chk_guard (GOT)
 2c78552: 48 8b 00              mov    (%rax),%rax             ; rax = __stack_chk_guard
 2c78555: 48 3b 45 d0           cmp    -0x30(%rbp),%rax        ; canary check
 2c78559: 75 12                 jne    2c7856d <__stack_chk_fail>
 2c7855b: 48 81 c4 c8 00 00 00  add    $0xc8,%rsp
 2c78562: 5b                    pop    %rbx
 ...
 2c7856c: c3                    ret                            ; rax == __stack_chk_guard
```

The relocation is unambiguous:

```text
=== 1_24b §2.2 RELOC
0000000006ff6600  025200000006 R_X86_64_GLOB_DAT  __stack_chk_guard@LIBC + 0
```

Runtime proof at the actual `ret` (probe `recon/logs/probe_1_24b_canary.gdb`):

```text
=== 1_24b CANARY SLOT226 tid=1 rax(functions)=0x7fffae2e1888 slot226(fn)=0x7ffff0b8a128 rdi(env)=0x7ffff79b3768 rsi(arg)=0x0
=== 1_24b CANARY GUARD-VALUE tid=1 rax=0x5a5a5a5a5a5a5a5a eax=0x5a5a5a5a (=1515870810)
=== 1_24b CANARY AT-RET tid=1 rax=0x5a5a5a5a5a5a5a5a eax=0x5a5a5a5a (=1515870810) r15(weakref)=0x73000000
```

`eax` at `ret` **is** `1515870810` = `0x5a5a5a5a`. (`r15` at `ret` is the caller's restored value `0x73000000`; the `NewWeakGlobalRef` result was moved into the temporary struct at `0x2c784ab` before the epilogue.) There is no `mov $0x5a5a5a5a,%eax`:

```text
=== 1_24b §2.2 GREP
$ objdump -d ... --start-address=0x2c783d9 --stop-address=0x2c78589 | grep -E 'ret|mov.*\$0x5a|mov.*%eax'
 2c784b0: 41 8b 44 24 30        mov    0x30(%r12),%eax
 2c784b5: 89 45 b0              mov    %eax,-0x50(%rbp)
 2c7856c: c3                    ret
```

Sibling functions confirm the pattern. `UpdateSurfaceApp` and `ResumeGame` leave the canary in `%rax`; `StartGameWithParam` is the only one that explicitly sets `%eax` (to `%ebx`) before `ret`, which is why it alone returned `1`:

```text
=== 1_24b §2.2 SIBLING EPILOGUES
UpdateSurfaceApp (0x242d5d3):
 242d5d3: mov (%r12),%rax          ; canary
 242d5d7: cmp -0x30(%rbp),%rax
 ...      ret                       ; rax == canary
ResumeGameWithPlatformParams (0x2c7839b):
 2c7839b: mov GOT(%rip),%rax       ; &__stack_chk_guard
 2c783a2: mov (%rax),%rax          ; __stack_chk_guard
 2c783a5: cmp -0x30(%rbp),%rax
 ...      ret                       ; rax == canary
StartGameWithParam (0x2c77b5c):
 2c77b4c: mov GOT(%rip),%rax
 2c77b53: mov (%rax),%rax
 2c77b56: cmp -0x30(%rbp),%rax
 2c77b5c: mov %ebx,%eax            ; real int return value
 ...      ret
```

**Conclusion §2.2:** `0x5A5A5A5A` is our stack canary, not a libroblox status code. The affected functions are `void`; the driver's `int (*)(...)` cast reads the leaked canary. The 1.24 Step-3 "NULL deref" was a gdb artifact: at `0x2c7854b`, the script ran `x/gx $r15` while `r15` was the (then-NULL) weak-ref result, and gdb printed "Cannot access memory at address 0x0" — a **debugger command** failing, not an inferior fault. There is no `mov (%r15),%rax` in the function.

### 2.3 — What our signal handler actually does

```text
=== 1_24b §2.3 SIGNAL HANDLER (src/loader/main.cpp)
void signal_handler(int sig) {
    const char* sig_name = "UNKNOWN";
    switch (sig) {
        case SIGABRT: sig_name = "SIGABRT"; break;
        case SIGSEGV: sig_name = "SIGSEGV"; break;
        case SIGILL:  sig_name = "SIGILL";  break;
        case SIGBUS:  sig_name = "SIGBUS";  break;
    }
    fprintf(stderr, "\n[signal] %s caught\n", sig_name);
    void* buffer[64];
    int nptrs = backtrace(buffer, 64);
    char** strings = backtrace_symbols(buffer, nptrs);
    ... // dladdr frames with module+offset
    free(strings);
    // Do NOT re-raise; we want the original exit status (134 for SIGABRT) ...
    signal(sig, SIG_DFL);
    raise(sig);
}
```

It **does not** return to the faulting instruction, does not `siglongjmp`, and does not silently continue: it logs, resets the disposition to `SIG_DFL`, and re-raises, so the process dies with the signal. It therefore cannot manufacture a sentinel return value. (This handler is installed with `SA_RESETHAND` for SIGABRT/SIGSEGV/SIGILL/SIGBUS.)

**Conclusion §2.3:** our 1.8b handler is not the source of `0x5A5A5A5A`. It never ran during the 1.24b run (no `[signal]` lines).

---

## 3. Part B — Safe fixes

### 3.1 — Slots 226/227 populated (`src/jni_shim/jni_shim.cpp`)

```diff
@@ enum NativeSlot
     kGetStringRegion = 220,
     kGetStringUTFRegion = 221,
+    // Phase 1.24b: UpdateSurfaceGame calls slot 0x710 (226) directly, which is
+    // NewWeakGlobalRef in the JNI 1.6 table. It was falling through to
+    // host_native_Unimplemented and returning NULL.
+    kNewWeakGlobalRef = 226,
+    kDeleteWeakGlobalRef = 227,
     kExceptionCheck = 228,

@@ host_native_NewLocalRef
+static std::atomic<uintptr_t> g_weak_ref_counter{0x76000010};
+
+jweak host_native_NewWeakGlobalRef(JNIEnv, jobject obj) {
+    uintptr_t token = g_weak_ref_counter.fetch_add(1);
+    fprintf(stderr, "[stub] jni: NewWeakGlobalRef obj=0x%lx -> token=0x%lx\n",
+            (unsigned long)(uintptr_t)obj, (unsigned long)token);
+    return reinterpret_cast<jweak>(token);
+}
+
+void host_native_DeleteWeakGlobalRef(JNIEnv, jweak ref) {
+    fprintf(stderr, "[stub] jni: DeleteWeakGlobalRef ref=0x%lx (no-op)\n",
+            (unsigned long)(uintptr_t)ref);
+}

@@ slot population
     g_host_native.slots[kNewLocalRef] =
         reinterpret_cast<JNIGenericFn>(&host_native_NewLocalRef);
+    g_host_native.slots[kNewWeakGlobalRef] =
+        reinterpret_cast<JNIGenericFn>(&host_native_NewWeakGlobalRef);
+    g_host_native.slots[kDeleteWeakGlobalRef] =
+        reinterpret_cast<JNIGenericFn>(&host_native_DeleteWeakGlobalRef);
```

`static_assert(offsetof(JNINativeInterface_, slots[228]) == 0x720, ...)` already guarantees slot 226 sits at `0x710`, matching `call *0x710(%rax)`.

### 3.2 — SIGSEGV tracer (`src/loader/main.cpp`)

```diff
+struct sigaction g_prev_segv;
+struct sigaction g_prev_abrt;
+struct sigaction g_prev_bus;
+
+void trace_signal(int sig, siginfo_t* info, void* ctx) {
+    void* bt[16];
+    int n = backtrace(bt, 16);
+    fprintf(stderr, "[trace] SIG%d addr=%p\n", sig, info != nullptr ? info->si_addr : nullptr);
+    for (int i = 0; i < n; ++i) {
+        Dl_info dl;
+        if (dladdr(bt[i], &dl) && dl.dli_fname != nullptr) {
+            uintptr_t offset = (uintptr_t)bt[i] - (uintptr_t)dl.dli_fbase;
+            fprintf(stderr, "[trace]   frame %2d: %s+%#lx\n", i, dl.dli_fname,
+                    (unsigned long)offset);
+        }
+    }
+    // Chain to the previous handler (the existing 1.8b one, or default).
+    const struct sigaction* prev =
+        (sig == SIGSEGV) ? &g_prev_segv :
+        (sig == SIGABRT) ? &g_prev_abrt : &g_prev_bus;
+    if ((prev->sa_flags & SA_SIGINFO) != 0 && prev->sa_sigaction != nullptr) {
+        prev->sa_sigaction(sig, info, ctx);
+    } else if (prev->sa_handler == SIG_DFL || prev->sa_handler == SIG_IGN ||
+               prev->sa_handler == nullptr) {
+        signal(sig, prev->sa_handler == nullptr ? SIG_DFL : prev->sa_handler);
+        raise(sig);
+    } else {
+        prev->sa_handler(sig);
+    }
+}
+
+void install_signal_tracer() {
+    struct sigaction sa = {};
+    sa.sa_sigaction = trace_signal;
+    sa.sa_flags = SA_SIGINFO | SA_RESTART;
+    sigemptyset(&sa.sa_mask);
+    sigaction(SIGSEGV, &sa, &g_prev_segv);
+    sigaction(SIGABRT, &sa, &g_prev_abrt);
+    sigaction(SIGBUS,  &sa, &g_prev_bus);
+}

@@ main()
     install_signal_handlers();
+    // Install the tracer AFTER the 1.8b handler so it becomes the active
+    // outermost handler and chains into it. Installing it first would let
+    // install_signal_handlers overwrite it, so no trace would ever be emitted.
+    install_signal_tracer();
```

**Deviation from the prompt, stated explicitly:** the prompt said "call `install_signal_tracer()` before the existing 1.8b handler installation." That order would make `install_signal_handlers()` overwrite the tracer, so `trace_signal` would never run — contradicting the stated intent ("log the fault before our handler runs"). I install the 1.8b handler first, then the tracer, so the tracer is the active handler and chains into the 1.8b handler. The chaining contract is preserved exactly.

---

## 4. Part C — Re-run

Direct run (current build):

```text
=== 1_24b §4 RUN
$ LD_LIBRARY_PATH=build/android_stubs RBX_FAKE_SINGLETON=1 \
    ./build/src/rbx_launcher --lib recon/tmp/lib/x86_64/libroblox.unpacked.so --drive-app
exit=0
```

NewWeakGlobalRef is now exercised (slot 226 populated):

```text
=== 1_24b §4 WEAKREFS
[stub] jni: NewWeakGlobalRef obj=0x73000000 -> token=0x76000010
[stub] jni: NewWeakGlobalRef obj=0x0        -> token=0x76000011
[stub] jni: NewWeakGlobalRef obj=0x73000000 -> token=0x76000012
[stub] jni: NewWeakGlobalRef obj=0x0        -> token=0x76000013
[stub] jni: NewWeakGlobalRef obj=0xfe502b   -> token=0x76000014
[stub] jni: NewWeakGlobalRef obj=0x1fca056  -> token=0x76000015
[stub] jni: NewWeakGlobalRef obj=0x2faf081  -> token=0x76000016
[stub] jni: NewWeakGlobalRef obj=0x3f940ac  -> token=0x76000017
[stub] jni: NewWeakGlobalRef obj=0x4f790d7  -> token=0x76000018
[stub] jni: NewWeakGlobalRef obj=0x5f5e102  -> token=0x76000019
[stub] jni: NewWeakGlobalRef obj=0x6f4312d  -> token=0x7600001a
[stub] jni: NewWeakGlobalRef obj=0x7f28158  -> token=0x7600001b
[stub] jni: NewWeakGlobalRef obj=0x8f0d183  -> token=0x7600001c
[stub] jni: NewWeakGlobalRef obj=0x9ef21ae  -> token=0x7600001d
```

Masked-crash tracer:

```text
=== 1_24b §4 TRACE
$ grep -c '\[trace\]' recon/logs/probe_1_24b_step2.log
0
$ grep -c 'libEGL'    recon/logs/probe_1_24b_step2.log
0
```

No `[trace] SIG` lines → since 1.17 there were **no** masked crashes on this path. No `[stub] libEGL` lines and 0 EGL breakpoint hits (EGL-only gdb probe) → no EGL call is attempted. The gdb run still shows 6 threads (Main, EventIngest TimerThread, worker/telemetry/audio/widgets), **no render thread**:

```text
=== 1_24b §4 THREADS
$ grep -c 'New Thread' recon/logs/probe_1_24b_egl.log
6
```

Surface-function returns are unchanged (`void` cast to `int` still reads the canary):

```text
=== 1_24b §4 RETURNS
[driver] return UpdateSurfaceApp rv=1515870810
[driver] return UpdateSurfaceGame rv=1515870810
[driver] return StartGameWithParam rv=1
[driver] return ResumeGameWithPlatformParams rv=1515870810
[driver] return SendAppEventOnGameLoaded rv=1515870810
[driver] return SendAppEventOnAppReady rv=1515870810
[driver] tick 1 ... tick 10
[driver] frame loop complete
```

---

## 5. Re-classification

| Class | Verdict | Evidence |
|---|---|---|
| **RC-SENTINEL-SOURCE** | ✅ **PRIMARY** | §2.2: `0x2c7854b` loads `__stack_chk_guard`; `eax = 0x5a5a5a5a` at `ret`; constant defined at `libc_provider_extra.cpp:47` |
| **RC-SLOTS-FIXED** | ✅ corroborating | §4: 14 `NewWeakGlobalRef` calls, non-NULL tokens; no `[trace] SIG`; surface "sentinel" persists because it is the canary |
| RC-MASKED-CRASH | ❌ refuted | 0 `[trace] SIG` lines |
| RC-SIGNAL-HANDLER | ❌ refuted | §2.3 handler never ran; it re-raises, cannot fabricate a return |
| RC-NO-CHANGE | ❌ refuted | slots now populated and exercised |

**Classification: `RC-SENTINEL-SOURCE`.**

The `0x5A5A5A5A` "sentinel" is our own stack canary. The five surface functions are `void`; the driver's `int` cast is what surfaces the canary. `StartGameWithParam` returned `1` because it is the only one that sets `%eax` (`mov %ebx,%eax`) before `ret`.

---

## 6. Ask Builder

**Q1 — Is the "sentinel" a dead end?** Given §2.2, `0x5A5A5A5A` carries no libroblox meaning. Should 1.25 (a) change the driver signature casts for the five `void` functions to `void (*)(...)` so the canary is no longer read, and (b) treat the real open problem as "render thread / EGL never starts after a successful bridge sequence"? Or does Builder want the driver to keep the `int` cast and instead suppress the misleading log?

**Q2 — Where does render init actually gate?** With `UpdateSurfaceApp`, `UpdateSurfaceGame`, `StartGameWithParam`, `ResumeGame`, `GameLoaded`, `AppReady` and 10 Choreographer frames all completing without EGL, what is the next candidate gate to probe in 1.25 — the `GameActivity`/`ANativeWindow` surface-format path (`ANativeWindow_getFormat`/`setBuffersGeometry`), `nativeScheduleOnFirstFrame` internals, or a `UserDidLogin`/`UserDidLogout`-style event that precedes GL?

---

## 7. Default launcher + ctest

```text
=== 1_24b §7 DEFAULT
$ LD_LIBRARY_PATH=build/android_stubs ./build/src/rbx_launcher \
    --lib recon/tmp/lib/x86_64/libroblox.unpacked.so
default exit=0

=== 1_24b §7 CTEST
1/6 Test #1: extract_recon_selftest ...........   Passed
2/6 Test #2: launcher_smoke_test ..............   Passed
3/6 Test #3: offset_dumper_smoke_test .........   Passed
4/6 Test #4: gles_stub_test ...................   Passed
5/6 Test #5: unpack_relocs_test ...............   Passed
6/6 Test #6: flags_check ......................   Passed

100% tests passed out of 6
```

Only `src/jni_shim/jni_shim.cpp` and `src/loader/main.cpp` changed (78 insertions, 0 deletions). No 1.8–1.24 code outside those two files was touched.

---

## Verifier Section (pending — leave unchecked)

- [ ] Verifier confirmed `0x2c7854b` is `mov 0x437e0ae(%rip),%rax` (canary load), not `mov (%r15),%rax`
- [ ] Verifier confirmed `__stack_chk_guard = 0x5a5a5a5a5a5a5a5a` at `src/android_stubs/libc_provider_extra.cpp:47`
- [ ] Verifier confirmed canary at `ret`: `eax = 0x5a5a5a5a` (`probe_1_24b_canary.log`)
- [ ] Verifier confirmed slots 226/227 populated and `NewWeakGlobalRef` returns non-NULL tokens
- [ ] Verifier confirmed tracer installed after 1.8b handler and chains (or accepted the deviation explained in §3.2)
- [ ] Verifier confirmed 0 `[trace] SIG` lines and 0 `libEGL` lines
- [ ] Verifier confirmed default launcher exit 0 and ctest 6/6
- [ ] Verifier verdict: `RC-SENTINEL-SOURCE` / `INCOMPLETE`
