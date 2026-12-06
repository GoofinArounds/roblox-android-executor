# Phase 1.27 — Scheduler gate

**Status:** COMPLETE (STOPPED at GATE-4).
**Classification: `1.27 DEFEAT`** — the first-frame task is a **JNI control-flow
wrapper** (`<obj>.run()V`), not a render entry. EGL is not reachable through it.

---

## Critical correction to the 1.26 audit (read first)

The 1.27 prompt was written against three 1.26 audit claims that **recon
falsifies**:

| 1.26 claim | 1.27 evidence |
|---|---|
| `1fa907a` "returns the scheduler context" | It is a **JNIEnv scope helper**: `GetEnv`/`AttachCurrentThread` on `JavaVM*` at `0x7739f60`, rdi is an out-struct `{JNIEnv*, bool attached}` (§2.1). |
| `0x6a558ae` "enqueues, gated on two flags" | It is a **refcounted intrusive-list push** (`shared_ptr`-style assign) into `(*(singleton(4)))+8`. **Both** its fast path and fallback path insert the task; the flags only select which implementation runs (§2.3). |
| `0x2c7ce04` "vtable-dispatch wrapper; EGL deeper in the chain" | It is a **JNI bridge**: `NewLocalRef → GetObjectClass → GetMethodID("run","()V") → CallVoidMethodV`. No C++ vtable, no GL, no EGL (§2.1b, §5). |

The 1.27 prompt's prediction ("flip flags → pump drains → EGL fires") therefore
cannot hold: the flags do not gate enqueueing, and the task calls Java, not EGL.
The tests below were still run in the prompt's order, as controls.

---

## §1. Provenance

```text
=== 1_27 PROVENANCE
$ git rev-parse HEAD
242a69a770b49811ee898f532ceacceff0e59707

$ git log --oneline -2
242a69a 1.26: real epoll-backed ALooper + 3-B bootstrap + 5s pump => PUMP-NO-DISPATCH
2ad0c65 1.25: SignalGame/ConfigChanged + non-null V2Init/extra tests all NO-CHANGE; escalate to looper/task-pump design decision

$ sha256sum build/src/rbx_launcher
4aaa8de8bab5a0bf7fec07a896a69516b6ba794345fe80b052996ea83b1a2df2  build/src/rbx_launcher

$ sha256sum recon/tmp/lib/x86_64/libroblox.unpacked.so build/android_stubs/libandroid.so
8711043e42fcd1380d681fecd3719488f9164aaece18b82f78460dc8cdc07a9b  recon/tmp/lib/x86_64/libroblox.unpacked.so
38cfae0e227cf5da6ee1c3e6014bbbb8a78c7ca21c29a8c8aee159f6e247a0c0  build/android_stubs/libandroid.so
```

`$b = (unsigned long)&Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent - 0x1b121f0`.
All addresses below are file/vaddr offsets in the unpacked `.so`; runtime address
= `$b + offset`.

---

## §2. STEP 1 — Recon

### §2.1 — `1fa907a` is a JNIEnv scope, not a scheduler context

```text
=== 1_27 §2.1 1fa907a
1fa907a: push   %rbp
1fa9083: movq   $0x0,(%rdi)            ; scope.env = NULL
1fa908a: movb   $0x0,0x8(%rdi)         ; scope.attached = false
1fa908e: mov    0x5790ecb(%rip),%rdi   # 7739f60 <...>  ; JavaVM*
1fa9095: test   %rdi,%rdi
1fa9098: je     1fa90e4                ; no VM -> zero scope, return
1fa909a: mov    (%rdi),%rax            ; vm->functions
1fa909d: mov    %rbx,%rsi              ; &env
1fa90a0: mov    $0x10006,%edx          ; JNI_VERSION_1_6
1fa90a5: call   *0x30(%rax)            ; GetEnv(vm,&env,1.6)
1fa90a8: cmp    $0xfffffffe,%eax       ; JNI_EDETACHED?
1fa90ab: jne    1fa90cf
1fa90ad: lea    ...,%rdi ; 1fa90b4: call 2c6ffe0
1fa90be: call   1af4104                 ; attach current thread -> env
1fa90c3: mov    %rax,(%rbx)            ; scope.env = env
1fa90cb: movb   $0x1,0x8(%rbx)         ; scope.attached = true
1fa90cf: lea    0x237df4,%rsi
1fa90d9: add    $0x8,%rsp ; ... ; jmp 1fa9e02  ; scope tail: ExceptionCheck (slot 0x720 = 228)
```

The scope destructor is `1faa4e4` (called at `0x2c7ce8f`). So:

- **What slot does it read?** `JavaVM*` at `0x7739f60` (`.bss`).
- **Fallback if null?** Returns `{NULL,false}`; the caller then dereferences NULL.
- **Who writes `0x7739f60`?** The library's own `JNI_OnLoad` stores its `vm`
  argument there. Our loader calls `JNI_OnLoad` with the host JavaVM, so the slot
  is non-null at runtime: **`0x40f2c0`** in the §4.2 probe.
- **How to make it non-null?** Already done by the existing `JNI_OnLoad` call;
  §4.1 additionally installs `hostJavaVM()` if the slot were ever null.

There is **no scheduler context to construct**. This is why the prompt's
ASK-VERIFIER condition (needs `shared_ptr` construction) does **not** apply to
Step 3: the direct test bypasses `0x6a558ae` entirely.

### §2.1b — `0x2c7ce04` is a Java `run()V` bridge

```text
=== 1_27 §2.1b RUN WRAPPER
2c7ce29: call   1fa907a                ; acquire JNIEnv scope
2c7ce2e: mov    (%r14),%rdi            ; env
2c7ce31: mov    0x28(%rbx),%rsi        ; task+0x28 = weak global
2c7ce35: mov    (%rdi),%rax            ; env->functions
2c7ce38: call   *0xc8(%rax)            ; slot 25 = NewLocalRef
2c7ce46: mov    -0x30(%rbp),%rdi ; 2c7ce4a: mov (%rdi),%rax
2c7ce4d: mov    %rbx,%rsi
2c7ce50: call   *0xf8(%rax)            ; slot 31 = GetObjectClass
2c7ce5d: lea    0x3db1ba,%rdx          # "run"
2c7ce64: lea    0x29c2ba,%rcx          # "()V"
2c7ce6b: mov    %rax,%rsi
2c7ce6e: call   *0x108(%r8)            ; slot 33 = GetMethodID(clazz,"run","()V")
2c7ce86: call   1fc2582                ; varargs CallVoidMethod -> slot 0x1f0 (62) = CallVoidMethodV
2c7ce8f: call   1faa4e4                ; destroy JNIEnv scope
```

String check:

```text
0x3db1ba b'run'
0x29c2ba b'()V'
```

So the "task" is a Java `Runnable.run()` invocation. Nothing here touches a GL
context, a surface, or EGL.

### §2.2 — The two "gating flags"

**Flag 1 `0x7739e88`** (`.bss`, zero-init) — 4000 code references, dominated by
`cmpb $0` reads. It has exactly **five** writers, all `movb $1` inside the
compiler's inlined **function-local-static guard** pattern (set guard, then check
the companion `atexit`-registered byte at `0x70ac718`):

```text
=== 1_27 §2.2 FLAG1 WRITERS
1ffa573  movb $0x1,0x573f90e(%rip)   # 7739e88   ; nativeInitClientSettings+0x678
         1ffa57a: cmpb $0,0x70ac718   ; atexit-registered guard
3f5a6ec  movb $0x1,...               # 7739e88   ; same guard pattern
3f5a8cf  movb $0x1,...               # 7739e88
3f70312  movb $0x1,...               # 7739e88
3f7043e  movb $0x1,...               # 7739e88
```

**Flag 2 `0x70aceb8`** (file-backed RW, zero-init) — **exactly one reference in
the whole text**, a read:

```text
=== 1_27 §2.2 FLAG2 (only reference)
6a558e0: cmpb $0x0,0x6575d1(%rip)    # 70aceb8
```

There are **zero writers** to flag 2 anywhere in `.text`. It is permanently 0
unless written through a computed base (none found).

Runtime values at the direct-run call (no forcing, §4.2 run):

```text
=== 1_27 §2.2 RUNTIME FLAG VALUES
=== 1_27 FLAGS at run: 0x7739e88=0 0x70aceb8=0
```

Both flags are 0 in the host lifecycle. They are static-init guards, not enqueue
switches.

### §2.3 — What `0x6a558ae` does past the gates

`0x6a558ae` is a refcounted **intrusive-list push** with two implementations
selected by the flags; **both insert the task**:

```text
=== 1_27 §2.3 0x6a558ae (shared_ptr-style assign / list push)
6a558ae: ... r14=rdx(task) r15=rsi(src=list owner) rbx=rdi(out)
6a558d7: cmpb $0,0x7739e88 ; je 6a5595d     ; flag1 -> fallback
6a558e0: cmpb $0,0x70aceb8 ; je 6a5595d     ; flag2 -> fallback
; fast path
6a558e9: andq $0x7,0x18(%r14)               ; clear task flag bits
6a55903: mov 0x8(%r15),%r13                 ; old = src->head
6a5590f: lock incl (%r14)                   ; task.refcount++
6a55917: mov %r14,0x8(%r15)                 ; src->head = task
6a55925: (if old) old->0x18 |= task ; task->0x10 = old ; release(old)
6a5594a: mov %r14,(%rbx)                    ; *out = task
6a55956: call 1aeddc6                       ; JNI env cleanup (not a wake)
; fallback
6a5595d: call 1fba41e(src,task)             ; 1fba41e == same list push
6a55968: mov %r14,(%rbx)
```

`1fba41e` repeats the identical insert (`andq $7,0x18(task)`, swap `src+0x8`,
link `task+0x10`/`old+0x18`). Consequences:

- **Appends to the queue at `0x73ded80`?** It pushes onto the intrusive list
  rooted at `(*(0x73ded80))+8` (singleton index 4).
- **cond_signal?** No. The only extra call is `1aeddc6`, a JNI-env detach helper
  (`cmpb $0,0x8(%rdi)` → atomic state → `2c0acd0`), not a condition variable.
- **Writes a pipe fd?** No `write`/pipe call anywhere in the function.

So flipping the flags cannot change *whether* the task is stored; it only changes
*which* copy of the insert code executes.

### §2.4 — STEP 1 SELF-AUDIT

- [x] I know where `1fa907a`'s return value comes from and how to make it
      non-null: `JavaVM*` at `0x7739f60` → `GetEnv`/`AttachCurrentThread`; set by
      `JNI_OnLoad`; runtime value `0x40f2c0` (§2.1, §4.2).
- [x] I know who writes the two gating flags and under what condition: flag 1 has
      five `movb $1` writes in inlined static-init guard sequences; flag 2 has
      **no writers** and is permanently 0; both read 0 at run time (§2.2).
- [x] I have pasted the enqueue path past the gates: both paths are intrusive-list
      pushes; no condvar, no pipe write (§2.3).
- [x] I have traced what `*0xc8`, `*0xf8`, `*0x108` target: JNIEnv slots 25/31/33
      (NewLocalRef / GetObjectClass / GetMethodID), not a C++ vtable; the method
      is `run()V` (§2.1b, §5).
- [x] My plan for Step 2 is grounded: run the prompt's flag-flip control, knowing
      the flags select list-insert implementations, then use the direct-run test
      as the decisive experiment (§3, §4).

**GATE 1: PASS** (with the corrections recorded above).

---

## §3. STEP 2 — Flip the gating flags (Path A control)

### §3.1 — Diff

```diff
+    if (const char* flags = getenv("RBX_1_27_FLAGS")) {
+        if (flags[0] == '1') {
+            void* sym = dlsym(handle, "Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent");
+            uintptr_t base = (sym != nullptr) ? (uintptr_t)sym - 0x1b121f0 : 0;
+            if (base != 0) {
+                *(volatile unsigned char*)(base + 0x7739e88) = 1;
+                *(volatile unsigned char*)(base + 0x70aceb8) = 1;
+                fprintf(stderr, "[driver] 1.27 STEP2 forced flags: ...\n");
+            }
+        }
+    }
```

Gated by `RBX_1_27_FLAGS=1`, so the default path is unchanged.

### §3.2 — Step 2 probe log

`recon/logs/probe_1_27_step2.log` (`probe_1_26_step5.gdb` + `RBX_1_27_FLAGS=1`):

```text
=== 1_27 §3.2 STEP2
[driver] 1.26 STEP3-B looper=0x42dcf0 readfd=8 writefd=9 addFd=1 forThread=0x42dcf0
[driver] 1.27 STEP2 forced flags: 0x7739e88=1 0x70aceb8=1
[driver] frame loop complete
[pump] started
[driver] 1.26 STEP4 pump spawned=1
[pump] exiting iters=50 events=0 dispatches=0
[driver] 1.26 STEP4 pump joined iters=50 events=0 dispatches=0

EGL breakpoint hits = 0
[trace] SIG         = 0
[New Thread]        = 16   (transient burst; all exited)
=== 1_26 EXITCODE=0 ===
```

A second probe (`probe_1_27_step2b.log`) installed breakpoints inside the task
wrapper while the flags were forced:

```text
=== 1_27 §3.2b RUN-WRAPPER HITS WITH FLAGS FORCED
run-wrapper entries = 0
EGL hits            = 0
[New Thread]        = 16
=== 1_27 EXITCODE=0 ===
```

So forcing the flags produced a transient thread burst (static-init guard
side effect) but **never executed the task**.

### §3.3 — STEP 2 SELF-AUDIT

- [x] Both flags forced to 1 (log line present).
- [x] Pump ran (`iters=50`).
- [x] `dispatches = 0` (and zero task-wrapper entries).

`dispatches = 0` → proceed to STEP 3, as the prompt directs.

---

## §4. STEP 3 — Direct task invocation (Path B)

### §4.1 — Diff

```diff
+    if (const char* direct = getenv("RBX_1_27_DIRECT")) {
+        if (direct[0] == '1') {
+            ... base = dlsym(anchor) - 0x1b121f0;
+            void** vm_slot = (void**)(base + 0x7739f60);
+            if (*vm_slot == nullptr) *vm_slot = ls::JniState::hostJavaVM();
+            jweak tok = env->functions->slots[226](env, ls::shim_shared_object());
+            struct FakeTask { uint64_t header; void* run; uint64_t z10, flags18,
+                              refcount20, payload28; } task = {};
+            task.header = 0x00000000100000000ULL;
+            task.run = (void*)(base + 0x2c7ce04);
+            task.refcount20 = 1;
+            task.payload28 = (uint64_t)(uintptr_t)tok;
+            ((void(*)(void*))task.run)(&task);
+        }
+    }
```

### §4.2 — Step 3 probe log

`recon/logs/probe_1_27_step3.log`:

```text
=== 1_27 §4.2 STEP3
[driver] 1.27 STEP3 base=0x7fffeebc0000
[driver] 1.27 STEP3 JavaVM slot @0x7739f60 = 0x40f2c0
[driver] 1.27 STEP3 weak token=0x7600001e
[driver] 1.27 STEP3 built fake task=0x7fffffffd440 run=0x7ffff183ce04 payload=0x7600001e
[driver] 1.27 STEP3 calling run directly
=== 1_27 RUN ENTERED task=0x7fffffffd440
=== 1_27 JNI +0xc8 (NewLocalRef) table=0x7fffae2e1888 target=0x7ffff0b8a240
=== 1_27 JNI +0xf8 (GetObjectClass) table=0x7fffae2e1888 target=0x7ffff0b788da
=== 1_27 JNI +0x108 (GetMethodID) table=0x7fffae2e1888 target=0x7ffff0b6e8ae
=== 1_27 CALLVOID callsite env=0x7ffff79b3768 obj=0x7600001e mid=0x71000680
[driver] 1.27 STEP3 run returned
[pump] exiting iters=50 events=0 dispatches=0

EGL hits      = 0
[trace] SIG   = 0
[New Thread]  = 7   (baseline 6 + pump)
=== 1_27 EXITCODE=0 ===
```

Supplementary run (`probe_1_27_step3b.log`) prints the flags **at** the call:

```text
=== 1_27 FLAGS at run: 0x7739e88=0 0x70aceb8=0
```

`mid=0x71000680` is a shim member token, proving the call reached the host JNI
shim. The task executed and returned cleanly.

### §4.3 — STEP 3 SELF-AUDIT

- [x] Task struct constructed (log line present).
- [x] Scheduler context: **not needed and not used**. `1fa907a` is a JNIEnv
      scope (JavaVM slot `0x40f2c0`), and the direct call bypasses `0x6a558ae`.
      No `shared_ptr` construction was guessed.
- [x] `run` executed (`RUN ENTERED` … `run returned`), no crash.
- [x] **run completed but no EGL** → go to STEP 4.

> **ASK-VERIFIER clause, resolved without blocking:** the clause triggers only if
> context setup needs `shared_ptr` construction. Recon proved there is no context
> object; the only `shared_ptr`-like code (`0x6a558ae`) is the list push, which
> Step 3 does not need. No guess was made.

---

## §5. STEP 4 — Follow the dispatch chain

### §5.1 — Runtime trace

From §4.2:

```text
=== 1_27 §5.1 CHAIN
+0xc8  (env slot 25) NewLocalRef     target 0x7ffff0b8a240
+0xf8  (env slot 31) GetObjectClass  target 0x7ffff0b788da
+0x108 (env slot 33) GetMethodID     target 0x7ffff0b6e8ae
1fc2582 -> call *0x1f0(%rax)         env slot 62 = CallVoidMethodV
```

### §5.2 — Targets resolved

Subtracting `$b = 0x7fffeebc0000`:

```text
=== 1_27 §5.2 TARGETS
+0xc8  -> .so+0x1fca240  libroblox JNI proxy wrapper (NewLocalRef trampoline)
+0xf8  -> .so+0x1fb88da  libroblox JNI proxy wrapper (GetObjectClass trampoline)
+0x108 -> .so+0x1fae8ae  libroblox JNI proxy wrapper (GetMethodID trampoline)
```

Each target is a libroblox **JNIEnv proxy stub** (stack frame + `GetEnv` setup,
then tail into the real table). None is a renderer, GL entry, or EGL path. The
final call is `CallVoidMethodV` on Java method `run()V` (`1fc2582`, `0x1fc25f9:
call *0x1f0(%rax)`).

### §5.3 — STEP 4 SELF-AUDIT

- [x] Actual targets for `0xc8`, `0xf8`, `0x108` captured.
- [x] Targets resolved: JNI proxy wrappers + `CallVoidMethodV`.
- [x] None leads toward EGL.

**GATE-4-FAILED — task is not render.** STOP (per prompt).

---

## §6. STEP 5 — Final classification

All four steps are exhausted; the task is a control-flow wrapper:

| Test | Result |
|---|---|
| Step 2 flags forced | 0 dispatches, 0 wrapper entries, 0 EGL |
| Step 3 direct run | wrapper ran, JNI `run()V`, returned, 0 EGL |
| Step 4 chain | JNIEnv slots 25/31/33/62, all non-render |
| EGL | never fired |

**Final: `1.27 DEFEAT` — the first-frame task is a Java `run()V` bridge; EGL is
elsewhere in the scheduler tree.**

### What this rules out / what 1.28 should target

Ruled out as render paths: ALooper (1.26), the `0x6a558ae` list push, its two
guard flags, and the first-frame task `0x2c7ce04` (Java-only).

1.28 should find the **consumer** of the list rooted at `(*(0x73ded80))+8` and
determine whether *any* native task in that scheduler calls into a GL/EGL
boundary. The first-frame task is a dead end for render; it must be re-pointed to
Java behaviour we cannot execute with the current JNI stand-in.

---

## §7. Default launcher + ctest

```text
=== 1_27 §7 DEFAULT
$ LD_LIBRARY_PATH=build/android_stubs ./build/src/rbx_launcher \
    --lib recon/tmp/lib/x86_64/libroblox.unpacked.so
default exit=0

=== 1_27 §7 CTEST
100% tests passed out of 6
Total Test time (real) =   7.79 sec
```

Diff scope: **only** `src/loader/main.cpp` (+85 lines, env-gated; default path
unchanged). `recon/logs/phase_1_27.diff`. No EGL implementation, no changes to
1.8–1.26 code.

---

## Verifier Section (pending — leave unchecked)

- [ ] Verifier confirmed `1fa907a` = JNIEnv scope (JavaVM `0x7739f60`), not scheduler context
- [ ] Verifier confirmed `0x6a558ae` is a list push and **both** paths insert (flags are not enqueue gates)
- [ ] Verifier confirmed flag 1 writers are static-init guards and flag 2 has no writers
- [ ] Verifier reran Step 2 (`probe_1_27_step2.log`): 0 dispatches, 0 EGL, exit 0
- [ ] Verifier reran Step 2b: 0 task-wrapper entries with flags forced
- [ ] Verifier reran Step 3 (`probe_1_27_step3.log`): run executes, JNI slots fire, 0 EGL, exit 0
- [ ] Verifier confirmed Step 4 targets are JNI proxy wrappers / CallVoidMethodV
- [ ] Verifier confirmed default exit 0 and ctest 6/6
- [ ] Verifier verdict: `1.27 DEFEAT` / `INCOMPLETE`
