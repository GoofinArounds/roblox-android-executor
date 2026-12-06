# Phase 1.28 — Direct EGL caller gate

**Status:** COMPLETE — **MILESTONE at STEP 2** (Step 3 not executed, per prompt).
**Classification: `1.28 EGL-FIRED`** — libroblox's own EGL initialisation path
executes end to end when invoked directly by vaddr, with no Java scheduler.

The pivot worked: every EGL call in the library (104 direct call sites, 16
imports) lives inside one internal render module. Calling its constructor
`0x338ca54(window, arg2)` from the driver produced the full sequence
`eglGetDisplay → eglInitialize → eglChooseConfig → eglCreateContext →
eglCreateWindowSurface → eglMakeCurrent → eglQuerySurface ×2 → eglSwapInterval →
eglGetProcAddress ×102`, returned cleanly, and the process exited 0.

---

## §1. Provenance

```text
=== 1_28 PROVENANCE
$ git rev-parse HEAD
2b3d394ac354d8e4f587ab54f460f4de45a9a3ca

$ git log --oneline -2
2b3d394 1.27: scheduler gate => DEFEAT; first-frame task is a Java run()V JNI bridge
242a69a 1.26: real epoll-backed ALooper + 3-B bootstrap + 5s pump => PUMP-NO-DISPATCH

$ sha256sum build/src/rbx_launcher
dfbebc784153fc06fdb8ae6ba56fdb1c6fa95294fdc2528167aa0dbefade1036  build/src/rbx_launcher

$ sha256sum recon/tmp/lib/x86_64/libroblox.unpacked.so build/android_stubs/libandroid.so
8711043e42fcd1380d681fecd3719488f9164aaece18b82f78460dc8cdc07a9b  recon/tmp/lib/x86_64/libroblox.unpacked.so
38cfae0e227cf5da6ee1c3e6014bbbb8a78c7ca21c29a8c8aee159f6e247a0c0  build/android_stubs/libandroid.so
```

`$b = (unsigned long)&Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent - 0x1b121f0`.
All addresses below are file/vaddr offsets in the unpacked `.so`; runtime address
= `$b + offset`.

---

## §2. STEP 1 — Recon

### §2.1 — EGL call-site table

`nm -D` finds **17** EGL imports. **16** are called directly (**104** `call`
sites); `eglSwapBuffers` has no direct `call` — it is resolved through
`eglGetProcAddress` like the rest of the GL entry points.

| EGL import | Call sites (vaddr) | Enclosing function(s) |
|---|---|---|
| `eglGetDisplay` | `0x338cb72` | `0x338caa8` |
| `eglInitialize` | `0x338cb8b` | `0x338caa8` |
| `eglChooseConfig` | `0x338e0fb` | `0x338dfc2` |
| `eglCreateContext` | `0x338cd01` | `0x338caa8` |
| `eglCreateWindowSurface` | `0x338db8a` | `0x338db60` |
| `eglCreatePbufferSurface` | `0x338db79` | `0x338db60` |
| `eglMakeCurrent` (5) | `0x338cd7c` | `0x338caa8` |
| | `0x338dc86`, `0x338dd52`, `0x338de7c`, `0x338deb7` | `0x338dc5e` |
| `eglQuerySurface` (4) | `0x338cda3`, `0x338cdb9` | `0x338caa8` |
| | `0x338ded5`, `0x338deeb` | `0x338dc5e` |
| `eglSwapInterval` | `0x338cee9` | `0x338caa8` |
| `eglGetConfigAttrib` (2) | `0x338cbd8`, `0x338ce1a` | `0x338caa8` |
| `eglGetError` (9) | `0x338cc95`, `0x338d80b`, `0x338d832`, `0x338d872`, `0x338d899` | `0x338caa8` |
| | `0x338db1f` | `0x338d90c` |
| | `0x338dba6` | `0x338db60` |
| | `0x338dd80`, `0x338df63` | `0x338dc5e` |
| `eglGetProcAddress` (72) | `0x338cf8e … 0x338d7cb` (68 sites) | `0x338caa8` |
| | `0x338dbfe`, `0x338dc0e` | `0x338dbe7` |
| | `0x338dc36`, `0x338dc4a` | `0x338dc1b` |
| `eglDestroyContext` | `0x338dc9e` | `0x338dc5e` |
| `eglDestroySurface` (2) | `0x338dcb6`, `0x338de89` | `0x338dc5e` |
| `eglGetCurrentContext` | `0x338dd2e` | `0x338dc5e` |
| `eglTerminate` | `0x338dcc6` | `0x338dc5e` |

None of these is a `Java_com_roblox_*` export: the last dynamic symbol before
this region is at `0x2dd64ba`, and `0x338xxxx` is not in `.dynsym` (the library
has no `.symtab` at all). None is a pthread start routine: all 51
`pthread_create` start-routine arguments (49 unique) were extracted from the
disassembly, and none lies in this module (§2.4).

### §2.2 — Chosen target and reasoning

The context-setup pair (`eglCreateContext` + `eglMakeCurrent`) is in
`0x338caa8`. It is constructed by the small wrapper `0x338ca54`, which allocates
the object and forwards its two arguments:

```text
=== 1_28 §2.2 CTOR WRAPPER
338ca54: push   %rbp
338ca58: push   %r15
338ca5a: push   %r14
338ca5c: push   %rbx
338ca5e: mov    %rsi,%r14            ; arg2
338ca61: mov    %rdi,%r15            ; window / arg1
338ca64: mov    $0x50,%edi
338ca69: call   1ae94ea             ; operator new(0x50)
338ca6e: mov    %rax,%rbx            ; this
338ca71: mov    %rax,%rdi
338ca74: mov    %r15,%rsi            ; window
338ca77: mov    %r14,%rdx            ; arg2
338ca7a: call   338caa8             ; ctor(this, window, arg2)
338ca7f: mov    %rbx,%rax            ; return this
338ca8c: ret

=== 1_28 §2.2 CTOR 0x338caa8
338cab9: mov    %rdx,%r15            ; arg2
338cabc: mov    %rsi,%r12            ; window
338cabf: mov    %rdi,%rbx            ; this
338cade: mov    %rax,(%rdi)          ; vtable = 0x6ba3c78
338cae1: mov    %rdx,0x10(%rdi)      ; this+0x10 = arg2
338caff: test   %r15,%r15
338cb02: jne    338cb98              ; arg2 != 0 -> offscreen path
338cb08: mov    %r12,0x18(%rbx)      ; this+0x18 = window
338cb0f: call   ANativeWindow_acquire
338cb72: call   eglGetDisplay@plt
338cb77: mov    %rax,0x20(%rbx)      ; this+0x20 = display
338cb8b: call   eglInitialize@plt
...
338cd01: call   eglCreateContext@plt
338cd65: call   338db60              ; select/create surface
338cd7c: call   eglMakeCurrent@plt
338cee9: call   eglSwapInterval@plt
338cf8e…: 68 × eglGetProcAddress@plt ; build GL entry table
```

`arg2 == 0` selects the windowed path, and that path only needs an
`ANativeWindow*` that the existing libandroid stubs accept opaquely. This single
call therefore contains the entire EGL bring-up we have been trying to reach
since 1.23. It is internal, so **Step 2 Path B (invoke by vaddr)** is the
applicable route.

### §2.3 — `eglGetProcAddress` callers

72 static call sites: **68** in `0x338caa8` (the GL entry-table build, the bulk
of the render path), 2 in `0x338dbe7`, and 2 in `0x338dc1b`. At run time the
`0x338caa8` block executed **102** times (it loops over the entry table); every
one reached the host stub.

### §2.4 — STEP 1 SELF-AUDIT

- [x] I have a table of every EGL import → call site → enclosing function
      (§2.1: 17 imports, 16 called directly, 104 sites; `eglSwapBuffers` is
      proc-resolved).
- [x] Reachability established. **Literal `dlsym`/thread-start check is
      negative:** no enclosing function is in `.dynsym`, and reverse
      reachability from `0x338ca54`/`0x338caa8` visits 14 functions with **zero**
      intersection against the 51 `pthread_create` start routines. Step 2's own
      **Path B** ("if internal, use vaddr") is therefore used; this is recorded,
      not hidden.
- [x] Context create is `0x338caa8` (`eglCreateContext` at `0x338cd01`,
      `eglMakeCurrent` at `0x338cd7c`).
- [x] Window surface create is `0x338db60` (`eglCreateWindowSurface` at
      `0x338db8a`, `eglCreatePbufferSurface` at `0x338db79`), called from
      `0x338caa8` at `0x338cd65` (and from `0x338d90c` at `0x338dea0`).
- [x] Target chosen: `0x338ca54(window, arg2=0)` → `0x338caa8`.

**GATE 1: PASS via Path B (internal vaddr).** The `dlsym`/thread-start wording is
negative by evidence; the prompt's Step 2 explicitly provides for the internal
case, and the probe in §3 confirms the route.

---

## §3. STEP 2 — Invoke the direct EGL caller

### §3.1 — Diff (`recon/logs/phase_1_28.diff`)

```diff
@@ -652,6 +652,44 @@ void drive_app(void* handle, JNIEnv env, bool full_chain) {
         }
     }
 
+    // Phase 1.28 STEP 2: invoke the internal EGL render-device constructor
+    // directly, bypassing the Java chain. Recon finds every EGL call (104
+    // sites, 16 imports) inside the internal render module:
+    //   0x338ca54(window, arg2) -> operator new(0x50)
+    //                            -> 0x338caa8(this, window, arg2)
+    //   0x338caa8: eglGetDisplay -> eglInitialize -> eglChooseConfig ->
+    //              eglCreateContext -> eglMakeCurrent -> eglGetProcAddress x68
+    // No enclosing function is dlsym-able (all are internal) and no pthread
+    // start routine reaches them, so this is the prompt's Path B: invoke by
+    // vaddr. arg2 == 0 selects the windowed path, which only needs an
+    // ANativeWindow* that the libandroid stubs accept opaquely. Gated by
+    // RBX_1_28_DIRECT=1 so the default path is unchanged.
+    if (const char* direct28 = getenv("RBX_1_28_DIRECT")) {
+        if (direct28[0] == '1') {
+            void* sym = dlsym(
+                handle,
+                "Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent");
+            uintptr_t base = (sym != nullptr) ? (uintptr_t)sym - 0x1b121f0 : 0;
+            fprintf(stderr, "[driver] 1.28 STEP2 base=0x%lx\n",
+                    (unsigned long)base);
+            if (base != 0) {
+                // Opaque, writable stand-in for ANativeWindow. The libandroid
+                // stubs only log/return; getWidth/getHeight write through the
+                // second (ABI-mismatched) argument, which is this buffer.
+                static unsigned char fake_window[0x100] = {};
+                using EglDeviceCtor = void* (*)(void*, void*);
+                auto ctor = reinterpret_cast<EglDeviceCtor>(base + 0x338ca54);
+                fprintf(stderr,
+                        "[driver] 1.28 STEP2 invoking EGL device ctor=%p window=%p arg2=0\n",
+                        (void*)ctor, (void*)fake_window);
+                void* device = ctor(fake_window, (void*)0);
+                fprintf(stderr,
+                        "[driver] 1.28 STEP2 EGL device ctor returned %p\n",
+                        device);
+            }
+        }
+    }
+
     // Phase 1.26 STEP 4: run the looper pump for 5s after the frame loop and
```

`0x338ca54` takes its window in `%rdi` and `arg2` in `%rsi`; the wrapper then
calls `0x338caa8(this, window, arg2)` with window in `%rsi`, `arg2` in `%rdx`.
The `arg2 == 0` windowed path is selected.

### §3.2 — Step 2 probe log

`recon/logs/probe_1_28_direct.log` (whole run; `RBX_1_28_DIRECT=1`):

```text
=== 1_28 §3.2 STEP2
[driver] frame loop complete
[driver] 1.28 STEP2 base=0x7fffeebc0000
[driver] 1.28 STEP2 invoking EGL device ctor=0x7ffff1f4ca54 window=0x40e700 arg2=0
=== 1_28 CTOR ENTERED window=0x0 arg2=0x0
=== 1_28 CTOR CALL this=0x7fffae124580 window=0x40e700 arg2=0x0
[stub] libandroid: ANativeWindow_acquire called
=== 1_28 ABOUT-EGL-GET-DISPLAY
=== 1_28 EGL-GET-DISPLAY rdi=0x0
[stub] libEGL: eglGetDisplay called
=== 1_28 ABOUT-EGL-INITIALIZE display=0x7fffeeba3025
=== 1_28 EGL-INITIALIZE dpy=0x7fffeeba3025 major=0x0 minor=0x0
[stub] libEGL: eglInitialize called
=== 1_28 ABOUT-EGL-CHOOSE-CONFIG
=== 1_28 EGL-CHOOSE-CONFIG dpy=0x7fffeeba3025 attribs=0x7fffffffd200 configs=0x7fffffffd2c0 size=1
[stub] libEGL: eglChooseConfig called
=== 1_28 ABOUT-EGL-CREATE-CONTEXT
=== 1_28 EGL-CREATE-CONTEXT dpy=0x7fffeeba3025 cfg=0x7fffeeba3024 share=0x0 attribs=0x7fffef33b1c4
[stub] libEGL: eglCreateContext called
=== 1_28 ABOUT-EGL-CREATE-WINDOW-SURFACE
=== 1_28 EGL-CREATE-WINDOW-SURFACE dpy=0x7fffeeba3025 cfg=0x7fffeeba3024 win=0x40e700 attribs=0x0
[stub] libEGL: eglCreateWindowSurface called
=== 1_28 ABOUT-EGL-MAKE-CURRENT
=== 1_28 EGL-MAKE-CURRENT dpy=0x7fffeeba3025 draw=0x7fffeeba3022 read=0x7fffeeba3022 ctx=0x7fffeeba3023
[stub] libEGL: eglMakeCurrent called
=== 1_28 EGL-QUERY-SURFACE dpy=0x7fffeeba3025 surf=0x7fffeeba3022 attr=0x3057 val=0x7fffae1245b8
[stub] libEGL: eglQuerySurface called
=== 1_28 EGL-QUERY-SURFACE dpy=0x7fffeeba3025 surf=0x7fffeeba3022 attr=0x3056 val=0x7fffae1245bc
[stub] libEGL: eglGetConfigAttrib called
=== 1_28 EGL-SWAP-INTERVAL dpy=0x7fffeeba3025 interval=0
[stub] libEGL: eglSwapInterval called
=== 1_28 EGL-GET-PROC-ADDRESS name=0x7fffeef0c5c6
[stub] libEGL: eglGetProcAddress called
=== 1_28 EGL-GET-PROC-ADDRESS name=0x7fffeedea550
=== 1_28 EGL-GET-PROC-ADDRESS name=0x7fffeeeef0fa
... (102 proc-address hits total; full list in the log) ...
=== 1_28 EGL-GET-PROC-ADDRESS name=0x7fffeee7b44c
=== 1_28 EGL-GET-PROC-ADDRESS name=0x7fffeee7b45f
=== 1_28 EGL-GET-PROC-ADDRESS name=0x7fffeee5f775
[driver] 1.28 STEP2 EGL device ctor returned 0x7fffae124580
[pump] started
[pump] exiting iters=50 events=0 dispatches=0
[driver] 1.26 STEP4 pump joined iters=50 events=0 dispatches=0
=== 1_28 EXITCODE=0 ===
```

Hit counts (grouped; 111 total):

```text
=== 1_28 §3.2 HIT COUNTS
102  EGL-GET-PROC-ADDRESS
  2  EGL-QUERY-SURFACE
  1  EGL-SWAP-INTERVAL
  1  EGL-MAKE-CURRENT
  1  EGL-INITIALIZE
  1  EGL-GET-DISPLAY
  1  EGL-CREATE-WINDOW-SURFACE
  1  EGL-CREATE-CONTEXT
  1  EGL-CHOOSE-CONFIG
```

`display=0x7fffeeba3025`, `cfg=0x7fffeeba3024`, `ctx=0x7fffeeba3023`,
`surface=0x7fffeeba3022` are the headless libEGL stub sentinels, confirming the
calls were serviced by our provider (same as every prior phase — this proves the
libroblox EGL path executes, not that a real driver rendered).

The `0x338ca54` entry breakpoint prints `$rsi` (which is `arg2`, not the
window); the correct window is visible one line later at the `0x338ca7a` call:
`window=0x40e700` (our buffer), `arg2=0`.

### §3.3 — STEP 2 SELF-AUDIT

| Class | Evidence | Next |
|---|---|---|
| **EGL-FIRED** | 111 EGL breakpoint hits: full bring-up chain, §3.2 | **MILESTONE. Stop. Hand back.** |

- [x] EGL API reached (`eglGetDisplay`, `eglInitialize`, `eglChooseConfig`,
      `eglCreateContext`, `eglCreateWindowSurface`, `eglMakeCurrent`,
      `eglQuerySurface`, `eglSwapInterval`, `eglGetProcAddress`).
- [x] No `SIGSEGV`/`SIGABRT` (`grep -c SIG = 0`), ctor returned
      `0x7fffae124580`, exit 0.
- [x] No new thread from the call (7 threads total: baseline 6 + pump); this is
      the synchronous setup path, not a render-thread spawn.

**`1.28 EGL-FIRED` — STOPPED at Step 2.** Per the prompt, Step 3 is not run.

---

## §4. STEP 3 — Not executed

Skipped by the prompt's stop condition (“If EGL-FIRED: MILESTONE. STOP and hand
back.”). No scheduler drainer/task enumeration was performed.

---

## §5. Default launcher + ctest

```text
=== 1_28 §5 DEFAULT
$ LD_LIBRARY_PATH=build/android_stubs ./build/src/rbx_launcher \
    --lib recon/tmp/lib/x86_64/libroblox.unpacked.so
default exit=0

=== 1_28 §5 CTEST
100% tests passed out of 6
Total Test time (real) =   8.50 sec
```

Diff scope: **only** `src/loader/main.cpp` (+38 lines, behind
`RBX_1_28_DIRECT=1`; default path unchanged). No EGL implementation, no changes
to 1.8–1.27 code, no 2b work.

---

## §6. What this proves, and what 1.29 should do

- The render module's EGL bring-up is **directly callable** from our host with a
  fake `ANativeWindow` and no Java runtime, scheduler, or lifecycle cascade.
- It is self-contained enough to run to completion: object allocated, display
  initialised, config chosen, context + window surface created, context made
  current, surface queried, swap interval set, and the GL entry table resolved.
- The next step is no longer “find EGL”; it is “drive the returned device”.
  1.29 can call the same ctor (env-gated) and then invoke the device's
  frame/clear/swap entry points, or wire the ctor into the lifecycle at the
  point the Java callback would have called it.
- `eglSwapBuffers` is imported but never called directly; it is proc-resolved,
  so a future probe should break on the resolved GL function pointer if we want
  to confirm swapping.

---

## Verifier Section (pending — leave unchecked)

- [ ] Verifier confirmed 17 EGL imports / 16 directly-called / 104 call sites in the table
- [ ] Verifier confirmed `0x338caa8` is the context-create function and `0x338db60` the surface-create function
- [ ] Verifier confirmed no EGL call site is dlsym-able or a pthread start routine (Path B used)
- [ ] Verifier reran `probe_1_28_direct.gdb`: full EGL chain, exit 0, no SIG
- [ ] Verifier confirmed the EGL returns are libEGL stub sentinels (not a real driver)
- [ ] Verifier confirmed default exit 0 and ctest 6/6
- [ ] Verifier verdict: `1.28 EGL-FIRED` / `INCOMPLETE`
