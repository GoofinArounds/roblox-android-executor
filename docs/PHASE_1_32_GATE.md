# Phase 1.32 — non-null `StartAppWithParams` → callback chain (decision gate)

**Status:** COMPLETE (diagnostic + one opt-in, default-preserving source hook).

**Verdict: `1.32 GATE-UNREACHABLE`.**

`nativeAppBridgeV2StartAppWithParams` was called with a **non-null** params
object and it executed all the way to its epilogue — but the callback chain
(`0x23d0e78` → slot `0x7265650` → `0x5190ce9` → factory `0x23d2874`) never
fired. The 1.31 hypothesis is now falsified: the install path is **not** on the
`StartAppWithParams` call tree at all. It lives in a virtual method
(`0x23d09d0`) of a task object whose constructor (`0x215aa8e`) is never called
anywhere in the entire `--drive-app` lifecycle. With the install subtree never
constructed, there is no native entry we can drive that reaches it without
synthesising engine state (which 1.30 ruled infeasible).

Per the 1.32 decision table this is **`GATE-UNREACHABLE`** → **declare 1.x
complete and pivot to 2b**. No 1.33 is warranted for scene render.

---

## §1. Provenance

```text
=== 1_32 PROVENANCE
$ git rev-parse HEAD
d86fdec035baddd43cbed1a339fd9fda4411a3a0

$ git log --oneline -1
d86fdec 1.31: trace 0x51905dd 3 levels => TRIGGER-DEEP-CHAIN; correct 1.30 factory edge

# before the 1.32 rebuild (matches the 1.31 gate)
$ sha256sum build/src/rbx_launcher
5700becb3ef2b5e61a61f2646789be6bd90f0558159981c2693324f9717dfb96  build/src/rbx_launcher

# after the 1.32 rebuild (this phase's binary)
$ sha256sum build/src/rbx_launcher
de20259a46eb12cd106adff29ed9cf9e805c3f8d02955637f277eddc6bafecc1  build/src/rbx_launcher

$ sha256sum recon/tmp/lib/x86_64/libroblox.unpacked.so build/android_stubs/libEGL.so
8711043e42fcd1380d681fecd3719488f9164aaece18b82f78460dc8cdc07a9b  recon/tmp/lib/x86_64/libroblox.unpacked.so
ab3675604bef15d0227028f57682142603b85ca7311a110ff2e64f9e03ede7a7  build/android_stubs/libEGL.so
```

`$b = (unsigned long)&Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent - 0x1b121f0`.
All addresses are file/vaddr offsets; runtime address = `$b + offset`.
Function boundaries are from `.eh_frame` FDEs.

---

## §2. STEP 1 — what `StartAppWithParams` expects as `arg1`

### §2.1 — Full entry disassembly (`0x23ce6be`, size 523)

```text
00000000023ce6be <Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2StartAppWithParams@@LIBROBLOX>:
 23ce6be:	55                   	push   %rbp
 23ce6bf:	48 89 e5             	mov    %rsp,%rbp
 23ce6c2:	41 57                	push   %r15
 23ce6c4:	41 56                	push   %r14
 23ce6c6:	41 55                	push   %r13
 23ce6c8:	41 54                	push   %r12
 23ce6ca:	53                   	push   %rbx
 23ce6cb:	48 81 ec b8 00 00 00 	sub    $0xb8,%rsp
 23ce6d2:	49 89 d6             	mov    %rdx,%r14        <-- arg1 (3rd C arg) saved
 23ce6d5:	48 89 fb             	mov    %rdi,%rbx        <-- JNIEnv
 23ce6d8:	48 8b 05 21 7f c2 04 	mov    0x4c27f21(%rip),%rax        # 6ff6600
 23ce6df:	48 8b 00             	mov    (%rax),%rax
 23ce6e2:	48 89 45 d0          	mov    %rax,-0x30(%rbp)
 23ce6e6:	48 8b 3d cb 32 c3 04 	mov    0x4c332cb(%rip),%rdi        # 70019b8
 23ce6ed:	40 80 ff 06          	cmp    $0x6,%dil
 23ce6f1:	0f 92 c0             	setb   %al
 23ce6f4:	f7 c7 00 fc 00 00    	test   $0xfc00,%edi
 23ce6fa:	0f 94 c1             	sete   %cl
 23ce6fd:	08 c1                	or     %al,%cl
 23ce6ff:	75 45                	jne    23ce746
 23ce701:	48 8b 35 b8 32 c3 04 	mov    0x4c332b8(%rip),%rsi        # 70019c0
 23ce708:	48 c7 85 58 ff ff ff 	movq   $0x0,-0xa8(%rbp)
 23ce70f:	00 00 00 00
 23ce713:	48 8d 45 90          	lea    -0x70(%rbp),%rax
 23ce717:	48 89 85 60 ff ff ff 	mov    %rax,-0xa0(%rbp)
 23ce71e:	0f 10 85 58 ff ff ff 	movups -0xa8(%rbp),%xmm0
 23ce725:	0f 11 04 24          	movups %xmm0,(%rsp)
 23ce729:	48 8d 0d a9 13 0a fe 	lea    -0x1f5ec57(%rip),%rcx        # 46fad9
 23ce730:	41 b8 2f 00 00 00    	mov    $0x2f,%r8d
 23ce736:	ba 04 00 00 00       	mov    $0x4,%edx
 23ce73b:	41 b9 01 00 00 00    	mov    $0x1,%r9d
 23ce741:	e8 bf fa bf ff       	call   1fce205
 23ce746:	48 8b 03             	mov    (%rbx),%rax        <-- JNIEnv->functions
 23ce749:	48 89 df             	mov    %rbx,%rdi
 23ce74c:	4c 89 f6             	mov    %r14,%rsi        <-- arg1
 23ce74f:	ff 90 f8 00 00 00    	call   *0xf8(%rax)      <-- GetObjectClass(env, arg1)
 23ce755:	49 89 c7             	mov    %rax,%r15
 23ce758:	48 8d 0d 1c 99 ee fd 	lea    -0x21166e4(%rip),%rcx        # 2b807b
 23ce75f:	4c 8d 05 1c 31 e9 fd 	lea    -0x216cee4(%rip),%r8        # 261882
 23ce766:	48 89 df             	mov    %rbx,%rdi
 23ce769:	48 89 c6             	mov    %rax,%rsi
 23ce76c:	4c 89 f2             	mov    %r14,%rdx
 23ce76f:	e8 4b be ce ff       	call   20ba5bf
 23ce774:	48 8d 15 af 4a f2 fd 	lea    -0x20db551(%rip),%rdx        # 2f322a
 23ce77b:	48 89 df             	mov    %rbx,%rdi
 23ce77e:	48 89 c6             	mov    %rax,%rsi
 23ce781:	e8 43 01 00 00       	call   23ce8c9        <-- ANativeWindow_fromSurface helper
 23ce786:	4c 8b 2d f3 31 d2 04 	mov    0x4d231f3(%rip),%r13        # 70f1980
 23ce78d:	48 8d 0d 2a 8a e5 fd 	lea    -0x21a75d6(%rip),%rcx        # 2271be
 23ce794:	4c 8d 05 6a 74 f0 fd 	lea    -0x20f8b96(%rip),%r8        # 2d5c05
 23ce79b:	48 89 df             	mov    %rbx,%rdi
 23ce79e:	4c 89 fe             	mov    %r15,%rsi
 23ce7a1:	4c 89 f2             	mov    %r14,%rdx
 23ce7a4:	e8 16 be ce ff       	call   20ba5bf
 23ce7a9:	49 89 c4             	mov    %rax,%r12
 23ce7ac:	48 8d 0d 30 56 e7 fd 	lea    -0x218a9d0(%rip),%rcx        # 243de3
 23ce7b3:	4c 8d 05 7a 74 f0 fd 	lea    -0x20f8b86(%rip),%r8        # 2d5c34
 23ce7ba:	48 89 df             	mov    %rbx,%rdi
 23ce7bd:	4c 89 fe             	mov    %r15,%rsi
 23ce7c0:	4c 89 f2             	mov    %r14,%rdx
 23ce7c3:	e8 f7 bd ce ff       	call   20ba5bf
 23ce7c8:	48 8b 0b             	mov    (%rbx),%rcx
 23ce7cb:	48 89 df             	mov    %rbx,%rdi
 23ce7ce:	48 89 c6             	mov    %rax,%rsi
 23ce7d1:	ff 91 10 07 00 00    	call   *0x710(%rcx)
 23ce7d7:	49 89 c6             	mov    %rax,%r14
 23ce7da:	4c 8d bd 58 ff ff ff 	lea    -0xa8(%rbp),%r15
 23ce7e1:	4c 89 ff             	mov    %r15,%rdi
 23ce7e4:	48 89 de             	mov    %rbx,%rsi
 23ce7e7:	4c 89 e2             	mov    %r12,%rdx
 23ce7ea:	e8 1b 02 00 00       	call   23cea0a
 23ce7ef:	4d 89 2f             	mov    %r13,(%r15)
 23ce7f2:	4d 89 77 20          	mov    %r14,0x20(%r15)
 23ce7f6:	41 8b 47 30          	mov    0x30(%r15),%eax
 23ce7fa:	89 45 c0             	mov    %eax,-0x40(%rbp)
 23ce7fd:	49 8b 47 20          	mov    0x20(%r15),%rax
 23ce801:	48 89 45 b0          	mov    %rax,-0x50(%rbp)
 23ce805:	49 8b 47 28          	mov    0x28(%r15),%rax
 23ce809:	48 89 45 b8          	mov    %rax,-0x48(%rbp)
 23ce80d:	41 0f 10 47 10       	movups 0x10(%r15),%xmm0
 23ce812:	0f 29 45 a0          	movaps %xmm0,-0x60(%rbp)
 23ce816:	49 8b 07             	mov    (%r15),%rax
 23ce819:	48 89 45 90          	mov    %rax,-0x70(%rbp)
 23ce81d:	49 8b 47 08          	mov    0x8(%r15),%rax
 23ce821:	48 89 45 98          	mov    %rax,-0x68(%rbp)
 23ce825:	bf 38 00 00 00       	mov    $0x38,%edi
 23ce82a:	be 08 00 00 00       	mov    $0x8,%esi
 23ce82f:	e8 6d 96 73 ff       	call   1b07ea1
 23ce834:	0f 28 45 90          	movaps -0x70(%rbp),%xmm0
 23ce838:	0f 28 4d a0          	movaps -0x60(%rbp),%xmm1
 23ce83c:	0f 28 55 b0          	movaps -0x50(%rbp),%xmm2
 23ce840:	0f 11 00             	movups %xmm0,(%rax)
 23ce843:	0f 11 48 10          	movups %xmm1,0x10(%rax)
 23ce847:	0f 11 50 20          	movups %xmm2,0x20(%rax)
 23ce84b:	48 8b 4d c0          	mov    -0x40(%rbp),%rcx
 23ce84f:	48 89 48 30          	mov    %rcx,0x30(%rax)
 23ce853:	48 8d bd 38 ff ff ff 	lea    -0xc8(%rbp),%rdi
 23ce85a:	48 89 07             	mov    %rax,(%rdi)
 23ce85d:	48 c7 47 08 38 00 00 	movq   $0x38,0x8(%rdi)
 23ce864:	00
 23ce865:	48 c7 47 10 08 00 00 	movq   $0x8,0x10(%rdi)
 23ce86c:	00
 23ce86d:	48 8d 05 ac a5 77 04 	lea    0x477a5ac(%rip),%rax        # 6b48e20
 23ce874:	48 89 47 18          	mov    %rax,0x18(%rdi)
 23ce878:	31 f6                	xor    %esi,%esi
 23ce87a:	e8 98 ed 8a 00       	call   2c7d617
 23ce87f:	48 8d bd 38 ff ff ff 	lea    -0xc8(%rbp),%rdi
 23ce886:	e8 15 7d 8a 00       	call   2c765a0
 23ce88b:	48 8b 05 6e 7d c2 04 	mov    0x4c27d6e(%rip),%rax        # 6ff6600
 23ce892:	48 8b 00             	mov    (%rax),%rax
 23ce895:	48 3b 45 d0          	cmp    -0x30(%rbp),%rax
 23ce899:	75 12                	jne    23ce8ad
 23ce89b:	48 81 c4 b8 00 00 00 	add    $0xb8,%rsp
 23ce8a2:	5b                   	pop    %rbx
 23ce8a3:	41 5c                	pop    %r12
 23ce8a5:	41 5d                	pop    %r13
 23ce8a7:	41 5e                	pop    %r14
 23ce8a9:	41 5f                	pop    %r15
 23ce8ab:	5d                   	pop    %rbp
 23ce8ac:	c3                   	ret
```

**Answer to §1.1:**

- **`arg1` is `%rdx`** (3rd C argument after `JNIEnv*` in `%rdi` and the receiver
  token in `%rsi`). The prologue saves it as `mov %rdx,%r14`.
- The first use is `mov (%rbx),%rax` / `mov %rbx,%rdi` / `mov %r14,%rsi` /
  `call *0xf8(%rax)` at `0x23ce746..0x23ce74f`. JNI slot `0xf8/8 = 31 =
  GetObjectClass`. So it calls **`GetObjectClass(env, arg1)`** — exactly the
  predicted shape.
- `arg1` is passed onward to telemetry logging (`0x23ce76c`, `0x23ce7a1`,
  `0x23ce7c0`) and to the `ANativeWindow_fromSurface` helper at `0x23ce781`.
- The export **never** references the install path: a byte-window grep of the
  whole function for `0x23d09d0`, `0x23d0e78`, `0x23d1c7a`, `0x23d2874`
  returns **0** (see `recon/logs/phase_1_32_static.txt`).

### §2.2 — The slot install (`0x23d0e78`)

```text
 23d0e6f:	48 89 df             	mov    %rbx,%rdi
 23d0e72:	e8 39 f7 89 00       	call   2c705b0
 23d0e77:	cc                   	int3
 23d0e78:	48 8d 05 6a fe db 02 	lea    0x2dbfe6a(%rip),%rax        # 5190ce9
 23d0e7f:	48 89 05 ca 47 e9 04 	mov    %rax,0x4e947ca(%rip)        # 7265650
 23d0e86:	c3                   	ret
 23d0e87:	cc                   	int3
```

**What it stores:** the callback address `0x5190ce9` into global slot
`0x7265650`. **Condition:** the store itself is unconditional; `0x23d0e78` is a
one-shot initializer invoked through a call-once wrapper.

**Who reaches it:** of the entire binary, the only reference to `0x23d0e78` is
an address-taken `lea` at `0x23d0a6f`, inside function `0x23d09d0`:

```text
 23d0a6f:	48 8d 05 02 04 00 00 	lea    0x402(%rip),%rax        # 23d0e78
 23d0a7a:	49 89 06             	mov    %rax,(%r14)
 23d0a7d:	48 8d 3d 64 ad 01 05 	lea    0x501ad64(%rip),%rdi        # 73eb7e8
 23d0a84:	4c 89 f6             	mov    %r14,%rsi
 23d0a87:	e8 67 e1 73 ff       	call   1b0ebf3
 23d0aca:	e8 ab 11 00 00       	call   23d1c7a
```

`0x1b0ebf3` is a `std::call_once`-style wrapper: it invokes the stored callable
exactly once at `0x1b0ec51` (`call *%rax`), and the once-flag is `0x73eb7e8`
— whose **only** reference in the binary is this line. So `0x23d0e78` is
reachable **only** through `0x23d09d0`.

`0x23d09d0` itself is a **virtual method**: its only reference is the
`R_X86_64_RELATIVE` at `0x6f69fa8` in `.data.rel.ro` (vtable base
`0x6f69f98`). It has **no direct call sites** in the binary.

### §2.3 — `GetObjectClass` in our shim

```text
jclass host_native_GetObjectClass(JNIEnv, jobject obj) {
    const uintptr_t v = reinterpret_cast<uintptr_t>(obj);
    if (v == 0) {
        return nullptr;
    }
    if (is_class_token(v)) {
        return reinterpret_cast<jclass>(intern_class("java/lang/Class"));
    }
    return reinterpret_cast<jclass>(intern_class("java/lang/Object"));
}
```

A **non-null fake token is sufficient at the JNI layer**: `0x73000010` is not a
class token, so it yields a stable synthetic `java/lang/Object` class
(`0x70000050` at runtime, observed in §4.1). No real Java class is required.

But that only matters if the *native* code branches on the class. This export
does not: it just logs telemetry and constructs an `ANativeWindow` wrapper. The
renderer callback install is in a different object graph (§2.2), so the token
type cannot influence it.

### §2.4 — STEP 1 SELF-AUDIT

- [x] I have the full `StartAppWithParams` entry disasm (§2.1).
- [x] I have identified which register is `arg1`: `%rdx`, saved to `%r14`,
      consumed by `GetObjectClass` at `0x23ce746`.
- [x] I have the disasm of the slot `0x7265650` store (`0x23d0e78`, §2.2).
- [x] I understand under what condition the store fires: through the single
      `std::call_once` wrapper in virtual method `0x23d09d0`; it is not on the
      `StartAppWithParams` path.
- [x] I have the current `GetObjectClass` behavior documented (§2.3).
- [x] **Decision:** a fake non-null params token **cannot** trigger the callback
      install, and neither would a "real" Java object — the install is not
      called from this export at all. The token type is irrelevant.

---

## §3. STEP 2 — non-null params build + chain probe

### §3.1 — Non-null params diff (env-gated, default-preserving)

```diff
diff --git a/src/loader/main.cpp b/src/loader/main.cpp
@@ -174,7 +174,7 @@ const DriverStep kFullStartupSteps[] = {
 void drive_steps(void* handle, JNIEnv env, const DriverStep* steps, size_t count,
-                 jobject v2_init_arg1 = nullptr) {
+                 jobject v2_init_arg1 = nullptr, jobject v2_start_arg1 = nullptr) {
@@ -196,6 +196,14 @@
             std::strcmp(step.label, "nativeAppBridgeV2InitWithParams") == 0) {
             arg1 = v2_init_arg1;
         }
+        // Phase 1.32 STEP 2: optionally pass a non-null params object to
+        // StartAppWithParams. Its entry (0x23ce6be) moves arg1 (rdx) to r14 and
+        // calls GetObjectClass(env, arg1) via slot 0xf8; with nullptr our shim
+        // returns nullptr. Opt-in only (RBX_1_32_NONNULL); default unchanged.
+        if (v2_start_arg1 != nullptr &&
+            std::strcmp(step.label, "nativeAppBridgeV2StartAppWithParams") == 0) {
+            arg1 = v2_start_arg1;
+        }
@@ -406,8 +414,19 @@ void drive_app(void* handle, JNIEnv env, bool full_chain) {
+        // Phase 1.32 STEP 2: opt-in non-null params object for
+        // StartAppWithParams. Case A: a distinct non-null object token; the
+        // shim's GetObjectClass returns a synthetic class for any non-null
+        // object token, so no real Java class is required.
+        jobject start_params = nullptr;
+        if (std::getenv("RBX_1_32_NONNULL") != nullptr) {
+            start_params = reinterpret_cast<jobject>(static_cast<uintptr_t>(0x73000010u));
+            fprintf(stderr, "[driver] 1.32 StartAppWithParams non-null params=%p\n",
+                    static_cast<void*>(start_params));
+        }
         drive_steps(handle, env, kFullStartupSteps,
-                    sizeof(kFullStartupSteps) / sizeof(kFullStartupSteps[0]), device_model);
+                    sizeof(kFullStartupSteps) / sizeof(kFullStartupSteps[0]),
+                    device_model, start_params);
```

Only `src/loader/main.cpp` changed; no other source touched. Case A was
selected because §2.1 shows `arg1` is a plain `jobject` consumed by
`GetObjectClass`, and §2.3 shows any non-null object token is accepted.

### §3.2 — Chain probe (`recon/logs/probe_1_32_chain.log`)

Environment: `RBX_1_32_NONNULL=1 RBX_1_30_WAYLAND=1 RBX_1_28_DIRECT=1
RBX_1_29_FORWARD_EGL=1 RBX_1_29_PBUFFER=1 RBX_FAKE_SINGLETON=1`,
`gdb … run --lib … --drive-app`.

Every `=== 1_32` marker, in order:

```text
=== 1_32 base=0x7fffeebbc000
[driver] 1.32 StartAppWithParams non-null params=0x73000010
[1.10] driver: call nativeAppBridgeV2StartAppWithParams(env=0x7ffff79b2768, receiver=0x73000000, arg1=0x73000010)
=== 1_32 SAP-ENTRY env=0x7ffff79b2768 receiver=0x73000000 arg1=0x73000010
[1.10] driver: return nativeAppBridgeV2StartAppWithParams
=== 1_32 EGL-CREATE-CONTEXT
=== 1_32 EGL-CREATE-CONTEXT
=== 1_32 EGL-CREATE-CONTEXT
=== 1_32 AT-EXIT exitcode=0 ===
```

Absent (i.e. **did not fire**): `CALLBACK-INSTALL`, `CALLBACK-INVOKE`,
`CALLBACK-ENTER`, `FACTORY`, `RENDER-SETUP`, `RENDERER-CTOR`, `DRAW-DISPATCH`,
`GL-DRAW-ELEMENTS`, `GL-DRAW-ARRAYS`, `GL-CLEAR`.

- Exit code: **0**.
- Crash state: none.
- `glDraw*`: **0**.

The three `EGL-CREATE-CONTEXT` markers are the pre-existing 1.28/1.29
render-device path, unchanged.

### §3.3 — STEP 2 SELF-AUDIT

| Class | Evidence | Next |
|---|---|---|
| CHAIN-FIRES-DRAWS | — | — |
| CHAIN-FIRES-PARTIAL | — | — |
| CHAIN-SKIPPED-INSTALL | `CALLBACK-INSTALL` did not fire even with `arg1=0x73000010` | STEP 3 |
| CRASH-AT-CALLBACK | no crash, exit 0 | — |
| **NO-CHANGE** | only `SAP-ENTRY` + 3 EGL markers; same chain state as 1.31 | **STEP 3** |

---

## §4. STEP 3 — where the chain diverges

### §4.1 — Diverge probe (`recon/logs/probe_1_32_diverge.log`)

```text
=== 1_32 DIVERGE base=0x7fffeebbc000
=== 1_32 SAP-ENTRY arg1=0x73000010
=== 1_32 SAP-AFTER-GETOBJECTCLASS rax=0x70000050
=== 1_32 SAP-AFTER-JNI-0x710 rax=0x76000010
=== 1_32 SAP-AFTER-HELPER-23cea0a
=== 1_32 SAP-BEFORE-ALLOC
=== 1_32 SAP-CALL-2c7d617
=== 1_32 SAP-CALL-2c765a0
=== 1_32 SAP-EPILOGUE-REACHED
=== 1_32 DIVERGE-EXIT exitcode=0 ===
```

`StartAppWithParams` is **not** short-circuiting. With a non-null `arg1` it:

1. calls `GetObjectClass(0x73000010)` → synthetic class `0x70000050`,
2. calls JNI slot `0x710` → `0x76000010`,
3. runs helper `0x23cea0a`, allocates, and
4. reaches the epilogue at `0x23ce89b` and returns.

It simply never contains a call to the install path.

The install subtree was probed directly over the same full lifecycle:

```text
=== 1_32 TASK base=0x7fffeebbc000
=== 1_32 TASK-EXIT ctor=0 exitcode=0        # K ctor 0x215aa8e never called
=== 1_32 GRAPH-EXIT jctor=0 jv0=0 exitcode=0 # J vptr-set 0x20ed72e = 0, J vtable[0] 0x5ed9f86 = 0
=== 1_32 ENTRY-EXIT exitcode=0               # J method 0x20ee1a6 = 0
```

### §4.2 — Analysis

Static exclusivity (full output: `recon/logs/phase_1_32_static.txt`):

```text
-- slot 0x7265650 writers/readers --
 23d0e7f: mov %rax,0x4e947ca(%rip)   # 7265650   (only writer)
 23d2095: call *0x4e935b5(%rip)      # 7265650   (only caller)
-- installer 0x23d0e78 refs --
 23d0a6f: lea ... # 23d0e78           (only reference; inside 0x23d09d0)
-- once flag 0x73eb7e8 refs --
 23d0a7d: lea ... # 73eb7e8           (only reference; inside 0x23d09d0)
-- method 0x23d09d0 refs --
 (no direct refs; only .data.rel.ro relocation at 0x6f69fa8)
-- task ctor 0x215aa8e refs --
 20eef09: call 215aa8e                (inside J method 0x20ee1a6)
 5ee4417: call 215aa8e
-- task vtable 0x6f69f98 refs --
 215aab6: lea ... # 6f69f98           (K ctor)
 5ee3fba: lea ... # 6f69f98           (K dtor)
-- StartAppWithParams body refs to install path --
 0
```

Therefore the chain is:

```text
factory 0x23d2874
  <- 0x519151a  (in callback 0x5190ce9)
  <- *0x7265650 (slot)
  <- install 0x23d0e78  (only address-taken at 0x23d0a6f)
  <- std::call_once in method 0x23d09d0   (only reference to 0x23d0e78)
  <- vtable 0x6f69f98 slot +0x10           (no direct call sites)
  <- K ctor 0x215aa8e
  <- 0x20eef09 in J method 0x20ee1a6
  <- vtable 0x6f68f90 slot +0x10           (no direct call sites)
```

and **none** of `J`, `K`, or `0x23d09d0` is constructed/entered during any
`--drive-app` lifecycle:

| Probe | Address | Hits |
|---|---|---|
| J vptr-set / ctor | `0x20ed72e` | 0 |
| J vtable[0] | `0x5ed9f86` | 0 |
| J vtable[2] method (builds K) | `0x20ee1a6` | 0 |
| K ctor | `0x215aa8e` | 0 |
| K vtable[2] method (installs + invokes) | `0x23d09d0` | 0 |
| installer | `0x23d0e78` | 0 |
| slot driver | `0x23d1c7a` | 0 |

The divergence is **structural**, not a branch inside `StartAppWithParams`:
there is no edge from the export to the install subtree, and the subtree's root
object graph is never built by any of the lifecycle entries the driver calls
(SetInitParams, V2InitWithParams, AppStart, V2StartAppWithParams,
StartLuaAppDM, UpdateSurface*, StartGame, ResumeGame, …).

---

## §5. Classification

**`GATE-UNREACHABLE`.**

| Class | Evidence | Verdict |
|---|---|---|
| CHAIN-FIRES-DRAWS | 0 `glDraw*`, 0 `glClear` | no |
| GATE-OTHER-FLAG | install has no config branch; the only gate is `std::call_once` inside `0x23d09d0`, which never runs | no |
| GATE-OTHER-CALL | the install *is* owned by a different entry (vtable method `0x23d09d0`), but that entry is a virtual method of an object (`K`) whose constructor is called only from `J`'s vtable method `0x20ee1a6`, and `J` is never constructed. No callable native export builds this graph. | no actionable entry |
| GATE-STRUCT-STATE | would require fabricating the J/K object graph; 1.30 already ruled synthesis infeasible; `0x215aa8e` ctor = 0 | no |
| **GATE-UNREACHABLE** | the install subtree is not reachable from any native entry the loader can drive; every root (`J` ctor, `J` method, `K` ctor, `K` method) is 0-hit across the full lifecycle, and `StartAppWithParams` has 0 static references to it | **yes** |

This is not "dead code" in the absolute sense — a real Android app builds this
object graph from the Java/engine side. It is unreachable **from the native path
we can drive without synthesising engine state**, which is the prompt's
definition for this gate.

---

## §6. Milestone record

**Not a milestone.** No scene frame was submitted:

- `GL-DRAW-ELEMENTS` = 0
- `GL-DRAW-ARRAYS` = 0
- `GL-CLEAR` = 0
- renderer ctor `0x3382dae` = 0
- factory `0x23d2874` = 0

The 1.31 prediction (best case: non-null params unlocks the renderer) is
**falsified**.

---

## §7. What 1.33 does

**No 1.33 for scene render.** The gate is `GATE-UNREACHABLE`: the install is
behind an object graph no drivable native entry constructs. A 1.33 that called
`0x23d09d0` or `0x215aa8e` directly would be synthesising engine state — an
explicit 1.32 prohibition and a repeat of the 1.30 audit failure.

**Declare 1.x complete and pivot to 2b.** The stated goal (Luau executor + ImGui
overlay via the `eglSwapBuffers` hook) does not require Roblox scene render.
The native startup/lifecycle/EGL scaffolding built through 1.31 is sufficient
for the overlay path.

If scene render is ever revisited, the only honest next step is to drive the
real engine object graph from a genuine Java/engine entry (not a fabricated
one), which is out of scope for this executor's goal.

---

## §8. Default launch and ctest

```text
=== 1_32 DEFAULT
$ LD_LIBRARY_PATH=build/android_stubs ./build/src/rbx_launcher \
    --lib recon/tmp/lib/x86_64/libroblox.unpacked.so
default exit=0
1.32 opt-in line in default: 0
(no 1.32 / 1.30 / 1.29 opt-in lines: default path unchanged)

=== 1_32 CTEST
3/6 Test #3: offset_dumper_smoke_test .........   Passed    1.24 sec
4/6 Test #4: gles_stub_test ...................   Passed    0.17 sec
5/6 Test #5: unpack_relocs_test ...............   Passed    7.03 sec
6/6 Test #6: flags_check ......................   Passed    0.29 sec

100% tests passed out of 6
Total Test time (real) =   9.94 sec
```

---

## §9. 1.30b black-window note (still present)

User observed a **black window** during 1.30's Wayland run; the 1.30 gate's
"cleared to bright green" wording was wrong. The clear colour was default
black (`GL 0,0,0,0`). This is **cosmetic**, not a milestone blocker. It remains
unfixed and is not chased in 1.32. Fix in a dedicated cosmetic phase (or not at
all, given the 2b pivot).

---

## §10. Verifier section (pending — leave unchecked)

- [ ] Verifier confirmed HEAD `d86fdec035baddd43cbed1a339fd9fda4411a3a0` and the
      rebuilt launcher hash `de20259a…` (pre-rebuild `5700becb…`).
- [ ] Verifier confirmed the only source change is the env-gated
      `RBX_1_32_NONNULL` hook in `src/loader/main.cpp`; default run has 0
      `1.32` lines.
- [ ] Verifier confirmed `StartAppWithParams` saves `%rdx`→`%r14` and calls
      `GetObjectClass` at `0x23ce746`.
- [ ] Verifier reran `probe_1_32_chain.gdb`: `SAP-ENTRY arg1=0x73000010`, no
      `CALLBACK-*`/`FACTORY`/`GL-DRAW*`, exit 0.
- [ ] Verifier reran `probe_1_32_diverge.gdb`: `SAP-EPILOGUE-REACHED`, exit 0.
- [ ] Verifier reran `probe_1_32_task.gdb` / `probe_1_32_graph.gdb` /
      `probe_1_32_entry.gdb`: K ctor 0, J ctor 0, J method 0.
- [ ] Verifier confirmed the static exclusivity: only reference to `0x23d0e78`
      is `0x23d0a6f`; only reference to the once flag is `0x23d0a7d`; the
      export body has 0 references to the install path.
- [ ] Verifier reran default launcher: exit 0; ctest 6/6.
- [ ] Verifier verdict: `1.32 GATE-UNREACHABLE` (and 1.x complete / pivot 2b).
