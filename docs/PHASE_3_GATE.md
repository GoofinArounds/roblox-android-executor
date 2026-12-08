# Phase 3 Gate — Luau Runtime Research and Independent Lifecycle Validation

**Status:** PASSED

**Verdict: `3 PASSED`.** All Phase 3 sub-phases (3A through 3F) implemented,
built, tested, and committed. All 10 ctest tests pass (7 existing + 3 Phase 3).

---

## 1. Scope

Phase 3 establishes a **reproducible Luau runtime in an application and native
host that we control**, using the official Luau C API
(https://luau.org/api/). This phase is entirely within the independent testing
scope:

- No interaction with libroblox.so or Roblox's private runtime.
- No unauthorized Roblox script injection.
- No protected-state extraction.
- No protection bypasses.
- Does **not** prove anything about Roblox's internal VM lifecycle or protected
  runtime behavior.

---

## 2. Implementation Summary

### 3A — Luau Environment

| Property | Value |
|----------|-------|
| Source | `src/third_party/luau/` |
| Git revision | `5d0e79e61d11ac01888802afabf2476d4e18a0f4` |
| Commit subject | "Sync to upstream/release/749 (#3181)" |
| License | MIT (see `src/third_party/luau/LICENSE.txt`) |
| Build configuration | `LUA_EXTERN_C=ON` (longjmp error handling, extern "C" API) |
| | `LUAU_BUILD_CLI=OFF` |
| | `LUAU_BUILD_TESTS=OFF` |
| | `LUAU_BUILD_WEB=OFF` |
| | `LUAU_WERROR=OFF` |
| | `CMAKE_BUILD_TYPE=Release` |
| Compiler | host gcc 16.2.1 |
| Build commands | `cmake -S . -B build -DLUAU_EXTERN_C=ON` |
| | `cmake --build build -j$(nproc)` |

Luau is built as static libraries (`Luau.VM`, `Luau.Compiler`, `Luau.Bytecode`,
`Luau.CodeGen`, `Luau.Common`) and linked into test executables.

### 3B — VM Lifecycle Tests

**File:** `src/phase3/vm_lifecycle.cpp`
**Test:** `phase3_luau_vm_lifecycle`

| Capability | API | Status |
|------------|-----|--------|
| VM creation | `lua_newstate` | VERIFIED |
| VM destruction | `lua_close` | VERIFIED |
| Main thread identity | `lua_mainthread` | VERIFIED |
| Memory allocation tracking | custom `lua_Alloc` | VERIFIED |
| Memory cleanup | `lua_gc(LUA_GCCOLLECT)` | VERIFIED |
| Memory statistics | `lua_totalbytes` | VERIFIED |
| Error handling | `lua_pcall`, `lua_error` | VERIFIED |
| Thread creation | `lua_newthread` | VERIFIED |
| Thread status | `lua_status`, `lua_costatus` | VERIFIED |
| Thread reset | `lua_resetthread`, `lua_isthreadreset` | VERIFIED |
| Repeated create/destroy | 10 iterations | VERIFIED |
| Allocator failure injection | custom allocator fail-after-N | VERIFIED |

### 3C — Compilation and Execution Tests

**File:** `src/phase3/compile_exec.cpp`
**Test:** `phase3_luau_compile_exec`

| Capability | API | Status |
|------------|-----|--------|
| Source compilation | `luau_compile` | VERIFIED |
| Bytecode loading | `luau_load` | VERIFIED |
| Execution | `lua_pcall` | VERIFIED |
| Lazy compilation | `luau_loadlazy` | VERIFIED |
| Invalid input (syntax errors) | `luau_compile` + `luau_load` | VERIFIED |
| Runtime errors | `lua_pcall` returns non-OK | VERIFIED |
| Multiple chunks in one VM | repeated `luau_load`/`lua_pcall` | VERIFIED |
| Environment parameter | `luau_load(L, ..., env_index)` | VERIFIED |
| Global registration | `lua_setglobal`, `lua_pushcfunction` | VERIFIED |
| Result retrieval | `lua_tonumber`, `lua_isnumber` | VERIFIED |

**Key finding:** `luau_load` loads **bytecode only**. Source code must first be
compiled with `luau_compile` (from `luacode.h`). Source passed directly to
`luau_load` returns non-OK (rc=1).

### 3D — JNI Interoperability Tests

**File:** `src/phase3/jni_interop.cpp`
**Test:** `phase3_jni_interop`

| Capability | Status |
|------------|--------|
| JNI_OnLoad contract (GetVersion, GetJavaVM) | VERIFIED |
| JavaVM AttachCurrentThread / DetachCurrentThread | VERIFIED |
| JavaVM AttachCurrentThreadAsDaemon | VERIFIED |
| JNIEnv thread-local ownership | VERIFIED |
| Class token interning (FindClass) | VERIFIED |
| String interning (NewStringUTF/GetStringUTFChars) | VERIFIED |
| Weak global ref allocation (NewWeakGlobalRef) | VERIFIED |
| Exception state machine (Throw/Check/Clear) | VERIFIED |
| Object identity (IsSameObject) | VERIFIED |
| Method/field ID interning (GetMethodID/GetFieldID) | VERIFIED |
| JNI function table completeness (229 slots, slots 4-232 populated) | VERIFIED |
| Luau + JNI coexistence in same process | VERIFIED |

**Limitation:** This test uses the project's JNI shim (`src/jni_shim/`), which
is a host stand-in without a real ART runtime. It verifies JNI contracts using
code we control, not complete ART compatibility.

### 3E — Linux Integration

Phase 3 is integrated with the project's CMake build system:

- `src/CMakeLists.txt` adds `add_subdirectory(phase3)`
- `src/phase3/CMakeLists.txt` builds Luau and registers test targets
- Tests registered with CTest (`include(CTest)` + `add_test`)
- Test shell scripts follow the existing pattern (`tests/test_*.sh`)
- `tests/flags_check.sh` excludes vendored Luau third-party code from warning
  flag policy

Build verified on:
- Bazzite/Fedora Atomic host (stub headers, no NDK dev packages)
- Distrobox `rbx-dev` container (Fedora 45, real Khronos/curl headers)

### 3F — Final Verification

This document. All requirements verified by executable tests.

---

## 3. Architecture

```
Phase 3 test architecture:

+-----------------------------------------------------------+
| Project CMake (top-level)                                 |
|   include(CTest)                                          |
|   add_subdirectory(src)                                   |
+-----------------------------------------------------------+
                         |
+-----------------------------------------------------------+
| src/CMakeLists.txt                                        |
|   add_subdirectory(phase3)                                |
+-----------------------------------------------------------+
                         |
+-----------------------------------------------------------+
| src/phase3/CMakeLists.txt                                 |
|   add_subdirectory(third_party/luau)  <- builds Luau      |
|   add_executable(test_luau_vm_lifecycle)                  |
|   add_executable(test_luau_compile_exec)                  |
|   add_executable(test_jni_interop)                        |
|   add_test(...) x3                                        |
+-----------------------------------------------------------+
                         |
+-----------------------------------------------------------+
| src/third_party/luau/                                     |
|   VM/include/lua.h        <- public Luau C API            |
|   Compiler/include/luacode.h  <- luau_compile             |
|   VM/src/*                <- VM implementation            |
|   Compiler/src/*          <- compiler implementation      |
+-----------------------------------------------------------+
                         |
+-----------------------------------------------------------+
| src/jni_shim/                                           |
|   jni_shim.cpp/h            <- JNI stand-in               |
|   jni/jni.h                 <- JNI header stand-in        |
+-----------------------------------------------------------+
```

No dependency on `libroblox.so`, `recon/`, or any Roblox artifacts.

---

## 4. Build Instructions

```bash
cd /var/home/xvolfic/roblox-android-executor

# Configure (LUA_EXTERN_C=ON is required for longjmp error handling)
cmake -S . -B build -DLUAU_EXTERN_C=ON

# Build
cmake --build build -j$(nproc)

# Run Phase 3 tests
ctest --test-dir build -R phase3 --output-on-failure

# Or run all tests
ctest --test-dir build --output-on-failure
```

---

## 5. Test Instructions

```bash
# Phase 3B: VM lifecycle
bash tests/test_luau_vm_lifecycle.sh

# Phase 3C: Compilation and execution
bash tests/test_luau_compile_exec.sh

# Phase 3D: JNI interoperability
bash tests/test_jni_interop.sh
```

---

## 6. Exact Test Results

All 10 ctest tests pass:

```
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

Ran on:
- Bazzite/Fedora Atomic host (gcc 16.2.1, cmake 4.5.1, stub headers)
- Distrobox `rbx-dev` container (Fedora 45, gcc 16.2.1, cmake 4.5.1, real headers)

---

## 7. Known Limitations

| Limitation | Details |
|------------|---------|
| JNI shim is not ART | Phase 3D tests JNI contracts using the project's shim, not a real Android ART runtime. Complete ART compatibility is NOT established. |
| `luau_load` loads bytecode only | Source must be compiled with `luau_compile` before loading. `luau_load` with source returns non-OK. |
| No proof about Roblox internals | Tests establish Luau C API behavior in an independent runtime only. No claims about Roblox's private VM. |
| Luau built with LUA_EXTERN_C | Uses longjmp error handling instead of C++ exceptions. Different from default Luau build. |

---

## 8. Reproducible Evidence

| Artifact | Location |
|----------|----------|
| Luau source | `src/third_party/luau/` (git 5d0e79e) |
| VM lifecycle test | `src/phase3/vm_lifecycle.cpp` |
| Compile/exec test | `src/phase3/compile_exec.cpp` |
| JNI interop test | `src/phase3/jni_interop.cpp` |
| Test scripts | `tests/test_luau_vm_lifecycle.sh` |
| | `tests/test_luau_compile_exec.sh` |
| | `tests/test_jni_interop.sh` |
| CMake integration | `src/phase3/CMakeLists.txt` |
| Gate document | `docs/PHASE_3_GATE.md` (this file) |
| Git commit | `c20a008` (work/phase-3-investigation) |

---

## 9. Git Provenance

- Checkpoint branch: `checkpoint/pre-autonomous-work` at `344e9482b2d283ae598d96cb6e8bd755ef23ed27` (preserved)
- Working branch: `work/phase-3-investigation` at `c20a008`
- Remote: `github.com:GoofinArounds/roblox-android-executor`

---

## 10. GATE

- [x] Luau source built from git revision 5d0e79e
- [x] Phase 3B VM lifecycle tests pass (creation, destruction, memory, errors, threads)
- [x] Phase 3C compilation/execution tests pass (compile, load, execute, errors)
- [x] Phase 3D JNI interop tests pass (JNI_OnLoad, threads, refs, exceptions)
- [x] Phase 3E Linux integration (CMake, CTest, build on both environments)
- [x] All 10 ctest tests pass
- [x] Phase 3 constraints honored (no script injection, no state extraction, no bypasses)
- [x] Gate document complete

**Verdict: `3 PASSED`.**
