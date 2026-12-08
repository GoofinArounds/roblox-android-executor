# Phase 3.8 — Starting State Document

**Repository:** `/var/home/xvolfic/roblox-android-executor`
**Branch:** `work/phase-3-investigation`
**Starting commit:** `28b24e44549f28a58acdfd263ad0c2345365a885`
**Checkpoint:** `checkpoint/pre-autonomous-work` at `344e9482b2d283ae598d96cb6e8bd755ef23ed27` (local and remote match)
**Working tree:** Clean
**Date:** 2026-12-07

---

## 1. Verified Test Results (baseline)

All 11 ctest tests pass:

```
1/11 extract_recon_selftest ........... Passed
2/11 launcher_smoke_test .............. Passed
3/11 offset_dumper_smoke_test ......... Passed
4/11 gles_stub_test ................... Passed
5/11 unpack_relocs_test ............... Passed
6/11 flags_check ...................... Passed
7/11 jni_shim_test .................... Passed
8/11 phase3_luau_vm_lifecycle ......... Passed
9/11 phase3_luau_compile_exec ......... Passed
10/11 phase3_jni_interop .............. Passed
11/11 phase35_synthetic_lib_jni ....... Passed
100% tests passed out of 11
```

---

## 2. Corrections to Phase 3.7 Audit

During this investigation, the following errors were found in the Phase 3.7 audit:

| Item | Phase 3.7 Claim | Actual Finding |
|------|----------------|----------------|
| Phase 1.8k sysconf fix | NOT STARTED | Code IS implemented at `src/android_stubs/libc_provider.cpp:575-595` (commit `3f77632`, 2026-12-04). Maps bionic `_SC_PAGESIZE` (39) → glibc `_SC_PAGESIZE` (30), `_SC_NPROCESSORS_CONF` (96) → 83, etc. |
| Unpacked libroblox.so aborts at exit 134 | PARTIAL / fails | Actually loads successfully with exit=0 when sysconf translation is active. The abort was diagnosed in Phase 1.8j but the fix was already implemented. |
| sysconf translation not implemented | NOT STARTED | Implemented and exported as `sysconf@@LIBC` from `build/android_stubs/libc.so` |

**Corrected finding:** Phase 1.8k sysconf fix IS implemented. The unpacked libroblox.so loads successfully (exit 0). The Phase 3.7 audit was based on outdated information.

---

## 3. Remaining Issues from Phase 3.7

### Issue A: Packed libroblox.so fails to load (FAIL)
- **Symptom:** SIGSEGV at entry (exit 139) when loading packed `libroblox.so`
- **Cause:** glibc cannot apply `DT_ANDROID_RELA` (APS2 packed relocations, tag 0x60000011)
- **Evidence:** `readelf -d` shows tag `0x60000011`; `readelf -r` shows only `.rela.plt`; `.init_array` is all zeros
- **Workaround:** Use `scripts/prepare_lib.sh` to unpack to `libroblox.unpacked.so`, which loads successfully

### Issue B: `nativeAppBridgeV2StartAppWithParams` crashes (FAIL)
- **Symptom:** SIGSEGV at addr=0x140 when calling `--drive-app`
- **Cause:** JNI shim returns opaque tokens (0x73000000, etc.) instead of real Java objects; libroblox dereferences them
- **Evidence:** Crash trace shows `ANativeWindow_fromSurface` + `NewWeakGlobalRef` called, then crash at `libroblox.unpacked.so+0x242cc9c`
- **Status:** JNI shim tokens are opaque integers, not valid `jobject` implementations

### Issue C: No Roblox APK available (BLOCKED)
- **Impact:** Cannot test end-to-end; cannot install on emulator
- **Evidence:** Only `libroblox.so` extracted; no APK file in repo

### Issue D: No real ART runtime on Linux (BLOCKED)
- **Impact:** Cannot test JNI thread semantics, class loading, GC with real Android runtime
- **Evidence:** JNI shim is a stand-in; `dlsym` of libroblox.so works but full app lifecycle fails

### Issue E: No Android graphics stack on Linux (BLOCKED)
- **Impact:** Cannot create real `ANativeWindow`/`Surface`; EGL/GLES are stubs
- **Evidence:** `ANativeWindow_fromSurface` stub returns fake; crash at 0x140

### Issue F: Luau VM not exported from libroblox.so (BLOCKED)
- **Impact:** Cannot access Luau C API directly from libroblox
- **Evidence:** `nm -D` shows no `lua_newstate`, `lua_pcall`, `luau_load`, etc. Only JNI bridge methods reference Lua

### Issue G: Bionic libc runtime compatibility (PARTIAL — FIXED)
- **Cause:** Bionic `_SC_PAGESIZE` (39) forwarded to glibc `_SC_BC_STRING_MAX` (returns 1000 instead of 4096)
- **Fix:** Already implemented at `src/android_stubs/libc_provider.cpp:575-595` — maps bionic→glibc indices
- **Status:** Fix implemented but needs regression tests

---

## 4. Available Environment

| Component | Version | Location | Status |
|-----------|---------|----------|--------|
| Android NDK | r28c | `/var/home/xvolfic/android-sdk/android-ndk-r28c/` | Installed |
| Android SDK cmdline-tools | 12.0 | `/var/home/xvolfic/android-sdk/cmdline-tools/` | Installed |
| platform-tools (adb) | 37.0.3 | `/var/home/xvolfic/android-sdk/platform-tools/` | Installed |
| build-tools | 34.0.0 | `/var/home/xvolfic/android-sdk/build-tools/34.0.0/` | Installed |
| platform | android-34 | `/var/home/xvolfic/android-sdk/platforms/android-34/` | Installed |
| CMake | 3.22.1 | `/var/home/xvolfic/android-sdk/cmake/3.22.1/` | Installed |
| Android Emulator | 37.3.10 | `/var/home/xvolfic/android-sdk/emulator/` | Installed |
| System image | android-34, google_apis, x86_64 | `/var/home/xvolfic/android-sdk/system-images/` | Installed |
| Gradle | 9.0.0 | `/var/home/xvolfic/android-sdk/gradle/gradle-9.0.0/` | Installed |
| Java | 25 (OpenJDK) | distrobox rbx-dev | Installed |
| AVD: test_avd | pixel_7, x86_64, API 34 | `/var/home/xvolfic/.android/avd/test_avd.avd/` | Created, boots successfully |
| Host glibc | 2.44 | system | Confirmed `_SC_PAGESIZE`=4096, `_SC_BC_STRING_MAX`=1000 |

---

## 5. Key Source Files

| File | Purpose |
|------|---------|
| `src/loader/main.cpp` | Host launcher; dlopens libroblox.so, calls JNI_OnLoad, drives app lifecycle |
| `src/jni_shim/jni_shim.cpp` | JNI environment shim (opaque-token stand-in) |
| `src/jni_shim/jni/jni.h` | Host-side JNI header stand-in |
| `src/android_stubs/libc_provider.cpp` | Bionic libc provider (sysconf fix at line 575) |
| `src/android_stubs/libc_provider_extra.cpp` | Additional libc forwarders |
| `src/android_stubs/libc_provider.map` | Symbol version script (LIBC/LIBC_N/LIBC_O) |
| `src/android_stubs/gles2_provider.cpp` | GLES2 stub provider |
| `src/android_stubs/egl_provider.cpp` | EGL stub provider |
| `src/offsets/sigscan.cpp` | Static byte-pattern scanner |
| `src/offsets/signatures.cpp` | Signature registry (luau_load, task_scheduler, datamodel, lua_state_marker) |
| `tools/unpack_android_relocs.py` | APS2 → DT_RELA converter |
| `scripts/try_real.sh` | Real libroblox.so probe |
| `scripts/prepare_lib.sh` | APS2 unpack + repack oracle |
| `docs/PHASE_3_7_RUNTIME_AUDIT.md` | Phase 3.7 audit (contains some inaccuracies corrected above) |
| `docs/PHASE_3_INVESTIGATION.md` | Phase 3 investigation |
| `docs/HANDOFF.md` | Operational state |
| `docs/ROADMAP.md` | Project roadmap |
| `docs/ARCHITECTURE.md` | Architecture document |
| `README.md` | Project README |

---

## 6. Plan for Phase 3.8

1. **Verify sysconf fix** — Add regression tests, confirm it resolves exit-134 abort
2. **Verify packed relocations** — Test APS2 decoder, add malformed-input tests, verify unpacked output validity
3. **Investigate JNI startup failure** — Determine which shim assumptions are invalid; document ART requirements
4. **Investigate graphics requirements** — Determine what's needed for real Surface/EGL on Linux
5. **Document missing APK** — Identify exact information needed for legitimate testing
6. **Investigate Android runtime architecture** — Compare Linux compatibility vs. Android ART/framework requirements
7. **Verify Luau symbol absence** — Confirm Luau is not exported from libroblox.so
8. **Fix everything genuinely fixable** — Build, test, document after each change
9. **Create `docs/PHASE_3_8_RUNTIME_REPAIR.md`** — Final report
10. **Update HANDOFF.md, ROADMAP.md, ARCHITECTURE.md, README**

---