# Architecture

Phase 0 status: draft. Living document, updated per phase.

## 1. Project model — what we are and are not

This project hosts an Android native ELF library (`libroblox.so`) directly on
Linux x86-64 through bionic/glibc compatibility shims. It does **not**
reproduce the complete Android runtime. ART, the Java heap, garbage
collection, Android application lifecycle, and real `jobject` identity are not
present. Loading a `.so` is not equivalent to running Roblox on Android.

| Concept | What it means here |
|---------|-------------------|
| Android APK packaging | Archive containing `libroblox.so` plus Java/Kotlin classes, resources, manifest. The APK is extracted for analysis; it is not installed or run. |
| Android native ELF library | Stripped x86-64 shared object, NDK r28c, API 26, linked against Bionic (`libc.so`, `libm.so`, `libdl.so`), Android framework sonames, APS2 packed relocations (`DT_ANDROID_RELA`). |
| ART and JNI | The original library expects ART and JNI. The project provides a **stand-in JNI shim** (`src/jni_shim/`) implementing the JNI function table as opaque tokens. It is **not** ART: no Java heap, no GC, no real `jobject` identity, no Android framework class-loading. |
| Bionic vs glibc | `libroblox.so` requests Bionic version tags (`LIBC`, `LIBC_N`, `LIBC_O`) that glibc does not define. Phase 1 builds provider shared objects whose symbols forward to host glibc via `dlsym`. This is ABI forwarding, not Bionic on Linux. |
| Linux/glibc compatibility | Host is glibc Linux. Loader uses glibc `ld.so` and `dlopen`. APS2 packed relocations are unpacked offline into standard `DT_RELA` because glibc's linker cannot apply them. |
| Graphics and lifecycle | `libroblox.so` expects an Android `Surface`, `ANativeWindow`, Java-mediated lifecycle. Phase 1 provides headless GLES2/EGL stubs and a real Wayland `xdg-toplevel` window through system Mesa. The window is a diagnostic surface, not Roblox's in-game UI. |

## 2. Module boundaries

- `loader` — entry point that resolves and dlopens `libroblox.so` plus its
  dependency chain, with bionic-compatible path resolution, TLS setup, and
  `__system_property_get` / libc gap shims. Phase 1.
- `linker_shim` — bionic-compatible linker path resolution and TLS. Phase 1.
- `jni_shim` — JNI environment shim (opaque-token stand-in, not ART). Phase 1.
- `binder_shim` — minimal Binder IPC shim. Phase 1.
- `executor` — independent Luau runtime research and lifecycle validation.
  Phase 3.
- `overlay` — EGL `eglSwapBuffers` hook, Dear ImGui backend, input handling.
  Phase 4.

## 3. Reference projects mapping

- Cordial — Android Roblox runtime on Linux (bionic linker + JNI shims).
- Nuah — Linux executor, claimed internal injection vs Android binary.
- libjnivm — JNI VM substitute.
- roblox-offset-dumper — automated offset extraction for `libroblox.so`.
- rbxoffsets.com — community Android offsets per build hash.
- Dobby / And64InlineHook — in-process hooking.
- KittyMemory — memory patching.
- Zygisk + Dear ImGui overlay templates — EGL hooking pattern.
- sUNC / UNC — compatibility standards; implement against the test suite.
- Luau C API (https://luau.org/api/) — VM creation/destruction, thread
  lifecycle, compilation and bytecode loading, execution status, memory
  allocation, error handling, thread ownership and lifetime.

## 4. Phase 1 — JNI header stand-in

The Linux x86-64 host has no Android NDK, so Phase 1 vendors a minimal
host-side JNI API subset at `src/jni_shim/jni/{jni.h,jni_md.h}`. It defines the
`JNIEnv` / `JavaVM` interface tables, JNI version constants and the
`JNI_OnLoad` entry contract used by the launcher and the stub build.

## 5. Phase 1 — Android stub strategy

`libroblox.so` (real build 2.748.1527-22294, x86-64, NDK r28c) has exactly
three classes of DT_NEEDED entries:

1. Android framework sonames — `libandroid.so`, `liblog.so`, `libOpenMAXAL.so`,
   `libmediandk.so`, `libGLESv2.so`, `libEGL.so`, `libOpenSLES.so`. Phase 1
   provides one stub shared library per soname under `src/android_stubs/`,
   each exporting a minimal benign surface that logs
   `[stub] libfoo: symbol_name called` via `fprintf(stderr)`.
2. Bionic libc sonames — `libdl.so`, `libm.so`, `libc.so`. glibc has no
   `libdl.so` / `libm.so` / `libc.so` dev SONAMEs (only versioned
   `libc.so.6` etc.), so Phase 1 ships provider shared objects for these three
   whose symbols forward to host glibc via `dlsym`.
3. Nothing else (no ART, no `libnativehelper`, no Android runtime sonames).

All stubs land in `${CMAKE_BINARY_DIR}/android_stubs/`; `try_real.sh` puts
that directory on `LD_LIBRARY_PATH` for the real-binary probe.

## 6. Phase 1 — VERIFIED finding: bionic symbol version tags

VERIFIED from `readelf -V recon/tmp/lib/x86_64/libroblox.so`:

```
Version needs section '.gnu.version_r':
  File: libdl.so  Name: LIBC     (Version: 4)
  File: libm.so   Name: LIBC     (Version: 6)
  File: libc.so   Name: LIBC     (Version: 3)
                  Name: LIBC_N   (Version: 5)
                  Name: LIBC_O   (Version: 7)
```

`libroblox.so` carries 595 undefined dynamic symbols, all bound to bionic
version tags (`LIBC`, `LIBC_N`, `LIBC_O`) rather than glibc `GLIBC_*` tags.

## 7. Phase 1 — gate reinterpretation

"Roblox reaches a stable main menu" in one round is not achievable. The real
Phase 1 gate is: running the launcher against the real `libroblox.so` produces
a dlopen/dlsym error whose message names the specific `.so` or symbol that
must be stubbed next. The deliverable proves the chain up to that point is
working; work proceeds from a precise error, not from a nonexistent menu.

Phase 1 gate result on the real library (see `scripts/try_real.sh`):

```
[rbx_launcher] dlopen(.../libroblox.so) failed:
  .../libroblox.so: undefined symbol: __cxa_finalize, version LIBC
```

## 8. Phase 1 risk entry

- libroblox.so and libbacktrace-native.so both statically link OpenSSL. On
  glibc, symbol interposition between the two may cause the wrong EVP_*/X509_*
  to resolve. Loader shim must consider per-.so symbol scoping
  (RTLD_LOCAL + handle-scoped dlsym), not RTLD_GLOBAL.
- Phase 0 finding (real build 2.748.1527-22294): the cross-library symbol
  collision scan (`symbol_collisions`) returned EMPTY, so no bare-symbol
  interposition hazard exists between the scanned native libraries in this
  build. The OpenSSL interposition risk above is therefore downgraded for
  Phase 1: the loader shim does not need to defend against cross-.so OpenSSL
  symbol resolution in this build, though RTLD_LOCAL + handle-scoped dlsym
  remain the default plan.
- Phase 0 finding (real build 2.748.1527-22294): libbacktrace-native.so still
  exports bare `Initialize`, `Disable`, `Crash`, `DumpWithoutCrash`; they did
  not collide with anything in this build. Phase 3 hooking must still use
  `dlsym(handle, name)`, never `dlsym(RTLD_DEFAULT, name)`. Keep that rule.

## 9. Phase 2 note

- libtrampoline.so has 0 exports on all three ABIs. It is either a stub, or
  its useful symbols are hidden (not in .dynsym). Phase 2 must inspect the
  .symtab via objcopy/nm -a rather than assuming it is empty.

## 10. Duplicate-symbol resolution (`__system_property_get`)

Two modules can provide `__system_property_get`: the launcher (via
`linker_shim.cpp`, exported by `-rdynamic`) and the bionic `libc.so` provider
(the versioned `__system_property_get@LIBC` that `libroblox.so` actually
requests). Left alone, they are two independent tables: the launcher's copy wins
for unversioned lookups, the provider's copy wins for versioned lookups, and the
two can silently disagree.

Resolution: **one canonical table**, `rbx_system_property_get` in
`linker_shim.cpp`. The launcher exports it; the provider declares it
`__attribute__((weak))` and forwards to it.

## 11. Phase 1.6 — headless GLES2/EGL provider layer

`libGLESv2.so` and `libEGL.so` are real provider implementations now, not
placeholder stubs. Design rules that must survive:

- **Header-typed, no invented prototypes.** Both TUs include `<GLES2/gl2.h>` /
  `<EGL/egl.h>` and define inside `extern "C"`, so the compiler checks every
  definition against Khronos.
- **No `RTLD_NEXT`.** There is no driver beneath this layer; forwarding would
  resolve to nothing. Every entry point is a self-contained no-op that returns
  "success" where callers branch.
- **Handle sentinels, not NULL.** `eglGetDisplay` / `eglCreateContext` /
  `eglCreateWindowSurface` return distinct static addresses; GL name generators
  return monotonic non-zero `GLuint`s. Returning NULL or 0 sends callers down
  failure branches that are not the boundary being measured.
- **Enumerated coverage.** `recon/gles2_und.txt` (74) and `recon/egl_und.txt`
  (17) are the contract; `nm -D` must show exactly that set, no extras.

## 12. Phase 1.7 — unpacking APS2 into standard RELA

**Status: implemented and gated.** `tools/unpack_android_relocs.py` converts the
APS2 stream into ordinary `Elf64_Rela` entries in a derived
`libroblox.unpacked.so`; `scripts/prepare_lib.sh` runs the whole conversion and
its assertions.

### Decision: offline repack, not a custom loader

Three approaches were considered:

| Option | Verdict |
|--------|---------|
| Offline repack to DT_RELA | **Chosen.** Deterministic, testable against lld's own output, no runtime code to trust. |
| Custom in-process loader that decodes APS2 | Rejected: duplicates bionic's relocation logic, a large new bug surface. |
| Relink with `-no-packed-relocs` | Impossible: no source. |

The repack is verified by an oracle: re-encoding the decoded list with a port
of lld's grouping algorithm must reproduce the original APS2 bytes **exactly**.

## 13. Phase 1.8 — data symbol stubs

**Status: implemented and gated.** The Phase 1.7 APS2 fix exposed 23 `OBJECT`-
type imports:

- **10 `AMEDIAFORMAT_KEY_*`** — unversioned data pointers from `libmediandk.so`.
  Values are the literal string keys from AOSP `NdkMediaFormat.cpp`.
- **13 versioned libc data symbols** — `environ`, `stdin`, `stdout`, `stderr`,
  `__sF`, `__stack_chk_guard`, `in6addr_any`, `in6addr_loopback`, `optarg`,
  `optind`, `daylight`, `timezone`, `tzname`.

The `__sF` symbol is bionic-specific (glibc does not export it). It is defined
as a static array `unsigned char __sF[3 * 256]` in `libc_provider_extra.cpp`,
with `stdin`/`stdout`/`stderr` pointing at offsets 0, 256, 512 respectively.
Tagged `// UNVERIFIED: __sF-as-FILE*-array`.

## 14. Why Phase 2 is split into 2a and 2b

- **2a — static file analysis.** Parse `libroblox.so` on disk, turn
  `__start_`/`__stop_` symbol pairs into **file offsets**, define signatures,
  and pin results by sha256. No process, no launch, no attach.
- **2b — runtime resolver.** Resolve `luau_load`, `TaskScheduler`, `DataModel`
  and `lua_state_marker` inside a live-ish load.

Doing both in one phase would couple a deterministic, reviewable artifact to
unstable runtime prerequisites. So 2a ships first as a pure data product, and
2b is blocked until manual reverse-engineering lands.

## 15. Marker rule: file offset, not vaddr

A `__start_ls_rbx_*` / `__stop_ls_rbx_*` symbol's `st_value` is a **virtual
address** in the loaded image. A file-based consumer cannot use a vaddr directly,
and the two are **not equal**: in the real 2.748.1527 build the `.data` region
has a `0x8000` delta between vaddr and file offset.

Rule: always convert through `PT_LOAD` program headers.

```
for each PT_LOAD with p_filesz != 0:
    if vaddr in [p_vaddr, p_vaddr + p_filesz):
        file_offset = p_offset + (vaddr - p_vaddr)
```

## 16. Phase 3 — Luau Runtime Research and Independent Lifecycle Validation

The engineering objective is to establish a **reproducible Luau runtime in an
application and native host that we control**, using the official Luau C API
(https://luau.org/api/).

### Public Luau concepts to establish

- VM creation and destruction.
- Luau thread lifecycle.
- Compilation and bytecode loading.
- Execution status.
- Memory allocation.
- Error handling.
- Thread ownership and lifetime.

### Constraints

- Do **not** claim that an independently controlled Luau runtime proves anything
  about Roblox's private internal runtime.
- Do **not** implement unauthorized Roblox script injection.
- Do **not** attempt protected-state extraction.
- Do **not** attempt protection bypasses.
- Do **not** claim `lua_state_marker` has been found when it has not.

### Current blocker

`lua_state_marker` is STRUCTURALLY BLOCKED: it requires a live `lua_State*`
from a firing Luau call; no Lua VM lifecycle function exists as a string in the
binary; `luau_load` is never called during the drive-app path.

### Next independently testable milestone

Build an independently controlled JNI application and synthetic native library,
with reproducible tests of JNI lifecycle and thread behavior (see
`docs/ROADMAP.md` and `docs/PHASE_3_INVESTIGATION.md` §7).

## 16. Phase 3.7 — Runtime Audit: Android Roblox on Linux x86-64 (PARTIAL)

**Objective:** Determine how close the project is to launching the actual
Android Roblox client on Linux x86-64.

**Status:** PARTIAL. Gate document: `docs/PHASE_3_7_RUNTIME_AUDIT.md`.

### Key findings

| Finding | Status | Evidence |
|---------|--------|----------|
| `libroblox.so` (unpacked) loads via dlopen | PASS | Exit code 0; `JNI_OnLoad@@LIBROBLOX` called; returns `JNI_VERSION_1_6` |
| `nativeAppBridgeV2StartAppWithParams` | FAIL | SIGSEGV at addr=0x140; crash at `+0x242cc9c` after `NewWeakGlobalRef` |
| Packed `libroblox.so` loads | FAIL | SIGSEGV at entry (exit 139); DT_ANDROID_RELA not handled by glibc |
| Roblox APK available | BLOCKED | No APK; only `libroblox.so` extracted |
| Real ART runtime on Linux | BLOCKED | JNI shim is a stand-in; no ART on Linux |
| Android graphics stack on Linux | BLOCKED | No real ANativeWindow/Surface; EGL/GLES stubs |
| Luau C API exported from libroblox.so | BLOCKED | No `lua_newstate`, `lua_pcall`, `luau_load`, etc. in `nm -D` output |

### What works with real libroblox.so

- Loader dlopens unpacked `libroblox.so` (exit=0)
- `JNI_OnLoad` is called and returns `JNI_VERSION_1_6`
- `nativeAppBridgeSetInitParams`, `nativeAppBridgeV2InitWithParams`, `nativeAppBridgeAppStart` all return successfully

### What does NOT work with real libroblox.so

- `nativeAppBridgeV2StartAppWithParams` — crashes with SIGSEGV at 0x140
- Packed `libroblox.so` — crashes at entry (exit 139)
- Full client launch — never reached; drive-app path crashes first

### Verdict

**The project is NOT close to launching Android Roblox on Linux.** The loader
infrastructure can load libroblox.so's initialization code, but cannot run the
client application due to JNI shim incompatibility, no APK, no ART, no Android
graphics stack, and Luau being internal/stripped.

### Next concrete tasks

1. Fix Phase 1.8k `sysconf` translation (`src/android_stubs/libc_provider.cpp:499`)
2. Obtain Roblox APK for build 2.748.1527/22294
3. Implement real JNI object semantics in the shim
4. Implement Android graphics stack (EGL/GLES with real Surface)

---

## 17. Phase 3.8 — Runtime Repair: Android Roblox on Linux x86-64 (PARTIAL)

**Objective:** Fix runtime issues preventing Android Roblox client launch on Linux.

**Status:** PARTIAL. Gate document: `docs/PHASE_3_8_RUNTIME_REPAIR.md`.

### Fixes Applied

| Fix | Status | Evidence |
|-----|--------|----------|
| `sysconf` constant translation | PASS | `src/android_stubs/libc_provider.cpp:575-595`; bionic `_SC_PAGESIZE` (39)→glibc `_SC_PAGESIZE` (30), `_SC_PAGE_SIZE` (40)→30, `_SC_NPROCESSORS_CONF` (96)→83, `_SC_NPROCESSORS_ONLN` (97)→84, `_SC_PHYS_PAGES` (98)→85, `_SC_AVPHYS_PAGES` (99)→86. Regression test: `tests/test_sysconf_translation.sh` |
| APS2 malformed-input handling | PASS | `tests/test_apx_malformed.sh`; 6 cases (bad magic, truncated SLEB128, negative group size, group size larger than stream, empty stream, valid stream) |

### What Works with Real libroblox.so

- Loader dlopens unpacked `libroblox.so` (exit=0)
- `JNI_OnLoad` is called and returns `JNI_VERSION_1_6`
- `nativeAppBridgeSetInitParams`, `nativeAppBridgeV2InitWithParams`, `nativeAppBridgeAppStart` all return successfully
- `sysconf` translation correctly maps bionic constants to glibc equivalents

### What Does NOT Work with Real libroblox.so

- `nativeAppBridgeV2StartAppWithParams` — crashes with SIGSEGV at 0x140
- Packed libroblox.so — crashes at entry (exit 139) due to DT_ANDROID_RELA
- Full client launch — never reached; drive-app path crashes first

### Verdict

**The project is NOT close to launching Android Roblox on Linux.** The loader
infrastructure can load libroblox.so's initialization code, but cannot run the
client application due to JNI shim incompatibility, no APK, no ART, no Android
graphics stack, and Luau being internal/stripped.

### Next Concrete Tasks

1. Obtain Roblox APK for build 2.748.1527/22294 (external; requires Roblox account)
2. Implement real JNI object semantics in the shim (very large; requires ART)
3. Implement Android graphics stack (EGL/GLES with real Surface) (large)
4. Implement Bionic libc on Linux (very large; replace glibc forwarders)

## 17. Phase plan

See the phase list in `README.md` and `docs/ROADMAP.md`. Each phase ends with
a GATE; stop and wait for owner confirmation before proceeding to the next
phase.
