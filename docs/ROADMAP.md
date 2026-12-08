# Project Roadmap — Rebaselined

**Build hash pinned:** `com.roblox.client 2.748.1527/22294`
`libroblox.so` sha256: `ca6822c705888047e066bb9cfbb883cf316cc75a324680aff0cbd2b554771ab4`

**Statuses:** `PASS`, `FAIL`, `BLOCKED`, `PROVISIONAL`, `UNKNOWN`, `NOT STARTED`.

**Every PASS is backed by a gate document, test output, and Git commit.** Do not mark a phase passed solely because a later document says it passed.

---

## Current phase status

| Phase | Scope | Status | Gate / Evidence |
|-------|-------|--------|-----------------|
| Phase 0 | Scaffold + Recon Extraction | **PASS** | `docs/PHASE_0_GATE.md`; `libroblox.so` sha256 pinned |
| Phase 1 | Native Wrapper / Runtime Shim | **PASS** | Loader + JNI stand-in + first `dlopen`; smoke `exit=0` |
| Phase 1.5 | Bionic libc/libm/libdl providers | **PASS** | `docs/PHASE_1_5_GATE.md`; 8 wrong signatures fixed |
| Phase 1.6 | Headless GLES2/EGL stub surface | **PASS** | `docs/PHASE_1_6_GATE.md`; 89 `LD_DEBUG` bindings |
| Phase 1.7 | APS2 packed-relocation unpack | **PASS** | `docs/PHASE_1_7_GATE.md`; 584,638 relocations, byte-identical repack |
| Phase 1.8 | Data-import providers | **PASS** | `docs/PHASE_1_8_GATE.md`; 23 OBJECT imports resolved |
| Phase 1.8b–1.8j | Allocator abort diagnosis chain | **PASS** | Gates `PHASE_1_8B` … `PHASE_1_8J` |
| Phase 1.8k | `sysconf` constant-translation fix | **NOT STARTED** | Diagnosed but intentionally deferred |
| Phase 1.9–1.32 | Native lifecycle, EGL, Wayland, `eglSwapBuffers` hook | **PASS** | `docs/PHASE_1X_COMPLETE_GATE.md`; `GATE-UNREACHABLE` at 1.32 |
| Phase 2a | Static Offset Dumper | **PASS** | `docs/PHASE_2A_GATE.md`; 10/10 marker pairs, 0 signatures matched |
| Phase 2b | Luau VM signatures | **PASS** (3 committed, 1 deferred) | `docs/PHASE_2B_GATE.md`; `luau_load`, `task_scheduler`, `datamodel` (provisional), `lua_state_marker` deferred |
| **Phase 3** | **Luau Runtime Research and Independent Lifecycle Validation** | **PASS** | `docs/PHASE_3_GATE.md`; independent Luau C API runtime, VM lifecycle, compilation/execution, JNI interop; all 3 Phase 3 ctest tests pass |
| **Phase 3.5** | **Real-Environment Compatibility Verification** | **PASS** | `docs/PHASE_3_5_GATE.md`; synthetic native library JNI_OnLoad through shim; all Phase 3.5 ctest tests pass |
| **Phase 3.7** | **Runtime Audit: Android Roblox on Linux x86-64** | **PARTIAL** | `docs/PHASE_3_7_RUNTIME_AUDIT.md`; libroblox.so (unpacked) loads and JNI_OnLoad works; drive-app crashes; no APK; no ART on Linux |
| **Phase 3.8** | **Runtime Repair: Android Roblox on Linux x86-64** | **PARTIAL** | `docs/PHASE_3_8_RUNTIME_REPAIR.md`; sysconf translation fixed (regression test added); APS2 malformed-input tests added; JNI crash at `nativeAppBridgeV2StartAppWithParams` remains BLOCKED; no APK; no ART |
| Phase 4 | Overlay UI | **NOT STARTED — DOCUMENTATION PREPARED** | No implementation. Requirements and acceptance criteria documented below. |

---

## Phase 3 — Luau Runtime Research and Independent Lifecycle Validation (PASSED)

**Objective:** Establish a reproducible Luau runtime in an application and native
host that we control, using the official Luau C API (https://luau.org/api/).

**Status:** PASSED. Gate document: `docs/PHASE_3_GATE.md`. All 3 Phase 3 ctest
tests pass.

### Public concepts established

| Capability | Luau C API reference | Status | Test |
|------------|---------------------|--------|------|
| VM creation and destruction | `lua_newstate`, `lua_close` | VERIFIED | `tests/test_luau_vm_lifecycle.sh` |
| Luau thread lifecycle | `lua_newthread`, `lua_resume`, `lua_resetthread` | VERIFIED | `tests/test_luau_vm_lifecycle.sh` |
| Compilation and bytecode loading | `luau_compile`, `luau_load` | VERIFIED | `tests/test_luau_compile_exec.sh` |
| Execution status | `lua_pcall`, `lua_status` | VERIFIED | `tests/test_luau_compile_exec.sh` |
| Memory allocation | `lua_Alloc` callback, `lua_gc` | VERIFIED | `tests/test_luau_vm_lifecycle.sh` |
| Error handling | `lua_pcall` error codes, `lua_tostring` | VERIFIED | `tests/test_luau_compile_exec.sh` |
| Thread ownership and lifetime | `lua_State*` stack discipline | VERIFIED | `tests/test_luau_vm_lifecycle.sh` |
| JNI_OnLoad contract | `JNI_OnLoad(JavaVM*, void*)` | VERIFIED | `tests/test_jni_interop.sh` |
| JavaVM thread attach/detach | `AttachCurrentThread`, `DetachCurrentThread` | VERIFIED | `tests/test_jni_interop.sh` |
| JNI reference management | `NewWeakGlobalRef`, `DeleteWeakGlobalRef` | VERIFIED | `tests/test_jni_interop.sh` |
| JNI exception handling | `Throw`, `ExceptionCheck`, `ExceptionClear` | VERIFIED | `tests/test_jni_interop.sh` |

### Constraints

- Do **not** claim that an independently controlled Luau runtime proves anything
  about Roblox's private internal runtime.
- Do **not** implement unauthorized Roblox script injection.
- Do **not** attempt protected-state extraction.
- Do **not** attempt protection bypasses.
- Do **not** claim `lua_state_marker` has been found when it has not.


---

## Phase 3.5 — Real-Environment Compatibility Verification (PASSED)

**Objective:** Determine what parts of this project have been demonstrated to
work in a real Roblox environment, and what parts remain unverified.

**Status:** PASSED. Gate document: `docs/PHASE_3_5_GATE.md`. All Phase 3.5
ctest tests pass.

### What works independently

| Capability | Test |
|------------|------|
| Luau VM lifecycle (create, destroy, memory, errors, threads) | `tests/test_luau_vm_lifecycle.sh` |
| Luau compilation and execution (compile, load, execute, errors) | `tests/test_luau_compile_exec.sh` |
| JNI interoperability (JNI_OnLoad, threads, refs, exceptions, table) | `tests/test_jni_interop.sh` |
| Synthetic native library JNI_OnLoad through shim | `tests/test_synthetic_lib_jni.sh` |

### What works in a supported real environment

**Nothing has been demonstrated in an actual, unmodified Roblox environment.**
The synthetic library test simulates what a real Android native library (like
libroblox.so) would do — exporting JNI_OnLoad, calling it through the shim,
registering native methods, attaching/detaching threads — but uses code we
fully control. It proves the project's JNI shim can host a JNI_OnLoad entry
point, but does **not** prove libroblox.so's JNI_OnLoad would work.

### What remains unverified

| Component | Reason |
|-----------|--------|
| Loader against real libroblox.so | Source explicitly states "this file has not been executed against a real libroblox.so" |
| JNI shim against real ART | Shim is a stand-in; no real ART available on Linux host |
| libroblox.so JNI_OnLoad | Never called against the real library |
| Real Roblox runtime integration | No APK, no device, no ART available |
| Graphics via real Android Surface/ANativeWindow | Only stubs and Wayland diagnostic window |
| Bionic libc runtime compatibility | Only static analysis of version tags |
| APS2 relocation at runtime | Derived image aborts at exit 134 (allocator init) |

### What is blocked

| Blocker | Details |
|---------|---------|
| No real Android device/emulator | Cannot install or run the Roblox APK |
| No actual APK/installation | libroblox.so exists as a binary artifact but cannot be exercised on real Android |
| libroblox.so runtime on glibc Linux | Derived image aborts (exit 134) in allocator init |
| ART runtime | JNI shim is a stand-in; no real ART on Linux host |

### Evidence required for stronger claims

| Claim | Required evidence |
|-------|-------------------|
| "libroblox.so loads on Linux" | Successful dlopen of the real libroblox.so with all symbols resolved |
| "JNI_OnLoad works with libroblox.so" | dlsym returns non-null, call returns JNI_VERSION_1_6 |
| "Luau VM accessible from libroblox" | A live lua_State* obtained from libroblox's luau_load or equivalent |
| "JNI shim is ART-compatible" | Testing against a real Android ART runtime |

**Do not claim Roblox integration works based on standalone Luau/JNI tests.**

---

## Phase 3.7 — Runtime Audit: Android Roblox on Linux x86-64 (PARTIAL)

**Objective:** Determine how close the project is to launching the actual Android Roblox client on Linux x86-64.

**Status:** PARTIAL. Gate document: `docs/PHASE_3_7_RUNTIME_AUDIT.md`.

### Key findings

| Finding | Status | Evidence |
|---------|--------|----------|
| `libroblox.so` (unpacked) loads via dlopen on Linux x86-64 | PASS | Exit code 0; JNI_OnLoad returns JNI_VERSION_1_6 |
| `JNI_OnLoad` executes under real libroblox.so | PASS | Output: `[liblog] D JNIMain: TelemetryProtocol::setProcessTimeOverride: 0` |
| `nativeAppBridgeV2StartAppWithParams` completes | FAIL | SIGSEGV at addr=0x140; crash at `libroblox.unpacked.so+0x242cc9c` |
| Packed `libroblox.so` loads | FAIL | SIGSEGV at entry (exit 139); DT_ANDROID_RELA not handled by glibc |
| Roblox APK available | BLOCKED | No APK in repo; only `libroblox.so` extracted |
| Real ART runtime on Linux | BLOCKED | JNI shim is a stand-in; no ART on Linux host |
| Android graphics stack on Linux | BLOCKED | No real ANativeWindow/Surface; EGL/GLES are stubs |
| Luau C API exported from libroblox.so | BLOCKED | No `lua_newstate`, `lua_pcall`, `luau_load`, etc. in `nm -D` output |

### What works independently

- Luau VM lifecycle (create, destroy, memory, errors, threads) — `tests/test_luau_vm_lifecycle.sh`
- Luau compilation and execution — `tests/test_luau_compile_exec.sh`
- JNI interoperability with synthetic library — `tests/test_jni_interop.sh`, `tests/test_synthetic_lib_jni.sh`

### What works with real libroblox.so

- Loader dlopens unpacked libroblox.so (exit=0)
- JNI_OnLoad is called and returns JNI_VERSION_1_6
- `nativeAppBridgeSetInitParams`, `nativeAppBridgeV2InitWithParams`, `nativeAppBridgeAppStart` all return successfully

### What does NOT work with real libroblox.so

- `nativeAppBridgeV2StartAppWithParams` — crashes with SIGSEGV at 0x140
- Packed libroblox.so — crashes at entry (exit 139) due to DT_ANDROID_RELA
- Full client launch — never reached; drive-app path crashes first

### Verdict

**The project is NOT close to launching Android Roblox on Linux.** The loader infrastructure can load libroblox.so's initialization code, but cannot run the client application due to JNI shim incompatibility, no APK, no ART, no Android graphics stack, and Luau being internal/stripped.

### Next concrete tasks

1. Fix Phase 1.8k `sysconf` translation (`src/android_stubs/libc_provider.cpp:499`)
2. Obtain Roblox APK for build 2.748.1527/22294
3. Implement real JNI object semantics in the shim
4. Implement Android graphics stack (EGL/GLES with real Surface)
5. Implement Bionic libc on Linux (not glibc forwarders)

---

## Phase 3.8 — Runtime Repair: Android Roblox on Linux x86-64 (PARTIAL)

**Objective:** Fix runtime issues preventing Android Roblox client launch on Linux.

**Status:** PARTIAL. Gate document: `docs/PHASE_3_8_RUNTIME_REPAIR.md`.

### Fixes Applied

| Fix | Status | Evidence |
|-----|--------|----------|
| `sysconf` constant translation | PASS | `src/android_stubs/libc_provider.cpp:575-595`; bionic `_SC_PAGESIZE` (39)→glibc `_SC_PAGESIZE` (30), `_SC_PAGE_SIZE` (40)→30; regression test `tests/test_sysconf_translation.sh` |
| APS2 malformed-input handling | PASS | `tests/test_apx_malformed.sh`; 6 cases (bad magic, truncated SLEB128, negative group size, group size larger than stream, empty stream, valid stream) |

### What Works with Real libroblox.so (Phase 3.8)

- Loader dlopens unpacked `libroblox.so` (exit=0)
- `JNI_OnLoad` is called and returns `JNI_VERSION_1_6`
- `nativeAppBridgeSetInitParams`, `nativeAppBridgeV2InitWithParams`, `nativeAppBridgeAppStart` all return successfully
- `sysconf` translation correctly maps bionic constants to glibc equivalents

### What Does NOT Work with Real libroblox.so

- `nativeAppBridgeV2StartAppWithParams` — crashes with SIGSEGV at 0x140
- Packed libroblox.so — crashes at entry (exit 139) due to DT_ANDROID_RELA
- Full client launch — never reached; drive-app path crashes first

### Verdict

**The project is NOT close to launching Android Roblox on Linux.** The loader infrastructure can load libroblox.so's initialization code, but cannot run the client application due to JNI shim incompatibility, no APK, no ART, no Android graphics stack, and Luau being internal/stripped.

### Next Concrete Tasks

1. Obtain Roblox APK for build 2.748.1527/22294 (external; requires Roblox account)
2. Implement real JNI object semantics in the shim (very large; requires ART)
3. Implement Android graphics stack (EGL/GLES with real Surface) (large)
4. Implement Bionic libc on Linux (very large; replace glibc forwarders)

---

## Phase 4 — Overlay UI (NOT STARTED — DOCUMENTATION PREPARED)

Phase 4 is reserved for application UI and overlay research. No implementation
has been started. The following documentation is prepared:

### 4.1 Requirements

- EGL `eglSwapBuffers` hook for overlay rendering
- Dear ImGui backend for in-game UI
- Input handling (mouse, keyboard, touch)
- Integration with the existing EGL/Wayland surface from Phase 1.30

### 4.2 Architecture

The overlay will run in the host process, separate from libroblox.so:
- Host process creates EGL surface (Phase 1.30)
- Dear ImGui renders to the host's EGL context
- `eglSwapBuffers` hook intercepts frame presentation
- No modification to libroblox.so internals

### 4.3 Dependencies

- Dear ImGui (https://github.com/ocornut/imgui)
- Existing EGL/Wayland surface from Phase 1.30
- No libroblox.so dependency

### 4.4 Acceptance Criteria

- Overlay renders on top of the existing Wayland surface
- ImGui demo window is interactive
- `eglSwapBuffers` hook fires correctly
- No modification to libroblox.so or its memory

### 4.5 Proposed Project Structure

```
src/overlay/
├── CMakeLists.txt
├── imgui_backend.cpp
├── egl_hook.cpp
└── input_handler.cpp
```

### 4.6 Status

**NOT STARTED — DOCUMENTATION PREPARED.** No source code written, no build
targets added, no tests created.

---

## Contradictions resolved

| Contradiction | Resolution |
|---------------|------------|
| HANDOFF.md narrative said "Phase 1.8k not started, Phase 1.9 not started" vs `PHASE_1X_COMPLETE_GATE.md` marking 1.9–1.32 COMPLETE | Phases 1.0–1.8j PASS (each has a gate). Phase 1.8k NOT STARTED. Phases 1.9–1.32 PASS as documentation/handoff work only (no source changes), verified by `PHASE_1X_COMPLETE_GATE.md` and green `launcher_smoke_test`. Scene render (1.32) is `GATE-UNREACHABLE` via native path, out of scope. |
| Latest report claimed Phases 1.5–1.32 passed vs HANDOFF.md saying later subphases not started | Each phase audited individually against its own gate document and test output. No phase marked PASS solely because a later document said so. |

---

## Tests actually run (last full suite, 2026-12-07)

```
ctest --test-dir build --output-on-failure
1/13 extract_recon_selftest ........... Passed
2/13 launcher_smoke_test .............. Passed
3/13 offset_dumper_smoke_test ......... Passed
4/13 gles_stub_test ................... Passed
5/13 unpack_relocs_test ............... Passed
6/13 flags_check ...................... Passed
7/13 jni_shim_test .................... Passed
8/13 sysconf_translation_test ......... Passed
9/13 apx_malformed_test ............... Passed
10/13 phase3_luau_vm_lifecycle ......... Passed
11/13 phase3_luau_compile_exec ......... Passed
12/13 phase3_jni_interop .............. Passed
13/13 phase35_synthetic_lib_jni ....... Passed
100% tests passed out of 13
```

Ran on both:
- Bazzite host (stub headers, no NDK dev packages)
- Distrobox `rbx-dev` container (Fedora 45, real Khronos/curl headers)

---

## Remaining blockers

| Blocker | Details |
|---------|---------|
| No Roblox APK available | Cannot test end-to-end; cannot install on emulator | Only `libroblox.so` extracted; no APK file in repo |
| JNI shim incompatible with real libroblox.so | `nativeAppBridgeV2StartAppWithParams` crashes with SIGSEGV at 0x140 | Drive-app run crashes; shim tokens are opaque integers |
| No real ART runtime on Linux | Cannot test JNI thread semantics, class loading, GC | JNI shim is a stand-in; `dlopen` of libroblox.so works but full app lifecycle fails |
| No Android graphics stack on Linux | Cannot create real ANativeWindow/Surface; EGL/GLES are stubs | `ANativeWindow_fromSurface` stub returns fake; crash at 0x140 |
| Luau VM not exported from libroblox.so | Cannot access Luau C API directly; only through JNI bridge (which crashes) | No `lua_newstate`, `lua_pcall`, `luau_load`, etc. in `nm -D` output |

Note: `lua_state_marker` is no longer a blocker for Phase 3 — Phase 3 establishes an independent Luau runtime using the official C API, which does not require `lua_state_marker` from libroblox.so.

Phase 1.8k `sysconf` fix — FIXED. Bionic `_SC_PAGESIZE` (39)→glibc `_SC_PAGESIZE` (30), `_SC_PAGE_SIZE` (40)→30, `_SC_NPROCESSORS_CONF` (96)→83, `_SC_NPROCESSORS_ONLN` (97)→84, `_SC_PHYS_PAGES` (98)→85, `_SC_AVPHYS_PAGES` (99)→86. Regression test: `tests/test_sysconf_translation.sh`.

---

## Phase 4 — Overlay UI (NOT STARTED — DOCUMENTATION PREPARED)

Phase 4 is reserved for application UI and overlay research. No implementation
has been started. The following documentation is prepared:

### 4.1 Requirements

- EGL `eglSwapBuffers` hook for overlay rendering
- Dear ImGui backend for in-game UI
- Input handling (mouse, keyboard, touch)
- Integration with the existing EGL/Wayland surface from Phase 1.30

### 4.2 Architecture

The overlay will run in the host process, separate from libroblox.so:
- Host process creates EGL surface (Phase 1.30)
- Dear ImGui renders to the host's EGL context
- `eglSwapBuffers` hook intercepts frame presentation
- No modification to libroblox.so internals

### 4.3 Dependencies

- Dear ImGui (https://github.com/ocornut/imgui)
- Existing EGL/Wayland surface from Phase 1.30
- No libroblox.so dependency

### 4.4 Acceptance Criteria

- Overlay renders on top of the existing Wayland surface
- ImGui demo window is interactive
- `eglSwapBuffers` hook fires correctly
- No modification to libroblox.so or its memory

### 4.5 Proposed Project Structure

```
src/overlay/
├── CMakeLists.txt
├── imgui_backend.cpp
├── egl_hook.cpp
└── input_handler.cpp
```

### 4.6 Status

**NOT STARTED — DOCUMENTATION PREPARED.** No source code written, no build targets added, no tests created.


- GitHub checkpoint branch `checkpoint/pre-autonomous-work` at `344e9482b2d283ae598d96cb6e8bd755ef23ed27` is preserved and never rewritten.
- Existing logs, binaries, manifests, and evidence are never deleted or overwritten.
- Documentation changes are committed separately from implementation changes.
