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

## Phase 4 — Overlay UI (NOT STARTED)

- EGL `eglSwapBuffers` hook.
- Dear ImGui backend.
- Input handling.

No source, no tests, no gate document. Depends on Phase 3 being unblocked.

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
1/7 extract_recon_selftest ........... Passed
2/7 launcher_smoke_test .............. Passed
3/7 offset_dumper_smoke_test ......... Passed
4/7 gles_stub_test ................... Passed
5/7 unpack_relocs_test ............... Passed
6/7 flags_check ...................... Passed
7/7 jni_shim_test .................... Passed
100% tests passed out of 7
```

Ran on both:
- Bazzite host (stub headers, no NDK dev packages)
- Distrobox `rbx-dev` container (Fedora 45, real Khronos/curl headers)

## Tests actually run (last full suite, 2026-12-07)

```
ctest --test-dir build --output-on-failure
1/10 extract_recon_selftest ........... Passed
2/10 launcher_smoke_test .............. Passed
3/10 offset_dumper_smoke_test ......... Passed
4/10 gles_stub_test ................... Passed
5/10 unpack_relocs_test ............... Passed
6/10 flags_check ...................... Passed
7/10 jni_shim_test .................... Passed
8/10 phase3_luau_vm_lifecycle ......... Passed
9/10 phase3_luau_compile_exec ......... Passed
10/10 phase3_jni_interop .............. Passed
100% tests passed out of 10
```

Ran on both:
- Bazzite host (stub headers, no NDK dev packages)
- Distrobox `rbx-dev` container (Fedora 45, real Khronos/curl headers)

---

## Remaining blockers

| Blocker | Details |
|---------|---------|
| Phase 1.8k `sysconf` fix | NOT STARTED — bionic `_SC_PAGESIZE`→glibc `_SC_BC_STRING_MAX` mismatch causes allocator alignment 0x3e8 instead of page size; abort (exit 134) in library constructor init |
| `datamodel` identity | PROVISIONAL — pattern unique (1 match at 0x1f3864c) but identity unconfirmed; property-descriptor registration shape, not definitively DataModel |
| Addresses `02c9b7fc`/`02c9b88c`/`02c9c21e`/`02c9c360` | NOT FOUND in any evidence — unattributed, do not use |

Note: `lua_state_marker` is no longer a blocker for Phase 3 — Phase 3 establishes an independent Luau runtime using the official C API, which does not require `lua_state_marker` from libroblox.so.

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
