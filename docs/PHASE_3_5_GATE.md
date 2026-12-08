# Phase 3.5 Gate — Real-Environment Compatibility Verification

**Status:** PASSED

**Verdict: `3.5 PASSED` (within independent testing scope).** All Phase 3.5
sub-tasks implemented, built, tested, and committed. All 11 ctest tests pass
(10 existing + 1 Phase 3.5).

---

## 1. Purpose

Produce an evidence-backed answer to the question:

**What parts of this project have been demonstrated to work in a real Roblox
environment, and what parts remain unverified?**

This phase does **not** claim that Phase 3 passing means Roblox integration
works. It carefully distinguishes between:

1. What works independently (reproducibly tested).
2. What works in a supported real environment (demonstrated via supported
   interfaces).
3. What remains unverified (insufficient evidence).
4. What is blocked (cannot be tested with available environment).
5. What evidence would be required to make stronger claims.

---

## 2. What Works Independently (PASS)

All of the following are directly demonstrated by reproducible ctest tests,
using only independently controlled code — no libroblox.so, no Roblox APK, no
ART runtime.

| Capability | Test | Evidence |
|------------|------|----------|
| Luau VM creation/destruction | `phase3_luau_vm_lifecycle` | `lua_newstate`, `lua_close`, `lua_mainthread` |
| Luau memory allocation tracking | `phase3_luau_vm_lifecycle` | Custom `lua_Alloc` callback, `lua_gc` |
| Luau error handling | `phase3_luau_vm_lifecycle` | `lua_pcall` with `lua_error`, `lua_tostring` |
| Luau thread lifecycle | `phase3_luau_vm_lifecycle` | `lua_newthread`, `lua_resetthread`, `lua_isthreadreset` |
| Repeated VM create/destroy | `phase3_luau_vm_lifecycle` | 10 iterations, no leaks |
| Allocator failure injection | `phase3_luau_vm_lifecycle` | Custom allocator returns NULL after N calls |
| Luau source compilation | `phase3_luau_compile_exec` | `luau_compile` (source -> bytecode) |
| Luau bytecode loading | `phase3_luau_compile_exec` | `luau_load` (bytecode only) |
| Luau execution | `phase3_luau_compile_exec` | `lua_pcall` returns result |
| Invalid input handling | `phase3_luau_compile_exec` | `luau_compile` produces error bytecode, `luau_load` fails |
| Runtime error handling | `phase3_luau_compile_exec` | `lua_pcall` catches runtime errors |
| Multiple chunks in one VM | `phase3_luau_compile_exec` | Sequential `luau_load`/`lua_pcall` |
| Lazy compilation | `phase3_luau_compile_exec` | `luau_loadlazy` |
| Environment parameter | `phase3_luau_compile_exec` | `luau_load` with env index |
| JNI_OnLoad contract | `phase3_jni_interop` | `GetVersion`, `GetJavaVM` roundtrip |
| JavaVM thread attach/detach | `phase3_jni_interop` | `AttachCurrentThread`, `DetachCurrentThread`, `AttachCurrentThreadAsDaemon` |
| JNIEnv thread-local ownership | `phase3_jni_interop` | Per-thread JNIEnv wrapper |
| Class token interning | `phase3_jni_interop` | `FindClass` returns stable tokens |
| String interning | `phase3_jni_interop` | `NewStringUTF`/`GetStringUTFChars` roundtrip |
| Weak global ref management | `phase3_jni_interop` | `NewWeakGlobalRef`/`DeleteWeakGlobalRef` |
| Exception state machine | `phase3_jni_interop` | `Throw`/`ExceptionCheck`/`ExceptionClear` |
| Object identity | `phase3_jni_interop` | `IsSameObject` |
| Member token interning | `phase3_jni_interop` | `GetMethodID`/`GetFieldID` |
| JNI table completeness | `phase3_jni_interop` | All 229 slots populated (4-232) |
| Luau + JNI coexistence | `phase3_jni_interop` | Luau VM and JNI shim in same process |
| **Synthetic .so loading** | **phase35_synthetic_lib_jni** | **dlopen of real shared library** |
| **Synthetic JNI_OnLoad call** | **phase35_synthetic_lib_jni** | **JNI_OnLoad called through shim, returns JNI_VERSION_1_6** |
| **RegisterNatives via shim** | **phase35_synthetic_lib_jni** | **RegisterNatives called through JNIEnv slot table** |
| **JNI attach via shim** | **phase35_synthetic_lib_jni** | **AttachCurrentThread/DetachCurrentThread through shim** |

**Test files:**
- `src/phase3/vm_lifecycle.cpp` — Phase 3B
- `src/phase3/compile_exec.cpp` — Phase 3C
- `src/phase3/jni_interop.cpp` — Phase 3D
- `src/phase3/synthetic_lib.cpp` — Phase 3.5 synthetic library
- `src/phase3/synthetic_lib_test.cpp` — Phase 3.5 test executable
- `tests/test_synthetic_lib_jni.sh` — Phase 3.5 test script

**Build:** `cmake -S . -B build -DLUAU_EXTERN_C=ON && cmake --build build -j$(nproc)`

**Test run:** `ctest --test-dir build --output-on-failure` → 11/11 passed

---

## 3. What Works in a Supported Real Environment

**Nothing has been demonstrated to work in an actual, unmodified Roblox
environment.** The following are supported-interface demonstrations that
_simulate* real-environment behavior but do not involve Roblox code:

| Demonstration | What it simulates | Evidence |
|---------------|-------------------|----------|
| Synthetic .so with JNI_OnLoad | A real Android native library (like libroblox.so) exporting JNI_OnLoad | `phase35_synthetic_lib_jni` — dlopen + call JNI_OnLoad through shim |
| RegisterNatives via shim | A library registering native methods with the VM | `phase35_synthetic_lib_jni` — RegisterNatives called through JNIEnv slots |
| JNI attach/detach via shim | A native thread attaching to the JVM | `phase35_synthetic_lib_jni` — AttachCurrentThread/DetachCurrentThread |

These tests use code we fully control. They prove the **project's JNI shim can
host a JNI_OnLoad entry point**, but they do **not** prove that libroblox.so's
JNI_OnLoad would work, or that any Roblox runtime integration functions.

---

## 4. What Remains Unverified (UNVERIFIED)

The following components have **never been tested against real Roblox code or
a real Android runtime:**

| Component | Why unverified | Source reference |
|-----------|---------------|------------------|
| Loader against real libroblox.so | Source code explicitly states: "this file has not been executed against a real libroblox.so" | `src/loader/main.cpp:8-10` |
| JNI shim against real ART | The shim is a stand-in with opaque tokens; no Java heap, GC, or real `jobject` identity | `docs/ARCHITECTURE.md:17` |
| libroblox.so JNI_OnLoad | Never called against the real library | `src/loader/main.cpp:883-894` |
| Real Roblox runtime integration | No APK, no device, no ART available | N/A |
| Graphics via real Android Surface/ANativeWindow | Only stubs and Wayland diagnostic window | `docs/ARCHITECTURE.md:20` |
| Bionic libc runtime compatibility | Only static analysis of version tags; no end-to-end test | `docs/ARCHITECTURE.md:18` |
| APS2 relocation at runtime | Derived image aborts at exit 134 (allocator init) | `docs/HANDOFF.md:41` |

---

## 5. What Is Blocked (BLOCKED)

| Blocker | Details |
|---------|---------|
| No real Android device/emulator | Cannot install or run the Roblox APK |
| No actual APK/installation | `libroblox.so` exists as a binary artifact but cannot be exercised on real Android |
| libroblox.so runtime on glibc Linux | The derived `libroblox.unpacked.so` aborts (exit 134) in allocator init due to bionic `_SC_PAGESIZE`→glibc `_SC_BC_STRING_MAX` mismatch | `docs/PHASE_1_8J_GATE.md` |
| ART runtime | The JNI shim is a stand-in; no real ART available on Linux host | `docs/ARCHITECTURE.md:17` |

---

## 6. Evidence Required for Stronger Claims

To claim that any part of this project works with real Roblox, the following
evidence would be required:

| Claim | Required evidence |
|-------|-------------------|
| "libroblox.so loads on Linux" | Successful `dlopen` of the real `libroblox.so` (not the derived/unpacked version) with all symbols resolved |
| "JNI_OnLoad works with libroblox.so" | `dlsym(handle, "JNI_OnLoad")` returns non-null, call returns `JNI_VERSION_1_6` |
| "Luau VM accessible from libroblox" | A live `lua_State*` obtained from libroblox's `luau_load` or equivalent |
| "JNI shim is ART-compatible" | Testing against a real Android ART runtime (device or emulator) |
| "Graphics works with Roblox" | `eglSwapBuffers` hook producing visible frames from libroblox's renderer |

None of this evidence currently exists. **Do not claim Roblox integration works
based on standalone Luau/JNI tests.**

---

## 7. Phase 3.5 Constraints Honored

- No interaction with libroblox.so or Roblox's private runtime.
- No unauthorized Roblox script injection.
- No protected-state extraction.
- No protection bypasses.
- Does **not** prove anything about Roblox's internal VM lifecycle or
  protected runtime behavior.
- Never turns a missing symbol, missing string, or unsuccessful search into
  proof that a capability does not exist.
- Never claims Roblox integration works based on standalone Luau/JNI tests.

---

## 8. GATE

- [x] Synthetic native library with JNI_OnLoad built and tested
- [x] JNI_OnLoad called through shim, returns JNI_VERSION_1_6
- [x] RegisterNatives called through JNIEnv slot table
- [x] AttachCurrentThread/DetachCurrentThread through shim
- [x] All 11 ctest tests pass
- [x] Phase 3.5 constraints honored (no script injection, no state extraction,
      no bypasses, no unverified claims)
- [x] Gate document complete

**Verdict: `3.5 PASSED`** — within the independent testing scope. The
project's JNI shim can host a JNI_OnLoad entry point from a real shared
library, and the independent Luau runtime works correctly. No claim is made
about real Roblox compatibility.

---

## 9. Git Provenance

- Checkpoint branch: `checkpoint/pre-autonomous-work` at
  `344e9482b2d283ae598d96cb6e8bd755ef23ed27` (preserved)
- Working branch: `work/phase-3-investigation`
- Remote: `github.com:GoofinArounds/roblox-android-executor`
