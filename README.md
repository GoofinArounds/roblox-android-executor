# roblox-android-executor

Linux-native executor for the Android build of Roblox: the official
Android APK's native libraries (`libroblox.so`) running directly on Linux
(x86-64), plus an in-process executor that injects into that process,
executes Luau scripts (target: Atlas BSS), and renders an in-game overlay
UI.

## Phase Status

| Phase | Description | Status |
|-------|-------------|--------|
| Phase 0 | Scaffold + Recon Extraction | ✅ PASSED |
| Phase 1 | Native Wrapper / Runtime Shim | ✅ PASSED |
| Phase 1.5 | Bionic libc/libm/libdl providers (ABI-corrected) | ✅ PASSED |
| Phase 1.6 | Headless GLES2/EGL stub surface | ✅ PASSED |
| Phase 1.7 | APS2 packed-relocation unpack | ✅ PASSED |
| Phase 1.8 | Data-import providers (`AMEDIAFORMAT_KEY_*`, libc data globals) | ✅ PASSED |
| Phase 1.8b | Allocator abort diagnosis (signal handler, getentropy) | ✅ PASSED |
| Phase 1.8c | Full allocator disassembly + breakpoint sweep | ✅ PASSED |
| Phase 1.8d | Discriminate 0x80-allocation failure path | ✅ PASSED |
| Phase 1.8e | NULL-return site classification | ✅ PASSED (single-site) — see `docs/PHASE_1_8E_GATE.md` |
| Phase 1.8f | `1aebdfa` NULL-reason disambiguation | ✅ PASSED — see `docs/PHASE_1_8F_GATE.md` |
| Phase 1.8g | `1aebeac` NULL-reason disambiguation | ✅ PASSED — see `docs/PHASE_1_8G_GATE.md` |
| Phase 1.8h | `1aec3a3` deep disambiguation | ✅ PASSED, rebaselined 2026-12-04 with full log — see `docs/PHASE_1_8H_GATE.md` |
| Phase 1.8i | Deepest zero-return disambiguation | ✅ PASSED, rebaselined 2026-12-04 with full log — see `docs/PHASE_1_8I_GATE.md` |
| Phase 1.8j | Classify the zero-return path in `1aeb007` | ✅ PASSED 2026-12-04 — **OTHER**: libc `sysconf` constant mismatch makes allocator alignment non-power-of-two; `1aeb007` exits at `1aeb2ea` before any `1aeb37e` call. See `docs/PHASE_1_8J_GATE.md`. |
| Phase 1.9–1.32 | Native lifecycle, real EGL, Wayland window, `eglSwapBuffers` hook; scene render unreachable via native entry | ✅ **COMPLETE** 2026-12-06 — see `docs/PHASE_1X_COMPLETE_GATE.md` |
| Phase 2a | Static Offset Dumper | ✅ PASSED |
| Phase 2b | Runtime Resolver — Luau VM signatures (`luau_load`, `TaskScheduler`, `DataModel`, `lua_state_marker`) | ⏳ **NEXT** — user-side manual IDA/Ghidra; see `docs/PHASE_2B_PROMPT.md` |
| Phase 3 | Executor Core & sUNC Compliance | ⏳ NOT STARTED |
| Phase 4 | Overlay UI | ⏳ NOT STARTED |

## Hard Constraints

- **Target OS:** Linux x86-64
- **Target app:** Roblox Android build (`libroblox.so`) loaded natively
- **No full Android emulation**, no Waydroid, no Docker container
- **Executor must be internal** (in-process), not external memory R/W only
- Every offset is build-hash pinned; never emit a hardcoded offset without
  an inline `// UNVERIFIED:` comment plus a build-hash placeholder entry
- Separate VERIFIED facts from ASSUMPTIONS in every deliverable

## Prerequisites

- **Linux x86-64** host system
- **CMake** ≥ 3.22
- **C++20** compatible compiler (GCC 11+ or Clang 13+)
- **Python 3** with `Interpreter` component
- **libcurl** (for `rbxoffsets_client.cpp` cross-reference)
- **Roblox Android APK** (for recon extraction) — build `com.roblox.client 2.748.1527/22294`

### Host Dependencies (Arch Linux example)

```bash
sudo pacman -S cmake gcc python python-pip libcurl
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

# Phase 1.7: build the derived (unpacked) library and assert its tables
bash scripts/prepare_lib.sh x86_64

# Phase 1.8: enumerate UND symbols and verify data imports
python3 recon/enumerate_und.py
```

## Running the Real Library Probe

```bash
# Original (packed) library — will exit 10 with "undefined symbol: __cxa_finalize, version LIBC"
bash scripts/try_real.sh x86_64

# Derived (unpacked) library — shows current boundary (now exit 134, allocator abort)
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
├── docs/                       # Phase gate reports + architecture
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
├── tools/
│   └── unpack_android_relocs.py  # Phase 1.7: APS2 decode/encode + derived image
├── scripts/
│   ├── build.sh                # Canonical build entry
│   ├── prepare_lib.sh          # Phase 1.7 gate: verify → repack oracle → unpack
│   ├── try_real.sh             # Gate probe; --lib <path> selects target
│   └── dump_offsets.sh         # Phase 2a gate: dump + validate manifest
├── tests/                      # Test harnesses (must stay green)
├── src/
│   ├── loader/                 # Host launcher; parses --lib, dlopens, calls JNI_OnLoad
│   ├── jni_shim/               # Vendored jni.h + JNI env stand-in
│   ├── binder_shim/            # Minimal libbinder stand-in
│   ├── linker_shim/            # Bionic path resolution + canonical property table
│   ├── offsets/                # Phase 2a static dumper
│   └── android_stubs/          # Bionic/NDK compatibility shims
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
- [Phase Gate Reports](docs/) — Detailed gate reports for each phase

## License

See [LICENSE](LICENSE).

---

**ToS Note:** This project is against Roblox ToS and carries ban risk on any account used with it.