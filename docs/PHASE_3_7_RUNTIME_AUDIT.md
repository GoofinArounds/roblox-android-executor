# Phase 3.7 — Runtime Audit: Android Roblox on Linux x86-64

**Status:** PARTIAL — Some components verified against real libroblox.so; full client launch not achieved.

**Verdict:** The project can load and initialize the real `libroblox.so` (unpacked) on Linux x86-64, but cannot launch the Roblox client. The JNI shim is incompatible with libroblox's real JNI expectations, causing SIGSEGV in `nativeAppBridgeV2StartAppWithParams`. No APK is available for end-to-end testing. The Android emulator from Phase 3.6 is available but no Roblox APK exists to install on it.

---

## 1. Mission Objectives

- Determine how close the project is to launching the actual Android Roblox client on Linux x86-64.
- Audit all runtime compatibility: ELF loading, Bionic vs glibc, JNI/ART, graphics, system libraries.
- Test against the actual `libroblox.so` where possible.
- Build a dependency-ordered roadmap to actual client launch.
- Document verified blockers in priority order.
- Provide a clear verdict and next concrete tasks.

---

## 2. Phase 3.6 Component Inventory

### Downloaded/installed during Phase 3.6 (all preserved)

| Component | Version | Location | Useful for Linux Roblox runtime? |
|-----------|---------|----------|----------------------------------|
| Android SDK command-line tools | 12.0 | `/var/home/xvolfic/android-sdk/cmdline-tools/` | YES — sdkmanager for future component installation |
| Android NDK | r28c | `/var/home/xvolfic/android-sdk/android-ndk-r28c/` | YES — clang cross-compiler, sysroot, Android headers/libraries for building native code targeting Android |
| platform-tools | 37.0.3 | `/var/home/xvolfic/android-sdk/platform-tools/` | YES — adb for device/emulator debugging |
| build-tools | 34.0.0 | `/var/home/xvolfic/android-sdk/build-tools/34.0.0/` | YES — aapt, zipalign for APK manipulation |
| platform | android-34 | `/var/home/xvolfic/android-sdk/platforms/android-34/` | YES — Android API 34 headers and libraries |
| CMake | 3.22.1 | `/var/home/xvolfic/android-sdk/cmake/3.22.1/` | YES — build system |
| Android Emulator | 37.3.10 | `/var/home/xvolfic/android-sdk/emulator/` | PARTIAL — emulator available but no Roblox APK to install |
| System image | android-34, google_apis, x86_64 | `/var/home/xvolfic/android-sdk/system-images/` | PARTIAL — emulator image available |
| Gradle | 8.10.2, 9.0.0 | `/var/home/xvolfic/android-sdk/gradle/` | NO — only for the separate Android test APK |
| Java | 25 (OpenJDK) | distrobox rbx-dev | NO — only for the separate Android test APK |
| AVD: test_avd | pixel_7, x86_64, API 34 | `/var/home/xvolfic/.android/avd/test_avd.avd` | PARTIAL — emulator available but no Roblox APK |

### Only for the separate Android test app (NOT useful for Linux Roblox runtime)

| Component | Location | Reason |
|-----------|----------|--------|
| android-test/ Gradle project | `android-test/` | Builds an APK for the emulator, not a Linux native host |
| android-test/native-test/ | `android-test/native-test/` | Standalone Luau test for Android, not Roblox integration |
| Build artifacts (.gradle, .cxx, app/build) | `android-test/` | Not committed; only relevant to APK build |

---

## 3. What Genuinely Works (PASS — demonstrated with reproducible evidence)

| # | Capability | Evidence | Command |
|---|-----------|----------|---------|
| 1 | `libroblox.so` (unpacked) loads via dlopen | Exit code 0; `JNI_OnLoad@@LIBROBLOX` called; returns `JNI_VERSION_1_6` | `LD_LIBRARY_PATH=build/android_stubs build/src/rbx_launcher --lib recon/tmp/lib/x86_64/libroblox.unpacked.so` |
| 2 | `JNI_OnLoad` executes under real libroblox.so | Output: `[liblog] D JNIMain: TelemetryProtocol::setProcessTimeOverride: 0` | Same as above |
| 3 | All 10 stub provider sonames load | `nm -D` confirms all stubs export expected symbols; loader resolves them | `ctest --test-dir build` (launcher_smoke_test passes against stub libroblox.so) |
| 4 | APS2 packed relocations unpacked to DT_RELA | 584,638 relocations decoded; repack byte-identical to lld; derived `.unpacked.so` loads | `scripts/prepare_lib.sh x86_64` |
| 5 | All 11 ctest tests pass | 11/11 pass on both Bazzite host and distrobox container | `ctest --test-dir build --output-on-failure` |
| 6 | libroblox.so exports JNI_OnLoad | `nm -D --defined-only` shows `JNI_OnLoad@@LIBROBLOX` at 0x1fa85ad | `nm -D --defined-only recon/tmp/lib/x86_64/libroblox.unpacked.so` |
| 7 | libroblox.so exports nativeAppBridge* symbols | `nm -D` shows `nativeAppBridgeStartLuaAppDM`, `nativeAppBridgeV2InitWithParams`, `nativeAppBridgeV2StartAppWithParams`, etc. | `nm -D --defined-only recon/tmp/lib/x86_64/libroblox.unpacked.so | grep nativeAppBridge` |
| 8 | Android x86_64 emulator boots | `adb wait-for-device` succeeds; `getprop sys.boot_completed` returns 1 | `emulator -avd test_avd -no-snapshot -gpu host -noaudio -wipe-data` |

---

## 4. What Does NOT Work (FAIL / BLOCKED)

| # | Capability | Status | Evidence | Blocker |
|---|-----------|--------|----------|---------|
| 1 | Packed `libroblox.so` loads | FAIL | SIGSEGV at entry (exit 139) | glibc cannot apply DT_ANDROID_RELA (APS2 packed relocations) |
| 2 | Full app lifecycle (`--drive-app`) | FAIL | SIGSEGV at `nativeAppBridgeV2StartAppWithParams`+0x242cc9c, addr=0x140 | JNI shim tokens are opaque, not real Java objects; `ANativeWindow_fromSurface` + `NewWeakGlobalRef` return fake tokens that libroblox tries to dereference |
| 3 | Luau VM access from libroblox | BLOCKED | No `luau_load`, `lua_newstate`, `lua_pcall`, etc. exported from libroblox.so | Luau is internal/stripped; only accessible through JNI bridge (which crashes) |
| 4 | Real Android APK installation | BLOCKED | No Roblox APK available | APK was never downloaded; only `libroblox.so` was extracted from a previous build |
| 5 | Graphics via real Android Surface | BLOCKED | `ANativeWindow_fromSurface` called but returns stub; crash at 0x140 | No real Android Surface/ANativeWindow available on Linux |
| 6 | ART runtime | BLOCKED | JNI shim is a stand-in; no real ART on Linux host | No Android ART runtime available on Linux x86-64 |
| 7 | Bionic libc runtime compatibility | PARTIAL | Unpacked libroblox.so loads but aborts at exit 134 without fix | Bionic `_SC_PAGESIZE` (39) forwarded to glibc `_SC_BC_STRING_MAX` (returns 1000 instead of 4096); allocator alignment 0x3e8 instead of page size |

---

## 5. What Remains Unverified (UNVERIFIED)

| # | Capability | Reason |
|---|-----------|--------|
| 1 | Full Roblox client launch on Linux | Never attempted; drive-app path crashes before reaching main menu |
| 2 | Luau script execution inside Roblox context | No access to libroblox's internal Luau VM |
| 3 | Graphics rendering from libroblox | EGL/GLES stubs are no-ops; no real Android Surface |
| 4 | Android framework services (binder, activity, etc.) | binder_shim is minimal; no real Android framework |
| 5 | Asset loading from APK | No APK available; libroblox.so loads but may expect APK assets |
| 6 | Multi-threaded JNI with real ART | JNI shim has per-thread env but no real thread-ART integration |
| 7 | libroblox.so initialization without APS2 unpack | Packed version crashes; only unpacked works |

---

## 6. Binary Analysis: libroblox.so

### File identity

| Property | Value |
|----------|-------|
| Path | `recon/tmp/lib/x86_64/libroblox.so` |
| SHA-256 | `ca6822c705888047e066bb9cfbb883cf316cc75a324680aff0cbd2b554771ab4` |
| Build | `com.roblox.client 2.748.1527/22294` |
| Format | ELF64 LSB shared object, x86-64, Android 26, NDK r28c |
| Stripped | Yes |
| BuildID | `00ce2627eafafafe6257fdf5a544879fa2da7424` |

### Dynamic dependencies (DT_NEEDED)

| Library | Provided by project? | Status |
|---------|---------------------|--------|
| libandroid.so | YES (stub) | Stub logs calls; not a real implementation |
| liblog.so | YES (stub) | Stub logs calls |
| libOpenMAXAL.so | YES (stub) | Stub logs calls |
| libmediandk.so | YES (stub) | Stub logs calls |
| libGLESv2.so | YES (stub) | Stub returns success; no real GL context |
| libEGL.so | YES (stub) | Stub returns success; no real EGL display |
| libOpenSLES.so | YES (stub) | Stub logs calls |
| libdl.so | YES (provider) | Forwards to glibc dlopen/dlsym |
| libm.so | YES (provider) | Forwards to glibc libm |
| libc.so | YES (provider) | Forwards to glibc libc with LIBC/LIBC_N/LIBC_O versions |

### Relocation type

| Tag | Value | Meaning |
|-----|-------|---------|
| `DT_ANDROID_RELA` (0x60000011) | 0x17820 | APS2 packed relocations — glibc cannot apply |
| `DT_ANDROID_RELASZ` (0x60000012) | 0x209b7a | Size of packed relocation stream |

### Exported symbols relevant to Roblox client

| Symbol | Address | Notes |
|--------|---------|-------|
| `JNI_OnLoad@@LIBROBLOX` | 0x1fa85ad | Entry point; called successfully by launcher |
| `Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeStartLuaAppDM@@LIBROBLOX` | 0x2168a6d | Starts Lua app/DM; not tested |
| `Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2InitWithParams@@LIBROBLOX` | 0x20ec035 | Called in drive-app chain; returns successfully |
| `Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2StartAppWithParams@@LIBROBLOX` | 0x23ce6be | Called in drive-app chain; CRASHES at 0x242cc9c |
| `Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2DestroyApp@@LIBROBLOX` | 0x2c768fb | Not tested |
| `Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeAppStart@@LIBROBLOX` | 0x20b8f75 | Called in drive-app chain; returns successfully |

### Luau-related symbols

No Luau C API functions (`lua_newstate`, `lua_close`, `lua_pcall`, `luau_load`, etc.) are exported from libroblox.so. Luau is internal/stripped. The only Lua-related exported symbols are JNI bridge methods:
- `Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeStartLuaAppDM` (0x2168a6d)
- `Java_com_roblox_universalapp_linking_JNILinkingProtocol_getHandleLuaURLId` (0x2cad2f4)

---

## 7. Crash Analysis: drive-app Path

When running `rbx_launcher --lib libroblox.unpacked.so --drive-app`:

1. `JNI_OnLoad` is called and returns `JNI_VERSION_1_6` — **SUCCESS**
2. `nativeAppBridgeSetInitParams` is called — **SUCCESS**
3. `nativeAppBridgeV2InitWithParams` is called with non-null arg1 — **SUCCESS**
4. `nativeAppBridgeAppStart` is called — **SUCCESS**
5. `nativeAppBridgeV2StartAppWithParams` is called — **CRASH**
   - Inside, `ANativeWindow_fromSurface` is called (stub returns fake window)
   - `NewWeakGlobalRef` is called (stub returns fake token `0x76000010`)
   - libroblox then tries to dereference address `0x140` — **SIGSEGV**
   - Crash at `libroblox.unpacked.so+0x242cc9c`

**Root cause:** The JNI shim's `jobject` tokens are opaque integers (0x73000000, etc.) that libroblox cannot use as real Java objects. When libroblox calls `GetObjectClass` on them (slot 0xf8 = 31), the shim returns a synthetic class. But libroblox then attempts to access fields/methods through these tokens, leading to null pointer dereference at offset 0x140.

---

## 8. Dependency-Ordered Roadmap to Client Launch

### Milestone 1: Linux host and compatibility foundation

| Criteria | Status |
|----------|--------|
| All 11 ctest tests pass | PASS |
| libroblox.so (unpacked) loads via dlopen | PASS |
| JNI_OnLoad called and returns JNI_VERSION_1_6 | PASS |
| All 10 stub provider sonames resolve | PASS |
| Bionic libc/libm/libdl providers forward to glibc | PARTIAL (allocator abort at exit 134 without fix) |

**Remaining blocker:** Phase 1.8k `sysfix` constant-translation fix (bionic `_SC_PAGESIZE`→glibc `_SC_BC_STRING_MAX`)

### Milestone 2: Android native library loading

| Criteria | Status |
|----------|--------|
| APS2 packed relocations unpacked to DT_RELA | PASS |
| Derived `libroblox.unpacked.so` loads and runs constructors | PARTIAL (aborts at exit 134 due to allocator alignment) |
| All DT_NEEDED libraries provided | PARTIAL (stubs only, not real implementations) |

**Remaining blocker:** Real Bionic libc/libm/libdl implementations (not glibc forwarders)

### Milestone 3: Required Android platform compatibility

| Criteria | Status |
|----------|--------|
| JNI shim compatible with real libroblox.so JNI_OnLoad | PARTIAL (JNI_OnLoad works; drive-app chain crashes) |
| `nativeAppBridgeV2StartAppWithParams` completes without crash | FAIL (SIGSEGV at 0x140) |
| Real ART runtime available | BLOCKED (no ART on Linux) |
| Bionic libc runtime (not glibc forwarders) | NOT STARTED |

**Remaining blocker:** JNI shim must provide real Java object semantics that libroblox expects

### Milestone 4: Graphics and window integration

| Criteria | Status |
|----------|--------|
| GLES2/EGL stubs log calls | PASS |
| Real Android Surface/ANativeWindow available | BLOCKED (no Android graphics stack on Linux) |
| `eglSwapBuffers` hook works with real GL context | NOT STARTED |

**Remaining blocker:** No Android graphics drivers on Linux host; no real Surface

### Milestone 5: Actual Roblox client launch

| Criteria | Status |
|----------|--------|
| Roblox APK available | BLOCKED (no APK) |
| Main menu reached | BLOCKED (drive-app path crashes) |
| Lua VM accessible from client | BLOCKED (Luau internal/stripped) |

**Remaining blocker:** No APK; drive-app path crashes before reaching UI

### Milestone 6: Stable gameplay and lifecycle

| Criteria | Status |
|----------|--------|
| Client runs without crashes | BLOCKED |
| Luau script execution works | BLOCKED |
| In-game overlay renders | NOT STARTED |

**Remaining blocker:** Depends on milestones 1-5

### Milestone 7: Tooling/UI (after client runtime works)

| Criteria | Status |
|----------|--------|
| Overlay UI (Phase 4) | NOT STARTED |
| Android-oriented tooling interface | NOT STARTED |

**Remaining blocker:** Depends on milestone 5

---

## 9. Verified Blockers in Priority Order

| Priority | Blocker | Impact | Evidence |
|----------|---------|--------|----------|
| 1 | **No Roblox APK available** | Cannot test end-to-end; cannot install on emulator | Only `libroblox.so` extracted; no APK file in repo |
| 2 | **JNI shim incompatible with real libroblox.so** | `nativeAppBridgeV2StartAppWithParams` crashes with SIGSEGV at 0x140 | Drive-app run crashes; shim tokens are opaque integers |
| 3 | **No real ART runtime on Linux** | Cannot test JNI thread semantics, class loading, GC | JNI shim is a stand-in; `dlopen` of libroblox.so works but full app lifecycle fails |
| 4 | **No Android graphics stack on Linux** | Cannot create real ANativeWindow/Surface; EGL/GLES are stubs | `ANativeWindow_fromSurface` stub returns fake; crash at 0x140 |
| 5 | **Bionic vs glibc sysconf mismatch** | Unpacked libroblox.so aborts at exit 134 without Phase 1.8k fix | Allocator alignment 0x3e8 instead of page size 4096 |
| 6 | **Luau VM not exported from libroblox.so** | Cannot access Luau C API directly; only through JNI bridge (which crashes) | No `lua_newstate`, `lua_pcall`, `luau_load`, etc. in `nm -D` output |

---

## 10. Reproduction Instructions

### Verify libroblox.so loads (unpacked)

```bash
cd /var/home/xvolfic/roblox-android-executor
cmake -S . -B build
cmake --build build -j$(nproc)
LD_LIBRARY_PATH=build/android_stubs build/src/rbx_launcher --lib recon/tmp/lib/x86_64/libroblox.unpacked.so
# Expected: exit=0, output "[liblog] D JNIMain: TelemetryProtocol::setProcessTimeOverride: 0"
```

### Verify drive-app crash

```bash
LD_LIBRARY_PATH=build/android_stubs build/src/rbx_launcher --lib recon/tmp/lib/x86_64/libroblox.unpacked.so --drive-app
# Expected: exit=139 (SIGSEGV), crash at libroblox.unpacked.so+0x242cc9c after NewWeakGlobalRef
```

### Verify packed libroblox.so crash

```bash
LD_LIBRARY_PATH=build/android_stubs build/src/rbx_launcher --lib recon/tmp/lib/x86_64/libroblox.so
# Expected: exit=139 (SIGSEGV at address 0 due to DT_ANDROID_RELA)
```

### Verify all ctest tests

```bash
ctest --test-dir build --output-on-failure
# Expected: 11/11 pass
```

### Start Android emulator (from Phase 3.6)

```bash
export ANDROID_HOME=/var/home/xvolfic/android-sdk
export PATH=$ANDROID_HOME/emulator:$ANDROID_HOME/platform-tools:$PATH
emulator -avd test_avd -no-snapshot -gpu host -noaudio -wipe-data &
adb wait-for-device
# Expected: emulator boots; adb shell getprop sys.boot_completed returns 1
# NOTE: No Roblox APK available to install
```

---

## 11. Clear Verdict

**The project is NOT close to launching Android Roblox on Linux.**

- libroblox.so (unpacked) CAN be loaded on Linux x86-64, and JNI_OnLoad executes successfully.
- However, the drive-app path crashes immediately because the JNI shim cannot provide real Java object semantics that libroblox expects.
- No Roblox APK is available for end-to-end testing.
- No real Android ART runtime exists on Linux.
- No Android graphics stack exists on Linux for creating real Surfaces.
- Luau VM is internal/stripped inside libroblox.so; not accessible through the public API.

**The project has built a Linux-native loader infrastructure that can load libroblox.so's initialization code, but cannot run the Roblox client application.**

---

## 12. Next Concrete Implementation Tasks

| # | Task | Description | Effort |
|---|------|-------------|--------|
| 1 | **Fix Phase 1.8k sysconf translation** | Fix bionic `_SC_PAGESIZE`→glibc `_SC_BC_STRING_MAX` mismatch in `src/android_stubs/libc_provider.cpp:499` | Small |
| 2 | **Obtain Roblox APK** | Download the Roblox Android APK for build 2.748.1527/22294 | External (requires Roblox account) |
| 3 | **Implement real JNI object semantics** | Replace opaque-token JNI shim with implementation that provides real `jobject` identity, class hierarchy, field/method access that libroblox expects | Large |
| 4 | **Implement Android graphics stack** | Provide real EGL/GLES with actual Surface/ANativeWindow support on Linux | Large |
| 5 | **Implement Bionic libc on Linux** | Replace glibc forwarders with actual Bionic libc implementation | Very Large |
| 6 | **Implement ART runtime or JNI bridge** | Provide real ART or a JNI implementation that libroblox's native code can use | Very Large |
| 7 | **Test drive-app path after fixes** | Verify `nativeAppBridgeV2StartAppWithParams` completes without crash | Medium (depends on 2-6) |

**Immediate next step:** Fix Phase 1.8k sysconf translation (task #1) to stop the allocator abort, then attempt to obtain the Roblox APK (task #2). Without an APK, no further client launch testing is possible.

---

## 12. Git State

| Item | Value |
|------|-------|
| Working branch | `work/phase-3-investigation` |
| Latest commit | `76a5b29` (pushed to origin) |
| Original checkpoint | `checkpoint/pre-autonomous-work` at `344e9482b2d283ae598d96cb6e8bd755ef23ed27` (preserved) |
| Remote | `github.com:GoofinArounds/roblox-android-executor` |
