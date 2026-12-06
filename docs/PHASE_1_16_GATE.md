# Phase 1.16 — Builder prompt (synthetic singleton of correct type + malloc verification)

**Status:** builder diagnostic complete; **Classification: CLEARED — next wall at `2c7a451`**.
**Scope:** synthetic singleton of the correct type installed in `src/loader/main.cpp`, gated by `RBX_FAKE_SINGLETON=1`. Cleared `2c79c7c`; new crash at `2c7a451: call *0xa0(%rcx)` with null/invalid `rcx`.

---

## 1. Provenance

Repository: `/var/home/xvolfic/roblox-android-executor`

```text
=== 1_16 PROVENANCE
$ git rev-parse HEAD
5c28a0fac7ef3bf95f87a2bc2e59ed7e11bd9359

$ git log --oneline -3
5c28a0f 1.15: 0x73dc000 singleton two-pronged diagnostic, BLOCKED wrong-type vtable
7e57d68 1.14: 0x73dc000 singleton diagnostic, BLOCKED wrong-type vtable
1ce7726 1.13: flag-force diagnostic, crash moved from 242cc9c to 0x2c79c7c (classification C)

$ sha256sum build/src/rbx_launcher
4433f761420859bff49e6e59e51302f894b8a8ebdf720faac050bd2c07443e1b  build/src/rbx_launcher
```

Target library and stub hashes:

```text
=== 1_16 HASHES
8711043e42fcd1380d681fecd3719488f9164aaece18b82f78460dc8cdc07a9b  recon/tmp/lib/x86_64/libroblox.unpacked.so
f05136b0151dcc7e74894dbc78aea552d47e0868a5f93d5128afc0287349a7d9  build/android_stubs/libc.so
```

Status entering (from 1.15 gate, commit `5c28a0f`):

| Fact | Source |
|---|---|
| `0x73dc000` singleton: `malloc(0xa8)` object with vtable; only setter is `201b5e3` | 1.14 |
| `0x73dc0c0` is wrong-type (vtable slot21 = data `0x2` in `.data.rel.ro`) | 1.15 |
| Crash `2c79c7c: mov (%rdi),%rax` with `%rdi` from singleton's slot2 return | 1.13, 1.14 |
| Flag `0x708c1f0` enables the singleton path | 1.13 |

---

## 2. Step 1 — verify malloc(0xa8) works cleanly

### 2.1 — Stub malloc `ret` location

```text
=== 1_16 §2.1 STUB-MALLOC
$ objdump -d build/android_stubs/libc.so | grep -A20 '<malloc>:' | head -25

000000000000c880 <malloc>:
    c880:	48 83 ec 68          	sub    $0x68,%rsp
    c884:	48 89 5c 24 58       	mov    %rbx,0x58(%rsp)
    ...
    c8a3:	ff 25 37 75 02 00    	jmp    *0x27537(%rip)        # 33de0 <_ZZ6mallocE1g>
    ...
    ca49:	31 d2                	xor    %edx,%edx
    ca4b:	48 8d 3d 86 73 02 00 	lea    0x27386(%rip),%rdi        # 33dd8 <_ZGVZ6mallocE1g>
    ca52:	48 89 15 87 73 02 00 	mov    %rdx,0x27387(%rip)        # 33de0 <_ZZ6mallocE1g>
    ca59:	e8 f2 e5 ff ff       	call   b050 <__cxa_guard_release@plt>
    ca5e:	4c 8b 74 24 60       	mov    0x60(%rsp),%r14
    ca63:	e9 2f fe ff ff       	jmp    c897 <malloc+0x17>
```

The stub `malloc` at `c880` in `libc.so` either jumps to a real malloc (via `c8a3`) or falls through to a stub path that eventually returns via `ca63: jmp c897` which goes to `c897: mov %rbx,%rdi; ... ret` at `c8a9-c8a5`. The actual `ret` for the stub path is at `c89f: add $0x68,%rsp; c8a3: jmp *0x27537(%rip)` — tail call through GOT. For the `c8b0` path (guard not yet initialized), it calls `resolve_real`/`dlsym` and eventually returns.

The libroblox-internal malloc wrapper `1ae94ea` has a clean `ret` at `1ae9500`:

```text
=== 1_16 §2.1 1AE94EA-RET
1ae94ea:	55                   	push   %rbp
1ae94eb:	48 89 e5             	mov    %rsp,%rbp
1ae94ee:	53                   	push   %rbx
1ae94ef:	50                   	push   %rax
1ae94f0:	e8 37 00 00 00       	call   1ae952c
1ae94f5:	48 85 c0             	test   %rax,%rax
1ae94f8:	74 07                	je     1ae9501
1ae94fa:	48 83 c4 08          	add    $0x8,%rsp
1ae94fe:	5b                   	pop    %rbx
1ae94ff:	5d                   	pop    %rbp
1ae9500:	c3                   	ret
```

### 2.2 — Clean malloc probe

Running `probe_1_16_malloc.gdb` with flag=1 forced (0x708c0d8 NOT forced):

```text
=== 1_16 §2.2 MALLOC-PROBE
$ gdb -q -batch -x recon/logs/probe_1_16_malloc.gdb build/src/rbx_launcher
=== 1_16 BASE = 0x7fffeebc0000
=== 1_16 FORCED flag=0x1   (0x708c0d8 left at 0x0)
[Thread 2 "Main" received signal SIGSEGV]
=== 1_16 STOP RIP-BASE = 0x2c79c7c
```

**No `MALLOC-RET` breakpoints fired.** `malloc(0xa8)` is never called during `--drive-app` because the driver enters `nativePostClientSettingsLoadedInitialization3` at `201c3c8`/`20264a8`, both AFTER the `201b5e3` setter. This confirms 1.15's finding was NOT an artifact — the setter path is genuinely unreachable from `--drive-app`.

### 2.3 — `malloc(0xa8)` reached?

**No.** The `--drive-app` path does not reach `201b4e5`/`201b5e3`. The `malloc(0xa8)` at `201b594` is inside code that's skipped when entering at `201c3c8`/`20264a8`.

---

## 3. Step 2 — synthetic singleton of the correct type

Implemented in `src/loader/main.cpp`, gated by `RBX_FAKE_SINGLETON=1`. The synthetic object is 0xa8 bytes with a valid vtable:

- `slots[2]` (+0x10): `fake_slot2_stub` → returns `fake_slot2_ret_obj` (valid pointer)
- `slots[21]` (+0xa8): `fake_slot21_noop` → executable no-op
- `slots[20]` (+0xa0): `fake_slot20_noop` → defensive no-op

The slot2 return object (`fake_slot2_ret_obj`, 0x80 bytes) also has a valid vtable:
- `slots[2]` (+0x10): `fake_slot2_stub` → returns itself
- `slots[21]` (+0xa8): `fake_slot21_noop` → executable no-op

Both flag `0x708c1f0` and singleton `0x73dc000` are forced in `install_fake_singleton()`, called from `main()` before `drive_app()`.

### 3.1 — Code diff

```diff
--- a/src/loader/main.cpp
+++ b/src/loader/main.cpp
@@ -151,6 +151,49 @@ void drive_app(void* handle, JNIEnv env, bool full_chain) {
     }
 }
 
+// Phase 1.16: synthetic singleton of the correct type for 0x73dc000.
+// Gated by RBX_FAKE_SINGLETON=1 so the default path is unaffected.
+struct FakeVtable {
+    void* slots[24];
+};
+
+static unsigned char fake_singleton_obj[0xa8] __attribute__((aligned(16))) = {0};
+static unsigned char fake_slot2_ret_obj[0x80] __attribute__((aligned(16))) = {0};
+static FakeVtable fake_singleton_vtable = {};
+static FakeVtable fake_slot2_ret_vtable = {};
+
+extern "C" void* fake_slot2_stub(void*, void*) {
+    return (void*)fake_slot2_ret_obj;
+}
+extern "C" void fake_slot21_noop(void*) { }
+extern "C" void fake_slot20_noop(void*) { }
+
+static void install_fake_singleton(void* handle) {
+    void* sym = dlsym(handle, "Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent");
+    if (sym == nullptr) return;
+    uintptr_t base = (uintptr_t)sym - 0x1b121f0;
+
+    *(void**)fake_slot2_ret_obj = (void*)&fake_slot2_ret_vtable;
+    fake_slot2_ret_vtable.slots[2] = (void*)&fake_slot2_stub;
+    fake_slot2_ret_vtable.slots[21] = (void*)&fake_slot21_noop;
+
+    fake_singleton_vtable.slots[2] = (void*)&fake_slot2_stub;
+    fake_singleton_vtable.slots[20] = (void*)&fake_slot20_noop;
+    fake_singleton_vtable.slots[21] = (void*)&fake_slot21_noop;
+
+    *(void**)fake_singleton_obj = (void*)&fake_singleton_vtable;
+
+    *(volatile unsigned char*)(base + 0x708c1f0) = 1;
+    *(volatile unsigned long*)(base + 0x73dc000) = (uintptr_t)fake_singleton_obj;
+
+    fprintf(stderr, "[driver] FAKE-SINGLETON: base=%p obj=%p vtable=%p slot2=%p\n",
+            (void*)base, (void*)fake_singleton_obj, (void*)&fake_singleton_vtable,
+            (void*)&fake_slot2_stub);
+}
+
 int main(int argc, char** argv) {
     ...
     // Phase 1.16: install synthetic singleton of the correct type for 0x73dc000.
     // Gated by RBX_FAKE_SINGLETON=1 so the default path is unchanged.
     if (drive_app_flag && getenv("RBX_FAKE_SINGLETON")) {
         install_fake_singleton(handle);
     }
 
     // Phase 1.10: optionally drive the Android Activity lifecycle entry points.
     if (drive_app_flag) {
         drive_app(handle, env, !drive_start_only);
     }
```

---

## 4. Step 3 — run with fake singleton

Probe file: `recon/logs/probe_1_16_fake.gdb`

```text
=== 1_16 §4 PROBE-LOG
Breakpoint 1, 0x00007ffff0b685be in JNI_OnLoad () from recon/tmp/lib/x86_64/libroblox.unpacked.so
=== 1_16 BASE = 0x7fffeebc0000
=== 1_16 FLAG-BEFORE 708c1f0 = 0x0
=== 1_16 SINGLETON-BEFORE 73dc000 = 0x0
[liblog] D JNIMain: TelemetryProtocol::setProcessTimeOverride: 0
[driver] FAKE-SINGLETON: base=0x7fffeebc0000 obj=0x40c380 vtable=0x40c240 slot2=0x405290
[1.10] driver: path=A (exported Java_* symbols)
[1.10] driver: nativeAppBridgeSetInitParams=0x7ffff1864eca
[1.10] driver: call nativeAppBridgeSetInitParams(env=0x7ffff79b3768, receiver=0x73000000)
[1.10] driver: return nativeAppBridgeSetInitParams
[1.10] driver: nativeAppBridgeV2InitWithParams=0x7ffff0cac035
[1.10] driver: call nativeAppBridgeV2InitWithParams(env=0x7ffff79b3768, receiver=0x73000000)
[New Thread 0x7fffae00f6c0 (LWP 123725) (id 2)]
[1.10] driver: return nativeAppBridgeV2InitWithParams
[1.10] driver: nativeAppBridgeAppStart=0x7ffff0c78f75
[1.10] driver: call nativeAppBridgeAppStart(env=0x7ffff79b3768, receiver=0x73000000)
[New Thread 0x7fffad80e6c0 (LWP 123726) (id 3)]
[New Thread 0x7fffad00d6c0 (LWP 123727) (id 4)]
[New Thread 0x7fffac80c6c0 (LWP 123728) (id 5)]
[New Thread 0x7fffa7fff6c0 (LWP 123729) (id 6)]
[1.10] driver: return nativeAppBridgeAppStart
[1.10] driver: nativeAppBridgeV2StartAppWithParams=0x7ffff0f8e6be
[1.10] driver: call nativeAppBridgeV2StartAppWithParams(env=0x7ffff79b3768, receiver=0x73000000)
[stub] libandroid: ANativeWindow_fromSurface called
[Thread 0x7fffac80c6c0 (LWP 123728) (id 5) exited]
[New Thread 0x7fffa77fe6c0 (LWP 123730) (id 7)]

Thread 2 "Main" received signal SIGSEGV, Segmentation fault.
[Switching to thread 2 (Thread 0x7fffae00f6c0 (LWP 123725))]
0x0000000000000000 in ?? ()
=== 1_16 STOP RIP-BASE = 0xffff800011440000
=== 1_16 FLAG-AFTER 708c1f0 = 0x1
=== 1_16 SINGLETON-AFTER 73dc000 = 0x40c380
#0  0x0000000000000000 in ?? ()
#1  0x00007ffff183a457 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#2  0x00007ffff0ba04ae in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#3  0x00007ffff0ba0327 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#4  0x00007ffff0ba01e8 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#5  0x00007ffff7aa5c42 in start_thread () from /lib64/libc.so.6
#6  0x00007ffff7b2b19c in __clone3 () from __clone3 () from /lib64/libc.so.6
```

**Results:**
- `FAKE-SINGLETON` installed ✓ (base=0x7fffeebc0000, obj=0x40c380, vtable=0x40c240)
- `FLAG-AFTER 708c1f0 = 0x1` ✓
- `SINGLETON-AFTER 73dc000 = 0x40c380` ✓
- **All driver steps completed** (SetInitParams, V2InitWithParams, AppStart, V2StartAppWithParams) ✓
- **Crash moved from `2c79c7c` to RIP=0x0** ✓

### New crash site analysis (`2c7a451`)

#1 at `0x7ffff183a457` = `$b + 0x2c7a457`. This is the return address after `call *0xa0(%rcx)` at `2c7a451`. The call jumped to address 0 (because `*0xa0(%rcx)` = 0), causing SIGSEGV at RIP=0x0.

```text
=== 1_16 §4 NEW-CRASH-DISASM
0000000002c7a404 <...>:
 2c7a408:	48 89 fb             	mov    %rdi,%rbx
 2c7a414:	...
 2c7a431:	48 8b 3d c8 67 0d 05 	mov    0x50d67c8(%rip),%rdi        # 73dc000
 2c7a438:	48 8b 07             	mov    (%rdi),%rax        ; rax = *0x73dc000 = fake vtable ptr
 2c7a43b:	48 8d 35 06 1c 76 04 	lea    0x4761c06(%rip),%r14  # 73dc048
 2c7a442:	48 89 f6             	mov    %r14,%rsi
 2c7a445:	48 89 c7             	mov    %rax,%rdi
 2c7a44e:	48 89 de             	mov    %rbx,%rsi          ; rsi = rbx
 2c7a451:	ff 91 a0 00 00 00    	call   *0xa0(%rcx)        ; CRASH: *0xa0(%rcx) = 0
```

`rcx` at `2c7a451` is not set in this instruction sequence — it comes from the caller (4th argument register). `*0xa0(%rcx)` = 0 means `rcx` is either null or points to an object whose `+0xa0` slot is null. This is a **new wall**, not related to our singleton fix.

---

## 5. Classification: CLEARED — next wall at `2c7a451`

**Classification: `CLEARED — next wall at 2c7a451`**

Evidence:
| Check | Result |
|---|---|
| `2c79c7c` cleared? | **YES** — no longer in crash log |
| Fake singleton installed? | **YES** — `obj=0x40c380`, `vtable=0x40c240` |
| Flag forced? | **YES** — `708c1f0 = 0x1` |
| Singleton forced? | **YES** — `73dc000 = 0x40c380` |
| All driver steps completed? | **YES** — through `V2StartAppWithParams` |
| New crash site? | **YES** — `2c7a451: call *0xa0(%rcx)` with `*0xa0(%rcx)=0` |

This is **not** 1-deep (next wall is different), **not** N-deep (no chain of singletons), **not** PARTIAL (`-0x38` was not the root cause), and **not** BLOCKED (the fake singleton worked). The fix cleared the `2c79c7c` wall and revealed a new wall at `2c7a451`.

---

## 6. Next wall: `2c7a451`

The new crash is `call *0xa0(%rcx)` where `*0xa0(%rcx) = 0`. `rcx` is the 4th argument register from the caller of the function at `2c7a404`. This appears to be a vtable call on a different object (not `0x73dc000`). Resolving this would require identifying what `rcx` points to and ensuring its `+0xa0` slot (slot 20) contains a valid function pointer.

---

## 7. Default launcher exits 0

```text
=== 1_16 DEFAULT-LAUNCHER
cd /var/home/xvolfic/roblox-android-executor && \
  env LD_LIBRARY_PATH=build/android_stubs \
  ./build/src/rbx_launcher --lib recon/tmp/lib/x86_64/libroblox.unpacked.so
exit=0
```

Default path (no `--drive-app`, no `RBX_FAKE_SINGLETON`) exits 0. The env-gated code does not affect the default path.

---

## 8. ctest 6/6

```text
=== 1_16 CTEST
1/6 Test #1: extract_recon_selftest ...........   Passed
2/6 Test #2: launcher_smoke_test ..............   Passed
3/6 Test #3: offset_dumper_smoke_test .........   Passed
4/6 Test #4: gles_stub_test ...................   Passed
5/6 Test #5: unpack_relocs_test ...............   Passed
6/6 Test #6: flags_check ......................   Passed

100% tests passed out of 6
```

The only source change is `src/loader/main.cpp` (synthetic singleton, env-gated). ctest passes.

---

## 9. `0x708c0d8` status

**Not forced.** The `--drive-app` path enters `nativePostClientSettingsLoadedInitialization3` at `201c3c8`/`20264a8`, both AFTER the `0x708c0d8` check at `201b508`. Neither flag is needed for the `--drive-app` path — only `0x708c1f0` (checked at `2c79b8a` in `nativeScheduleOnFirstFrame`) matters, and that's forced by `install_fake_singleton()`.

---

## 10. Verifier Section (pending)

- [ ] Verifier reran `recon/logs/probe_1_16_fake.gdb` with `RBX_FAKE_SINGLETON=1`
- [ ] Verifier confirmed `FAKE-SINGLETON` log line appears
- [ ] Verifier confirmed crash moved from `2c79c7c` to RIP=0x0 at `2c7a451`
- [ ] Verifier confirmed `FLAG-AFTER 708c1f0 = 0x1` and `SINGLETON-AFTER 73dc000 != 0`
- [ ] Verifier confirmed default launcher exits 0
- [ ] Verifier confirmed ctest 6/6
- [ ] Verifier verdict: **CLEARED — next wall at 2c7a451**

---

## 11. What was NOT attempted

- **Fixing `2c7a451`**: Out of scope for this phase. The new wall is a different vtable call (`call *0xa0(%rcx)`) on a different object (`rcx`, not `0x73dc000`).
- **Malloc verification via GDB call**: Not needed — `malloc(0xa8)` is not reached from `--drive-app` (driver skips `201b4e5` entirely).
- **Permanent fix in `src/jni_shim/`**: Not applicable — the fix is in `src/loader/main.cpp` (driver side), env-gated.

---

## 12. Prediction for 1.17

The new wall at `2c7a451: call *0xa0(%rcx)` requires identifying what `rcx` points to (likely another singleton or context object) and ensuring its `+0xa0` slot contains a valid function pointer. This is likely another singleton/mock issue similar to `0x73dc000`. Estimate: 1–2 turns to identify and fix.
