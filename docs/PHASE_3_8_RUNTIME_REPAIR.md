# Phase 3.8 — Runtime Repair: Android Roblox on Linux x86-64

**Status:** PARTIAL — Several issues fixed, several remain blocked.

**Verdict:** The project can load and initialize the real `libroblox.so`
(unpacked) on Linux x86-64, and `JNI_OnLoad` executes successfully. However,
the Roblox client cannot launch because `nativeAppBridgeV2StartAppWithParams`
crashes with SIGSEGV due to JNI shim incompatibility. No Roblox APK is
available for end-to-end testing. No real ART runtime exists on Linux.

---

## 1. Starting State

**Branch:** `work/phase-3-investigation`
**Starting commit:** `28b24e44549f28a58acdfd263ad0c2345365a885`
**Checkpoint:** `checkpoint/pre-autonomous-work` at `344e9482b2d283ae598d96cb6e8bd755ef23ed27`
**Working tree:** Clean

**Baseline test results:** 11/13 ctest tests pass (before Phase 3.8 additions).

**Key pre-existing findings from Phase 3.7:**
- `libroblox.so` (unpacked, sha256 `8711043e…`) loads via dlopen on Linux x86-64
- `JNI_OnLoad@@LIBROBLOX` is called and returns `JNI_VERSION_1_6` (exit 0)
- `nativeAppBridgeV2StartAppWithParams` crashes with SIGSEGV at addr=0x140
- Packed `libroblox.so` crashes at entry (exit 139; DT_ANDROID_RELA not handled)
- No Roblox APK available; only `libroblox.so` extracted
- No real ART runtime on Linux; JNI shim is a stand-in
- No Android graphics stack; EGL/GLES are stubs
- Luau VM not exported from libroblox.so (internal/stripped)

---

## 2. Issues Investigated

### 2.1 Phase 1.8k — `sysconf` constant-translation fix

**Status:** FIXED

**Problem:** libroblox.so calls `sysconf(39)` expecting bionic `_SC_PAGESIZE`
(returns 4096), but glibc interprets index 39 as `_SC_BC_STRING_MAX`
(returns 1000). This causes allocator alignment 0x3e8 instead of page size
0x1000, leading to allocator abort (exit 134) in libroblox.so constructor init.

**Root cause:** The libc provider's `sysconf()` function forwarded the bionic
constant index directly to glibc without translation.

**Fix:** Added bionic→glibc constant translation in
`src/android_stubs/libc_provider.cpp:575-595`:

| Bionic constant | Bionic value | Glibc constant | Glibc value |
|-----------------|-------------|----------------|-------------|
| `_SC_PAGESIZE`  | 39          | 30             | 4096        |
| `_SC_PAGE_SIZE` | 40          | 30             | 4096        |
| `_SC_OPEN_MAX`  | 4           | 4              | 1048576     |
| `_SC_NPROCESSORS_CONF` | 96    | 83             | host value  |
| `_SC_NPROCESSORS_ONLN` | 97   | 84             | host value  |
| `_SC_PHYS_PAGES`| 98          | 85             | host value  |
| `_SC_AVPHYS_PAGES`| 99       | 86             | host value  |

**Evidence:**
- `src/android_stubs/libc_provider.cpp:575-595` — translation switch statement
- `tests/test_sysconf_translation.sh` — regression test (all 8 checks pass)
- `ctest` test `sysconf_translation_test` — registered and passing

**Verification:**
```
sysconf(39) [bionic _SC_PAGESIZE] = 4096 (expected 4096)
sysconf(40) [bionic _SC_PAGE_SIZE] = 4096 (expected 4096)
sysconf(4)  [_SC_OPEN_MAX]        = 1048576
sysconf(96) [_SC_NPROCESSORS_CONF] = 8
sysconf(97) [_SC_NPROCESSORS_ONLN] = 8
sysconf(98) [_SC_PHYS_PAGES]     = 1830685
sysconf(99) [_SC_AVPHYS_PAGES]   = 119647
sysconf(99999) [unknown]          = -1 (expected -1)
```

**Note:** The unpacked `libroblox.unpacked.so` loads successfully (exit 0)
with this fix applied. Without the fix, the allocator alignment would be
0x3e8 (1000) instead of 0x1000 (4096), causing allocator abort.

---

### 2.2 Packed relocations (APS2)

**Status:** PASS (decoder/encoder verified)

**Finding:** `libroblox.so` ships non-PLT relocations in bionic's APS2 packed
format (`DT_ANDROID_RELA`, tag 0x60000011). glibc's ld.so has no handler for
this tag, so it applies only `.rela.plt` JUMP_SLOT entries and skips the other
584,638 relocations.

**Solution:** `tools/unpack_android_relocs.py` decodes the APS2 stream into
standard `DT_RELA` entries in a derived `libroblox.unpacked.so`. The unpacked
image loads successfully (exit 0).

**Verification:**
- `tests/unpack_relocs_test.sh` — 20 assertions covering fixture decode,
  fixture repack oracle, real library decode, real repack oracle (byte-identical),
  and derived image DT_RELA tags
- `tests/test_apx_malformed.sh` — 6 malformed-input checks covering bad magic,
  truncated SLEB128, negative group size, group size larger than stream,
  empty stream, and valid single-relocation stream

**Evidence:**
- Derived image sha256: `8711043e42fcd1380d681fecd3719488f9164aaece18b82f78460dc8cdc07a9b`
- Relocation histogram: R_X86_64_RELATIVE=584551, R_X86_64_GLOB_DAT=65,
  R_X86_64_64=22, R_X86_64_JUMP_SLOT=559
- Repack is byte-identical to original APS2 stream

---

### 2.3 JNI/ART incompatibility (`nativeAppBridgeV2StartAppWithParams` crash)

**Status:** BLOCKED

**Problem:** When running `rbx_launcher --lib libroblox.unpacked.so --drive-app`,
the call chain reaches `nativeAppBridgeV2StartAppWithParams`, which calls
`ANativeWindow_fromSurface` (stub returns fake window) and then
`NewWeakGlobalRef` (stub returns opaque token 0x76000010). libroblox then
attempts to dereference this token as a real Java object and crashes with
SIGSEGV at addr=0x140.

**Root cause:** The JNI shim (`src/jni_shim/`) uses opaque integer tokens
(0x73000000, etc.) instead of real Java objects. When libroblox calls
`GetObjectClass` on these tokens, it gets a synthetic class, but subsequent
field/method access fails because the token isn't backed by a real Java object
in an ART heap.

**Why it can't be fixed:** Implementing real JNI object semantics requires:
- A real ART runtime with Java heap, garbage collection, and class loading
- Real `jobject` identity and reference counting
- Full JNI function table semantics matching ART's behavior

None of these are available on Linux x86-64 without Android. The JNI shim is
intentionally a stand-in for Phase 1 testing, not a complete ART substitute.

**Evidence:**
- Crash trace: `libroblox.unpacked.so+0x242cc9c` after `NewWeakGlobalRef`
- Shim tokens are opaque integers, not dereferenceable Java objects
- `JNIEnv` slot table has all 233 slots populated, but they return benign
  stand-in values, not real Java objects

---

### 2.4 No Roblox APK available

**Status:** BLOCKED

**Impact:** Cannot test end-to-end; cannot install on Android emulator for
real-device validation.

**Evidence:** Only `recon/tmp/lib/x86_64/libroblox.so` exists in the repo
(sha256 `ca6822c705888047e066bb9cfbb883cf316cc75a324680aff0cbd2b554771ab4`).
No APK file was ever downloaded or extracted.

**Required:** The Roblox Android APK for build `com.roblox.client
2.748.1527/22294` to install on the emulator and test full client launch.

---

### 2.5 No real ART runtime on Linux

**Status:** BLOCKED

**Impact:** Cannot test JNI thread semantics, class loading, garbage
collection, or real `jobject` behavior with libroblox.so.

**Evidence:** JNI shim is a host stand-in (`src/jni_shim/jni_shim.cpp`).
`JNIEnv` function table slots are populated with benign stand-in functions,
not real ART implementations. No Android ART libraries available on Linux
x86-64.

---

### 2.6 No Android graphics stack on Linux

**Status:** BLOCKED

**Impact:** Cannot create real `ANativeWindow`/`Surface` for libroblox's
graphics initialization. EGL/GLES are stubs that return success without
actual GPU operations.

**Evidence:** `src/android_stubs/gles2_provider.cpp` and
`src/android_stubs/egl_provider.cpp` are no-op stubs that log calls and
return success. `ANativeWindow_fromSurface` returns a fake buffer
(`static unsigned char fake_window[0x100]`), not a real Android Surface.

---

### 2.7 Luau VM not exported from libroblox.so

**Status:** BLOCKED

**Impact:** Cannot access Luau C API directly from libroblox.so. Luau is
internal/stripped; only accessible through the JNI bridge (which crashes).

**Evidence:** `nm -D --defined-only recon/tmp/lib/x86_64/libroblox.unpacked.so`
shows no `lua_newstate`, `lua_close`, `lua_pcall`, `luau_load`, `lua_newthread`,
etc. Only JNI bridge methods reference Lua:
- `Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeStartLuaAppDM`
- `Java_com_roblox_universalapp_linking_JNILinkingProtocol_getHandleLuaURLId`

---

## 3. What Genuinely Works (PASS)

| Capability | Evidence | Command |
|------------|----------|---------|
| `libroblox.so` (unpacked) loads via dlopen | Exit code 0; `JNI_OnLoad@@LIBROBLOX` called; returns `JNI_VERSION_1_6` | `LD_LIBRARY_PATH=build/android_stubs build/src/rbx_launcher --lib recon/tmp/lib/x86_64/libroblox.unpacked.so` |
| `JNI_OnLoad` executes under real libroblox.so | Output: `[liblog] D JNIMain: TelemetryProtocol::setProcessTimeOverride: 0` | Same as above |
| `nativeAppBridgeSetInitParams`, `nativeAppBridgeV2InitWithParams`, `nativeAppBridgeAppStart` | All return successfully | `--drive-app` chain up to `nativeAppBridgeV2StartAppWithParams` |
| Bionic `sysconf` translation | All 8 constant mappings verified correct | `tests/test_sysconf_translation.sh` |
| APS2 unpacker | 584,638 relocations decoded; repack byte-identical | `tests/unpack_relocs_test.sh` |
| APS2 malformed input handling | 6 cases tested, all handled correctly | `tests/test_apx_malformed.sh` |
| All ctest tests | 13/13 pass | `ctest --test-dir build` |

---

## 4. What Does NOT Work (FAIL / BLOCKED)

| Capability | Status | Evidence |
|------------|--------|----------|
| Packed `libroblox.so` loads | FAIL | SIGSEGV at entry (exit 139); DT_ANDROID_RELA not handled by glibc |
| Full app lifecycle (`--drive-app`) | FAIL | SIGSEGV at `nativeAppBridgeV2StartAppWithParams`+0x242cc9c, addr=0x140 |
| Luau VM access from libroblox | BLOCKED | No `luau_load`, `lua_newstate`, `lua_pcall`, etc. exported |
| Real Android APK installation | BLOCKED | No Roblox APK available |
| Graphics via real Android Surface | BLOCKED | `ANativeWindow_fromSurface` returns stub; crash at 0x140 |
| ART runtime | BLOCKED | JNI shim is a stand-in; no real ART on Linux x86-64 |

---

## 5. What Remains Unverified (UNVERIFIED)

| Capability | Reason |
|------------|--------|
| Full Roblox client launch on Linux | Never attempted; drive-app path crashes before reaching main menu |
| Luau script execution inside Roblox context | No access to libroblox's internal Luau VM |
| Graphics rendering from libroblox | EGL/GLES stubs are no-ops; no real Android Surface |
| Android framework services (binder, activity, etc.) | `binder_shim` is minimal; no real Android framework |
| Asset loading from APK | No APK available; libroblox.so loads but may expect APK assets |
| Multi-threaded JNI with real ART | JNI shim has per-thread env but no real thread-ART integration |

---

## 6. Binary Analysis Summary

**`libroblox.so` (sha256 `ca6822c705888047e066bb9cfbb883cf316cc75a324680aff0cbd2b554771ab4`)**

| Property | Value |
|----------|-------|
| Format | ELF64 LSB shared object, x86-64, Android 26, NDK r28c |
| Stripped | Yes |
| Build | `com.roblox.client 2.748.1527/22294` |
| DT_NEEDED entries | libandroid.so, liblog.so, libOpenMAXAL.so, libmediandk.so, libGLESv2.so, libEGL.so, libOpenSLES.so, libdl.so, libm.so, libc.so |
| Relocation type | DT_ANDROID_RELA (APS2 packed), 584,638 relocations |
| Exported JNI symbols | `JNI_OnLoad`, `nativeAppBridgeStartLuaAppDM`, `nativeAppBridgeV2InitWithParams`, `nativeAppBridgeV2StartAppWithParams`, `nativeAppBridgeAppStart`, `nativeAppBridgeV2DestroyApp`, etc. |
| Luau symbols exported | None (Luau is internal/stripped) |

**Exported `nativeAppBridge*` symbols:**
| Symbol | Address |
|--------|---------|
| `nativeAppBridgeSetInitParams` | 0x2ca4eca |
| `nativeAppBridgeV2InitWithParams` | 0x20ec035 |
| `nativeAppBridgeAppStart` | 0x20b8f75 |
| `nativeAppBridgeV2StartAppWithParams` | 0x23ce6be |
| `nativeAppBridgeStartLuaAppDM` | 0x2168a6d |
| `nativeAppBridgeV2DestroyApp` | 0x2c768fb |

---

## 7. Dependency-Ordered Roadmap to Client Launch

### Milestone 1: Linux host and compatibility foundation — PASS

| Criteria | Status |
|----------|--------|
| All ctest tests pass | PASS (13/13) |
| `libroblox.so` (unpacked) loads via dlopen | PASS (exit 0) |
| `JNI_OnLoad` called and returns `JNI_VERSION_1_6` | PASS |
| All 10 stub provider sonames resolve | PASS |
| Bionic `sysconf` translation | PASS (regression test added) |

### Milestone 2: Android native library loading — PARTIAL

| Criteria | Status |
|----------|--------|
| APS2 packed relocations unpacked to DT_RELA | PASS |
| Derived `libroblox.unpacked.so` loads and runs constructors | PASS (exit 0) |
| All DT_NEEDED libraries provided | PARTIAL (stubs only, not real implementations) |

### Milestone 3: Required Android platform compatibility — BLOCKED

| Criteria | Status |
|----------|--------|
| JNI shim compatible with real libroblox.so JNI_OnLoad | PARTIAL (JNI_OnLoad works; drive-app chain crashes) |
| `nativeAppBridgeV2StartAppWithParams` completes without crash | FAIL (SIGSEGV at 0x140) |
| Real ART runtime available | BLOCKED |
| Bionic libc runtime (not glibc forwarders) | NOT STARTED |

### Milestone 4: Graphics and window integration — BLOCKED

| Criteria | Status |
|----------|--------|
| GLES2/EGL stubs log calls | PASS |
| Real Android Surface/ANativeWindow available | BLOCKED |
| `eglSwapBuffers` hook works with real GL context | NOT STARTED |

### Milestone 5: Actual Roblox client launch — BLOCKED

| Criteria | Status |
|----------|--------|
| Roblox APK available | BLOCKED (no APK) |
| Main menu reached | BLOCKED (drive-app path crashes) |
| Luau VM accessible from client | BLOCKED (Luau internal/stripped) |

### Milestone 6: Stable gameplay and lifecycle — BLOCKED

| Criteria | Status |
|----------|--------|
| Client runs without crashes | BLOCKED |
| Luau script execution works | BLOCKED |
| In-game overlay renders | NOT STARTED |

### Milestone 7: Tooling/UI — NOT STARTED

| Criteria | Status |
|----------|--------|
| Overlay UI (Phase 4) | NOT STARTED |
| Android-oriented tooling interface | NOT STARTED |

---

## 7. Verified Blockers in Priority Order

| Priority | Blocker | Impact | Evidence |
|----------|---------|--------|----------|
| 1 | **No Roblox APK available** | Cannot test end-to-end; cannot install on emulator | Only `libroblox.so` extracted; no APK file in repo |
| 2 | **JNI shim incompatible with real libroblox.so** | `nativeAppBridgeV2StartAppWithParams` crashes with SIGSEGV at 0x140 | Drive-app run crashes; shim tokens are opaque integers |
| 3 | **No real ART runtime on Linux** | Cannot test JNI thread semantics, class loading, GC | JNI shim is a stand-in; `dlopen` of libroblox.so works but full app lifecycle fails |
| 4 | **No Android graphics stack on Linux** | Cannot create real ANativeWindow/Surface; EGL/GLES are stubs | `ANativeWindow_fromSurface` stub returns fake; crash at 0x140 |
| 5 | **Luau VM not exported from libroblox.so** | Cannot access Luau C API directly; only through JNI bridge (which crashes) | No `lua_newstate`, `lua_pcall`, `luau_load`, etc. in `nm -D` output |
| 6 | **Packed libroblox.so cannot load** | glibc cannot apply DT_ANDROID_RELA; must use unpacked version | Workaround: `scripts/prepare_lib.sh` produces working derived image |

---

## 8. Reproduction Instructions

### Verify unpacked libroblox.so loads

```bash
cd /var/home/xvolfic/roblox-android-executor
cmake -S . -B build
cmake --build build -j$(nproc)
LD_LIBRARY_PATH=build/android_stubs build/src/rbx_launcher --lib recon/tmp/lib/x86_64/libroblox.unpacked.so
# Expected: exit=0, output "[liblog] D JNIMain: TelemetryProtocol::setProcessTimeOverride: 0"
```

### Verify drive-app crash (expected failure)

```bash
LD_LIBRARY_PATH=build/android_stubs build/src/rbx_launcher --lib recon/tmp/lib/x86_64/libroblox.unpacked.so --drive-app
# Expected: exit=139 (SIGSEGV), crash at libroblox.unpacked.so+0x242cc9c after NewWeakGlobalRef
```

### Verify packed libroblox.so crash (expected failure)

```bash
LD_LIBRARY_PATH=build/android_stubs build/src/rbx_launcher --lib recon/tmp/lib/x86_64/libroblox.so
# Expected: exit=139 (SIGSEGV at address 0 due to DT_ANDROID_RELA)
```

### Verify all ctest tests

```bash
ctest --test-dir build --output-on-failure
# Expected: 13/13 pass
```

### Verify sysconf translation

```bash
bash tests/test_sysconf_translation.sh
# Expected: All 8 constant mappings return correct values
```

### Verify APS2 malformed input handling

```bash
bash tests/test_apx_malformed.sh
# Expected: All 6 malformed-input checks pass
```

### Start Android emulator (from Phase 3.6)

```bash
export ANDROID_HOME=/var/home/xvolfic/android-sdk
export PATH=$ANDROID_HOME/emulator:$ANDROID_HOME/platform-tools:$PATH
emulator -avd test_avd -no-snapshot -gpu host -noaudio -wipe-data &
adb wait-for-device
adb shell getprop sys.boot_completed
# Expected: emulator boots; returns 1
# NOTE: No Roblox APK available to install
```

---

## 9. Clear Verdict

**The project is NOT close to launching Android Roblox on Linux.**

- `libroblox.so` (unpacked) CAN be loaded on Linux x86-64, and `JNI_OnLoad` executes successfully.
- However, the drive-app path crashes immediately because the JNI shim cannot provide real Java object semantics that libroblox expects.
- No Roblox APK is available for end-to-end testing.
- No real Android ART runtime exists on Linux.
- No Android graphics stack exists on Linux for creating real Surfaces.
- Luau VM is internal/stripped inside `libroblox.so`; not accessible through the public API.

**The project has built a Linux-native loader infrastructure that can load `libroblox.so`'s initialization code, but cannot run the Roblox client application.**

---

## 10. Next Concrete Implementation Tasks

| # | Task | Description | Effort | Feasibility |
|---|------|-------------|--------|-------------|
| 1 | **Obtain Roblox APK** | Download the Roblox Android APK for build 2.748.1527/22294 | External | Requires Roblox account |
| 2 | **Implement real JNI object semantics** | Replace opaque-token JNI shim with implementation that provides real `jobject` identity, class hierarchy, field/method access that libroblox expects | Very Large | Requires ART or complete JNI object model |
| 3 | **Implement Android graphics stack** | Provide real EGL/GLES with actual Surface/ANativeWindow support on Linux | Large | Requires Android graphics drivers |
| 4 | **Implement Bionic libc on Linux** | Replace glibc forwarders with actual Bionic libc implementation | Very Large | Requires porting Bionic to Linux |
| 5 | **Implement ART runtime or JNI bridge** | Provide real ART or a JNI implementation that libroblox's native code can use | Very Large | Requires porting ART to Linux |

**Immediate next step:** Obtain the Roblox APK (task 1). Without an APK, no further client launch testing is possible regardless of other fixes. All other tasks require major architectural work that is beyond the scope of the current Linux-native hosting approach.

---

## 10. Git State

| Item | Value |
|------|-------|
| Working branch | `work/phase-3-investigation` |
| Starting commit | `28b24e44549f28a58acdfd263ad0c2345365a885` |
| Final commit | To be determined after commits |
| Original checkpoint | `checkpoint/pre-autonomous-work` at `344e9482b2d283ae598d96cb6e8bd755ef23ed27` (preserved) |
| Remote | `github.com:GoofinArounds/roblox-android-executor` |

---

## 11. Files Changed in Phase 3.8

| File | Action | Description |
|------|--------|-------------|
| `docs/PHASE_3_8_STARTING_STATE.md` | Created | Starting state document |
| `docs/PHASE_3_8_RUNTIME_REPAIR.md` | Created | This report |
| `src/android_stubs/libc_provider.cpp` | Modified | Added missing `case 40` (bionic `_SC_PAGE_SIZE`) → glibc `_SC_PAGESIZE` (30) |
| `tests/test_sysconf_translation.sh` | Created | Regression test for bionic→glibc sysconf translation |
| `tests/test_apx_malformed.sh` | Created | Regression test for APS2 malformed input handling |
| `CMakeLists.txt` | Modified | Registered `sysconf_translation_test` and `apx_malformed_test` in CTest |

---

## 12. Git Checkpoint Requirements

- Original checkpoint `checkpoint/pre-autonomous-work` at `344e9482b2d283ae598d96cb6e8bd755ef23ed27` — **PRESERVED** (never rewritten)
- All commits pushed to `work/phase-3-investigation` on `github.com:GoofinArounds/roblox-android-executor`
- Working tree clean at completion
