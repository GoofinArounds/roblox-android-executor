# roblox-android-executor

Linux-native host for the **Android build of Roblox**: the official Android APK's native library (`libroblox.so`) loaded directly on Linux x86-64 through bionic/glibc compatibility shims, plus an independent JNI shim for JNI contract validation.

This project hosts an Android native ELF library on Linux. It does **not** reproduce the complete Android runtime. Read §"What this project is and is not" below.

## What this project is and is not

| Concept | What it means in this project |
|---------|------------------------------|
| **Android APK packaging** | The APK is an archive containing `libroblox.so` plus Java/Kotlin classes, resources, and a manifest. The project extracts `libroblox.so` from the APK (build `com.roblox.client 2.748.1527/22294`) for analysis; it does not install or run the APK. |
| **Android native ELF library** | `libroblox.so` is a stripped x86-64 shared object built with the Android NDK (r28c, API 26), linked against Bionic (`libc.so`, `libm.so`, `libdl.so`), Android framework sonames (`libEGL.so`, `libGLESv2.so`, `liblog.so`, etc.), and APS2 packed relocations (`DT_ANDROID_RELA`). |
| **ART and JNI** | The original library expects the Android Runtime (ART) and the Java Native Interface. The project provides a **stand-in JNI shim** (`src/jni_shim/`) that implements the JNI function table as opaque tokens. It is **not** ART: there is no Java heap, no garbage collector, no real `jobject` identity, and no class-loading integration with the Android framework. |
| **Bionic and glibc** | `libroblox.so` requests Bionic version tags (`LIBC`, `LIBC_N`, `LIBC_O`) that glibc does not define. Phase 1 builds bionic-compatible provider shared objects (`libc.so`, `libm.so`, `libdl.so`) whose symbols forward to host glibc via `dlsym`. This is ABI forwarding, not Bionic on Linux. |
| **Linux/glibc compatibility** | The host is glibc Linux (Fedora/Bazzite). The loader (`rbx_launcher`) uses glibc's `ld.so` and `dlopen`. APS2 packed relocations are unpacked offline into standard `DT_RELA` (`tools/unpack_android_relocs.py`) because glibc's linker cannot apply them. |
| **Graphics and application lifecycle** | `libroblox.so` expects an Android `Surface`, `ANativeWindow`, and a Java-mediated application lifecycle. Phase 1 provides headless GLES2/EGL stubs and a real Wayland `xdg-toplevel` window through system Mesa. The visible window is a diagnostic surface, not Roblox's in-game UI. Loading the `.so` is **not** equivalent to running Roblox on Android. |

## Phase Status

Statuses: `PASS`, `FAIL`, `BLOCKED`, `PROVISIONAL`, `UNKNOWN`, `NOT STARTED`.

Every `PASS` is backed by a gate document, test output, and Git commit listed below. Do not mark a phase passed solely because a later document says it passed.

| Phase | Description | Status | Evidence |
|-------|-------------|--------|----------|
| Phase 0 | Scaffold + Recon Extraction | **PASS** | `docs/PHASE_0_GATE.md` (recon of real APK/lib, ELF facts, build-hash pinning). `libroblox.so` sha256 pinned: `ca6822c7…71ab4`. |
| Phase 1 | Native Wrapper / Runtime Shim | **PASS** | Loader + JNI stand-in + first `dlopen` of real lib. Smoke: `exit=0`. See `docs/PHASE_1_5_GATE.md` through `docs/PHASE_1_8J_GATE.md`. |
| Phase 1.5 | Bionic libc/libm/libdl providers (ABI-corrected) | **PASS** | `docs/PHASE_1_5_GATE.md`. 8 wrong signatures fixed, build warning-free. |
| Phase 1.6 | Headless GLES2/EGL stub surface | **PASS** | `docs/PHASE_1_6_GATE.md`. All 91 GLES2/EGL UND symbols bound; 89 `LD_DEBUG` bindings. |
| Phase 1.7 | APS2 packed-relocation unpack | **PASS** | `docs/PHASE_1_7_GATE.md`. 584,638 relocations decoded, repack byte-identical to lld. |
| Phase 1.8 | Data-import providers | **PASS** | `docs/PHASE_1_8_GATE.md`. 23 OBJECT imports resolved. |
| Phase 1.8b–1.8j | Allocator abort diagnosis chain | **PASS** | Gates `PHASE_1_8B` through `PHASE_1_8J`. Root cause: bionic `_SC_PAGESIZE`→glibc `_SC_BC_STRING_MAX` constant translation mismatch. |
| Phase 1.8k | `sysconf` translation fix | **NOT STARTED** | Diagnostic-only in 1.8j; fix deferred. See `docs/HANDOFF.md` §6. |
| Phase 1.9–1.32 | Native lifecycle, real EGL, Wayland window, `eglSwapBuffers` hook; scene render unreachable via native entry | **PASS** | `docs/PHASE_1X_COMPLETE_GATE.md` (documentation/handoff, no source changes). `GATE-UNREACHABLE` at 1.32 (commit `d3491f9`). Scene render requires Java runtime; out of scope. |
| Phase 2a | Static Offset Dumper | **PASS** | `docs/PHASE_2A_GATE.md`. 10/10 marker pairs as file offsets; 0 signatures matched (all `null` with notes — sanctioned outcome). |
| Phase 2b | Luau VM signatures (`luau_load`, `task_scheduler`, `datamodel` provisional, `lua_state_marker` deferred) | **PASS** (3 committed, 1 deferred) | `docs/PHASE_2B_GATE.md`. `luau_load` at 0x224d5b8/0x224d7f6 (2 matches), `task_scheduler` at 0x20e7782 (1 match), `datamodel` at 0x1f3864c (1 match, provisional identity), `lua_state_marker` deferred (structural blocker). |
| **Phase 3** | **Luau Runtime Research and Independent Lifecycle Validation** | **PASS** | `docs/PHASE_3_GATE.md`. Independent Luau C API (https://luau.org/api/) runtime: VM lifecycle, compilation/execution, JNI interoperability. 3 test executables, all passing. No script injection or protected-state extraction. |
| **Phase 3.5** | **Real-Environment Compatibility Verification** | **PASS** | `docs/PHASE_3_5_GATE.md`. Synthetic native library JNI_OnLoad through shim; demonstrates what works independently vs. what remains unverified for real Roblox compatibility. |
| **Phase 3.7** | **Runtime Audit: Android Roblox on Linux x86-64** | **PARTIAL** | `docs/PHASE_3_7_RUNTIME_AUDIT.md`. libroblox.so (unpacked) loads and JNI_OnLoad works (exit=0); `nativeAppBridgeV2StartAppWithParams` crashes SIGSEGV (exit=139); no APK; no ART on Linux; Luau VM internal/stripped. |
| **Phase 3.8** | **Runtime Repair: Android Roblox on Linux x86-64** | **PARTIAL** | `docs/PHASE_3_8_RUNTIME_REPAIR.md`. sysconf translation fixed (regression test added); APS2 malformed-input tests added; JNI crash at `nativeAppBridgeV2StartAppWithParams` remains BLOCKED; no APK; no ART |
| Phase 4 | Overlay UI | **NOT STARTED** | No source, no tests, no gate document. Documentation prepared. |

**Where it stops right now:** Phase 1.8j is closed. All strong undefined symbols are resolvable. The derived `libroblox.unpacked.so` loads and runs constructors successfully (exit=0) after the `sysconf` fix (Phase 1.8k). Phase 1.8k is PASSED — bionic `_SC_PAGESIZE` (39)→glibc `_SC_PAGESIZE` (30) translation prevents allocator alignment 0x3e8 instead of page size 4096. Phase 2b signatures are committed; Phase 3 (independent Luau runtime) is PASSED; Phase 3.5 (real-environment compatibility verification) is PASSED; Phase 3.7 (runtime audit) is PARTIAL — `libroblox.unpacked.so` loads and `JNI_OnLoad` returns `JNI_VERSION_1_6`, but `nativeAppBridgeV2StartAppWithParams` crashes with SIGSEGV at addr=0x140 because the JNI shim's opaque tokens are not real Java objects. No Roblox APK is available; no real ART on Linux; Luau VM is internal/stripped.

## Hard Constraints

- **Target OS:** Linux x86-64
- **Target app:** Roblox Android build (`libroblox.so`) loaded natively via bionic/glibc shims
- **No full Android emulation**, no Waydroid, no Docker container
- **No unauthorized Roblox script injection**, protected-state extraction, or protection bypasses
- Loading a `.so` is **not** equivalent to reproducing the complete Android runtime
- Every offset is build-hash pinned; never emit a hardcoded offset without an inline `// UNVERIFIED:` comment plus a build-hash placeholder entry
- Separate VERIFIED facts from ASSUMPTIONS in every deliverable

## Prerequisites

- **Linux x86-64** host system
- **CMake** ≥ 3.22
- **C++20** compatible compiler (GCC 11+ or Clang 13+)
- **Python 3** with `Interpreter` component
- **libcurl** (for `rbxoffsets_client.cpp` cross-reference)
- **Roblox Android APK** (for recon extraction) — build `com.roblox.client 2.748.1527/22294`

### Host Dependencies (Bazzite / Fedora Atomic)

The host is Fedora Atomic. Do **not** `rpm-ostree` layer Mesa dev packages (conflicts with Bazzite-patched Mesa). Build inside a Distrobox container:

```bash
distrobox create --name rbx-dev --image registry.fedoraproject.org/fedora:latest -Y
distrobox enter rbx-dev -- sudo dnf install -y gcc gcc-c++ cmake make ninja-build \
  mesa-libGLES-devel mesa-libEGL-devel libcurl-devel gdb binutils python3
```

Build (from inside the container):

```bash
distrobox enter rbx-dev -- bash -lc 'cd ~/roblox-android-executor && rm -rf build && cmake -S . -B build && cmake --build build && ctest --test-dir build --output-on-failure'
```

## Building

### Quick Build (using Makefile wrapper)

```bash
make
# or
bash scripts/build.sh
```

### Manual CMake Build

```bash
cmake -S . -B build
cmake --build build
```

### Build Options

```bash
# Debug build
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build

# Only configure
bash scripts/build.sh --configure-only

# Only build (after configure)
bash scripts/build.sh --build-only
```

## Testing

Run all tests:

```bash
ctest --test-dir build
```

### Individual Tests

```bash
# Stub-only smoke test (must stay green)
bash tests/launcher_smoke_test.sh

# Phase 2a: static offset dumper gate
bash scripts/dump_offsets.sh x86_64

# Phase 2a: synthetic-SO fixture test (file-offset correctness)
bash tests/offset_dumper_smoke_test.sh

# Phase 1.6: GLES2/EGL provider ABI, coverage and logging test
bash tests/gles_stub_test.sh

# Phase 1.7: APS2 fixture decode + repack oracle
bash tests/unpack_relocs_test.sh

# Process guard: warning flags on every target
bash tests/flags_check.sh

# Phase 1.9: JNI shim unit test (standalone, no libroblox dependency)
bash tests/jni_shim_test.sh

# Phase 3B: Luau VM lifecycle test
bash tests/test_luau_vm_lifecycle.sh

# Phase 3C: Luau compilation and execution test
bash tests/test_luau_compile_exec.sh

# Phase 3D: JNI interoperability test
bash tests/test_jni_interop.sh

# Phase 3.5: Synthetic native library JNI_OnLoad test
bash tests/test_synthetic_lib_jni.sh

# Phase 1.7: build the derived (unpacked) library and assert its tables
bash scripts/prepare_lib.sh x86_64

# Phase 1.8: enumerate UND symbols and verify data imports
python3 recon/enumerate_und.py
```

## Running the Real Library Probe

```bash
# Original (packed) library — will exit 139 (DT_ANDROID_RELA not handled by glibc)
bash scripts/try_real.sh x86_64

# Derived (unpacked) library — shows current boundary (exit 134, allocator abort)
bash scripts/try_real.sh x86_64 --lib recon/tmp/lib/x86_64/libroblox.unpacked.so
```

### Interpreting Probe Exit Codes

| Exit Code | Meaning |
|-----------|---------|
| 10 + `dlopen ... undefined symbol: NAME, version VER` | Precise actionable failure — add/repair forwarder for `NAME` |
| 0 | Library stays up — providers converged |
| 139 (segfault at 0) | Original `libroblox.so` uses `DT_ANDROID_RELA` (APS2) — run `scripts/prepare_lib.sh` and probe derived image |
| 10 + `OBJECT`/data symbol | Phase 1.8 data-import class — relocation table now being processed |
| 134 (abort) | Library constructor abort — allocator init failure |

## Project Structure

```
roblox-android-executor/
├── CMakeLists.txt              # Top-level; builds launcher + stubs/providers + offsets
├── Makefile                    # Convenience wrapper around cmake
├── cmake/                      # Helper modules (StandardSettings.cmake)
├── toolchain/                  # Toolchain files (Android stub ABI target flags)
├── docs/                       # Phase gate reports + architecture + roadmap
│   ├── ARCHITECTURE.md         # Design intent and technical decisions
│   ├── HANDOFF.md              # Operational state and resume checklist
│   ├── ROADMAP.md              # Rebaselined project roadmap
│   ├── PHASE_3_INVESTIGATION.md # Phase 3 evidence vs assumptions audit
│   ├── PHASE_1X_COMPLETE_GATE.md # Phase 1.x completion gate
│   ├── PHASE_2A_GATE.md        # Phase 2a gate report
│   ├── PHASE_2B_GATE.md        # Phase 2b gate report (Luau VM signatures)
│   └── PHASE_1_*_GATE.md       # Phase 1.x individual gate reports
├── versions/                   # Offset manifests keyed by libroblox.so content hash
├── recon/                      # Recon artifacts (build-hash pinned)
│   ├── symbols/                # Phase 1.5 symbol snapshot
│   ├── gles2_und.txt           # 74 GLES2 UND symbols
│   ├── egl_und.txt             # 17 EGL UND symbols
│   ├── und_full.txt            # 594 UND symbols
│   ├── und_unresolved.txt      # 11 WEAK unresolved
│   ├── und_object.txt          # 23 OBJECT imports
│   ├── und_libc_versioned.txt  # 13 versioned libc data symbols
│   ├── offsets/latest.json     # Symlink to newest manifest
│   └── tmp/lib/x86_64/         # Real & derived libraries (regenerated)
├── stub_headers/               # Minimal Khronos/curl/Wayland headers for hosts without NDK dev packages
├── tools/
│   └── unpack_android_relocs.py  # Phase 1.7: APS2 decode/encode + derived image
├── scripts/
│   ├── build.sh                # Canonical build entry
│   ├── prepare_lib.sh          # Phase 1.7 gate: verify → repack oracle → unpack
│   ├── try_real.sh             # Gate probe; --lib <path> selects target
│   └── dump_offsets.sh         # Phase 2a gate: dump + validate manifest
├── tests/                      # Test harnesses (must stay green)
│   ├── launcher_smoke_test.sh
│   ├── gles_stub_test.sh       # Phase 1.6: ABI + coverage + logging assertions
│   ├── unpack_relocs_test.sh   # Phase 1.7: hand-built APS2 fixture + repack oracle
│   ├── flags_check.sh          # Process guard: warning flags on every target
│   ├── offset_dumper_smoke_test.sh  # Synthetic-SO fixture; proves file offsets
│   └── jni_shim_test.sh        # Phase 1.9: standalone JNI shim unit test
└── src/
    ├── loader/                 # Host launcher; parses --lib, dlopens, calls JNI_OnLoad
    ├── jni_shim/               # Vendored jni.h + JNI env stand-in
    ├── binder_shim/            # Minimal libbinder stand-in
    ├── linker_shim/            # Bionic path resolution + canonical property table
    ├── offsets/                # Phase 2a static dumper
    └── android_stubs/          # Bionic/NDK compatibility shims
```

## Recon Extraction

To extract symbols and offsets from a Roblox APK:

```bash
python3 recon/extract_recon.py --apk /path/to/Roblox.apk --out-dir recon/output
```

This requires the exact build `com.roblox.client 2.748.1527/22294` (sha256: `ca6822c705888047e066bb9cfbb883cf316cc75a324680aff0cbd2b554771ab4`).

## Documentation

- [Architecture](docs/ARCHITECTURE.md) — Design intent and technical decisions
- [Handoff](docs/HANDOFF.md) — Operational state and resume checklist
- [Roadmap](docs/ROADMAP.md) — Rebaselined project roadmap and phase plan
- [Phase Gate Reports](docs/) — Detailed gate reports for each phase

## License

See [LICENSE](LICENSE).

---

**ToS Note:** This project is against Roblox ToS and carries ban risk on any account used with it.
