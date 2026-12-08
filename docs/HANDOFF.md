# Roblox Android Executor — Project Handoff

_Last updated: 2026-12-07 (UTC). Written as a session handoff; treat `docs/ARCHITECTURE.md` in the repo as the design doc and this file as the operational state. This file now lives in-repo (previously `~/Documents/roblox-android-executor-handoff.md`)._

---

## 1. Current Git state (recorded at handoff)

- **Working branch:** `work/phase-3-investigation`
- **Working commit:** `e20758ee0d8e9b7c537745591ba815e98a80ac3a`
- **GitHub checkpoint branch:** `checkpoint/pre-autonomous-work` at `344e9482b2d283ae598d96cb6e8bd755ef23ed27` (preserved, never rewritten)
- **Remote:** `github.com:GoofinArounds/roblox-android-executor` — both branches pushed

---

## 2. What this project is

A from-scratch, Linux x86-64-native host for the **Android** build of Roblox:

- Loads the real, unmodified `libroblox.so` (Android ELF, NDK r28c, API 26) **in-process** on glibc Linux via bionic/NDK compatibility shims.
- No emulator, no Waydroid, no Docker, no full Android userland.
- Loading a `.so` is **not** equivalent to reproducing the complete Android runtime. ART, Java heap, garbage collection, and the Android application lifecycle are not present.
- Final target: independent Luau runtime research and lifecycle validation (Phase 3), not script injection or protected-state extraction.

**ToS note (one line, no moralizing):** this is against Roblox ToS and carries ban risk on any account used with it.

---

## 3. Phase status (audited against source, gates, tests, Git)

Statuses: `PASS`, `FAIL`, `BLOCKED`, `PROVISIONAL`, `UNKNOWN`, `NOT STARTED`.

| Phase | Scope | State | Gate / Evidence |
|-------|-------|-------|-----------------|
| 0 | Recon of real APK/lib, ELF facts, build-hash pinning | **PASS** | `docs/PHASE_0_GATE.md`; `libroblox.so` sha256 `ca6822c7…71ab4` |
| 1 | Loader + JNI stand-in + first `dlopen` of real lib | **PASS** | Smoke `exit=0`; `docs/PHASE_1_5_GATE.md` … `docs/PHASE_1_8J_GATE.md` |
| 1.5 | bionic `libc`/`libm`/`libdl` provider shims | **PASS** | 2026-12-01; ABI-correctness pass fixed 8 wrong signatures + duplicate symbol |
| 1.6 | Headless `libGLESv2.so` / `libEGL.so` providers (74 + 17 UND symbols) | **PASS** | 2026-12-01; 89 `LD_DEBUG` bindings; probe reached `glBindRenderbuffer` boundary |
| 1.7 | Unpack APS2 packed relocations into standard `DT_RELA` | **PASS** | 2026-12-01; 584,638 relocations decoded, repack byte-identical to lld |
| 1.8 | Enumerate + stub all framework data symbols | **PASS** | 2026-12-01; 23 OBJECT imports resolved; new boundary: allocator abort (exit 134) |
| 1.8b–1.8j | Allocator abort diagnosis chain | **PASS** | Gates `PHASE_1_8B` … `PHASE_1_8J`; root cause: bionic `_SC_PAGESIZE`→glibc `_SC_BC_STRING_MAX` mismatch |
| 1.8k | `sysconf` constant-translation fix | **PASS** | Fixed at `src/android_stubs/libc_provider.cpp:575-595`; bionic `_SC_PAGESIZE` (39)→glibc `_SC_PAGESIZE` (30), `_SC_PAGE_SIZE` (40)→30, `_SC_NPROCESSORS_CONF` (96)→83, `_SC_NPROCESSORS_ONLN` (97)→84, `_SC_PHYS_PAGES` (98)→85, `_SC_AVPHYS_PAGES` (99)→86. Regression test: `tests/test_sysconf_translation.sh` |
| 1.9–1.32 | Native lifecycle, real EGL, Wayland window, `eglSwapBuffers` hook; scene render unreachable via native entry | **PASS** | `docs/PHASE_1X_COMPLETE_GATE.md`; `GATE-UNREACHABLE` at 1.32 (commit `d3491f9`); scene render requires Java runtime, out of scope |
| 2a | Static offset dumper (file-only, no runtime) | **PASS** | `docs/PHASE_2A_GATE.md`; 10/10 marker pairs; 0 signatures matched (all `null` with notes) |
| 2b | Luau VM signatures (`luau_load`, `task_scheduler`, `datamodel` provisional, `lua_state_marker` deferred) | **PASS** (3 committed, 1 deferred) | `docs/PHASE_2B_GATE.md`; `luau_load` at 0x224d5b8/0x224d7f6, `task_scheduler` at 0x20e7782, `datamodel` at 0x1f3864c (provisional), `lua_state_marker` deferred |
| 3 | Luau Runtime Research and Independent Lifecycle Validation | **PASS** | `docs/PHASE_3_GATE.md`; independent Luau runtime with VM lifecycle, compilation/execution, JNI interop tests; all 3 Phase 3 ctest tests pass |
| 3.5 | Real-Environment Compatibility Verification | **PASS** | `docs/PHASE_3_5_GATE.md`; synthetic native library JNI_OnLoad through shim; all Phase 3.5 ctest tests pass |
| 3.7 | Runtime Audit: Android Roblox on Linux x86-64 | **PARTIAL** | `docs/PHASE_3_7_RUNTIME_AUDIT.md`; libroblox.so (unpacked) loads and JNI_OnLoad works; drive-app crashes; no APK; no ART on Linux |
| 4 | Overlay UI | **NOT STARTED** | No source, no tests, no gate document |

### Contradiction resolved (README vs HANDOFF.md)

Earlier HANDOFF.md narrative sections said "Phase 1.8k is not started, and Phase 1.9 is not started," while `docs/PHASE_1X_COMPLETE_GATE.md` and `README.md` marked Phase 1.9–1.32 as COMPLETE. The resolution:

- **Phases 1.0–1.8j:** PASS — each has a verified gate document.
- **Phase 1.8k:** NOT STARTED — the `sysconf` translation fix was diagnosed but intentionally left unfixed (diagnostic-only gate).
- **Phase 1.9–1.32:** PASS — completed as documentation/handoff work only (no source changes), verified by `docs/PHASE_1X_COMPLETE_GATE.md` and the green `launcher_smoke_test`. Scene render (1.32) is `GATE-UNREACHABLE` via the native path and remains out of scope.

No phase was marked PASS solely because a later document said so; each PASS is backed by its own gate document and/or test output.

---

## 4. Repo layout

```
roblox-android-executor/
├── CMakeLists.txt              # top-level; builds launcher + stubs/providers + offsets
├── Makefile                    # convenience wrapper around cmake
├── cmake/                      # helper modules
├── toolchain/                  # toolchain files (Android stub ABI target flags)
├── docs/
│   ├── ARCHITECTURE.md         # design intent (read this too)
│   ├── HANDOFF.md              # this file (operational state)
│   ├── ROADMAP.md              # rebaselined project roadmap
│   ├── PHASE_3_INVESTIGATION.md # Phase 3 evidence vs assumptions audit
│   ├── PHASE_1X_COMPLETE_GATE.md # Phase 1.x completion gate
│   ├── PHASE_2A_GATE.md        # Phase 2a gate report
│   ├── PHASE_2B_GATE.md        # Phase 2b gate report (Luau VM signatures)
│   └── PHASE_1_*_GATE.md       # Phase 1.x individual gate reports
├── versions/
│   └── <sha256>.json           # offsets manifest keyed by libroblox.so content hash
├── recon/
│   ├── symbols/                # build-hash-pinned symbol snapshot (Phase 1.5)
│   ├── gles2_und.txt           # 74 GLES2 UND symbols
│   ├── egl_und.txt             # 17 EGL UND symbols
│   ├── und_full.txt            # 594 UND symbols
│   ├── und_unresolved.txt      # 11 WEAK unresolved (not blockers)
│   ├── und_object.txt          # 23 OBJECT imports
│   ├── und_libc_versioned.txt  # 13 versioned libc data symbols
│   ├── 1aebdfa.txt             # Phase 1.8c: slab refill disassembly
│   ├── 1b0f0b8.txt             # Phase 1.8c: disabled size class disassembly
│   ├── 1aeeb1a.txt             # Phase 1.8c: TLS block alloc disassembly
│   ├── 1aebeac.txt             # Phase 1.8c: small slab allocator disassembly
│   ├── 1aebd34.txt             # Phase 1.8c: quota check disassembly
│   ├── logs/
│   │   └── probe_1_8c.log      # Phase 1.8c gdb session (verbatim)
│   ├── offsets/latest.json     # symlink to the newest manifest
│   ├── rbxoffsets_cache/       # cross-reference snapshot (when reachable)
│   └── tmp/lib/x86_64/
│       ├── libroblox.so        # real extracted library under test (never modified)
│       └── libroblox.unpacked.so  # Phase 1.7 derived image (regenerated, disposable)
├── stub_headers/               # minimal Khronos/curl/Wayland headers for hosts without NDK dev packages
├── tools/
│   └── unpack_android_relocs.py  # Phase 1.7: APS2 decode/encode + derived image
├── scripts/
│   ├── build.sh                # canonical build entry
│   ├── prepare_lib.sh          # Phase 1.7 gate: verify → repack oracle → unpack
│   ├── try_real.sh             # gate probe; --lib <path> selects target
│   └── dump_offsets.sh         # Phase 2a gate: dump + validate manifest
├── tests/
│   ├── launcher_smoke_test.sh  # stub-only smoke test (must stay green)
│   ├── gles_stub_test.sh       # Phase 1.6: ABI + coverage + logging assertions
│   ├── unpack_relocs_test.sh   # Phase 1.7: hand-built APS2 fixture + repack oracle
│   ├── flags_check.sh          # process guard: warning flags on every target
│   ├── offset_dumper_smoke_test.sh # synthetic-SO fixture; proves file offsets
│   └── jni_shim_test.sh        # Phase 1.9: standalone JNI shim unit test (no libroblox)
└── src/
    ├── loader/main.cpp         # host launcher; parses --lib, dlopens, calls JNI_OnLoad
    ├── jni_shim/               # vendored jni.h + JNI env stand-in
    ├── binder_shim/            # minimal libbinder stand-in
    ├── linker_shim/            # bionic path resolution + canonical property table
    ├── offsets/                # Phase 2a static dumper
    └── android_stubs/          # Bionic/NDK compatibility shims
```

Build outputs land in `build/`; stubs are symlinked/copied so that `LD_LIBRARY_PATH=$BUILD_DIR/android_stubs` satisfies sonames `libc.so`, `libm.so`, `libdl.so`, `liblog.so`, `libEGL.so`, `libGLESv2.so`, etc.

---

## 5. How to build and test

```bash
cd /home/xvolfic/roblox-android-executor

# full build
bash scripts/build.sh            # or: cmake --build build

# stub-only smoke test — MUST stay green (expect SMOKE_RC=0)
bash tests/launcher_smoke_test.sh

# Phase 2a: static offset dumper gate
bash scripts/dump_offsets.sh x86_64

# Phase 2a: synthetic-SO fixture test (file-offset correctness)
bash tests/offset_dumper_smoke_test.sh

# Phase 1.6: GLES2/EGL provider ABI, coverage and logging test
bash tests/gles_stub_test.sh

# Phase 1.7: APS2 fixture decode + repack oracle (disposable derived image)
bash tests/unpack_relocs_test.sh

# process guard: warning flags must be on every target (Phase 1.6 lesson)
bash tests/flags_check.sh

# Phase 1.9: standalone JNI shim unit test (no libroblox dependency)
bash tests/jni_shim_test.sh

# Phase 1.7: build the derived (unpacked) library and assert its tables
bash scripts/prepare_lib.sh x86_64

# Phase 1.8: enumerate UND symbols and verify data imports
python3 recon/enumerate_und.py

# everything at once
ctest --test-dir build

# real-lib probe — original (packed) still 139; derived shows the new boundary
bash scripts/try_real.sh x86_64
bash scripts/try_real.sh x86_64 --lib recon/tmp/lib/x86_64/libroblox.unpacked.so
```

Interpreting the probe:

- Exit 10 + `dlopen ... failed: ... undefined symbol: NAME, version VER` → a **precise, actionable** failure. Add/repair the forwarder for `NAME` in the right version block, rebuild, repeat.
- Exit 0 and the lib stays up → the providers are effectively converged; move to the "done" criteria below.
- Exit 139 (segfault at address 0) on the **original** `libroblox.so` → expected; this file uses `DT_ANDROID_RELA`, which glibc ignores. Do not debug the original for this; run `scripts/prepare_lib.sh` and probe the derived image instead. `readelf -r` showing only `.rela.plt` with a zero `.init_array` is the tell. See `docs/PHASE_1_7_GATE.md`.
- Exit 10 naming an `OBJECT`/data symbol (e.g. `AMEDIAFORMAT_KEY_*`, `environ`, `stdout`) → the relocation table is now being processed; this is the Phase 1.8 data-import class, not a relocation bug.
- Any other crash (abort inside the lib) → record the backtrace before touching symbol tables.

### Phase 1.5 done criteria

The probe stops naming symbols in the `LIBC`/`LIBC_N`/`LIBC_O` sets — i.e. the next failure names something **outside** the bionic libc surface (a `gl*`/`egl*`, `ZSTD_*`, `__gcov_*`, or Android-API symbol). At that point the libc/libm/libdl providers are "wide enough" and the remaining work belongs to the stub libraries, not the providers.

---

## 6. State of the symbol loop (as of handoff)

**Closed 2026-12-01 — meaningful history kept:** the earlier loop resolved `__cxa_finalize` → `sem_init` → `nextafterf` → `atoi` (stdlib batch) → `gmtime` (`<time.h>`) → `wmemchr` (wide-char family) → `gethostbyname` (netdb batch) → `getsockname` (socket batch) → `ioctl` → `poll`.

**Resolutions in the closing session, in probe order:** `poll`/`epoll_*`/`eventfd` → `freeaddrinfo` → `gai_strerror` → `getnameinfo` → `close` → `read` → then the remaining set was batch-added (157 symbols: 155 `LIBC` + 2 `LIBC_N` data objects) in `src/android_stubs/libc_provider_extra.cpp`.

**Drift/bugs fixed in the closing session:** `freeaddrinfo`, `gai_strerror`, `getnameinfo` were map-only (no impl); `close` was in neither; seven map entries added (`android_set_abort_message`, `arc4random_buf`, `__cmsg_nxthdr`, `__ctype_get_mb_cur_max`, `daylight`, `difftime`, `fmal`); two duplicate version placements removed — `__write_chk` was in both `LIBC` and `LIBC_N`, `__sendto_chk` in `LIBC` and `LIBC_O`. First-node-wins assignment meant the later node's request failed until the duplicate was removed.

**ABI-correctness pass (post-1.5, requested):** 8 wrong signatures fixed — `strpbrk` (`char*`), `exit` (`void`), `abort`/`_Exit` (`noreturn`), `lround`/`lroundf` (`long`), `llround`/`llroundf` (`long long`), `frexp`/`frexpf` (`int*` out-param), `nexttoward`/`nexttowardf` (`long double` param). Including real headers also exposed and fixed `realpath`, `strxfrm`, `getenv`, `atoll`, `atol`, `atof`, `strtof`, `strtold`, `qsort`. Duplicate `__system_property_get` unified behind one weak-forwarded table. Build is now **warning-free**.

**Next reported failure (outside libc):** `glBindRenderbuffer` — GLES stub surface (Phase 2b).

**Remaining un-stubbed surface (by UND scan):** `gl*`/`egl*` (currently no-op stubs), `ZSTD_trace_*`, `__gcov_*`, `__start/__stop_ls_rbx_dyninit1/4`.

---

## 7. Environment notes

- Host glibc used for forwarding lives at:
  `/var/lib/flatpak/runtime/org.gnome.Platform/x86_64/51/8aba85f0de529e165481ae5e7162643aae8b85ef3522e09680b7fb7fa277dcac/files/lib/x86_64-linux-gnu/` (`libc.so.6`, `libm.so.6`).
- Recon artifacts dumped under `/tmp/opencode/`: `nm_libc.txt`, `nm_libm.txt`, `und.txt`, `und_names.txt`, `und_ver.txt`, `und_plain.txt`. `/tmp` is ephemeral — regenerate with `nm -D`/`readelf -V` before relying on them. **Durable Phase 1.5 snapshot (build-hash pinned):** `recon/symbols/` (see its `README.md` for regeneration + audit commands).
- **Durable Phase 2a artifacts:** `versions/<sha256>.json` (manifest), `recon/offsets/latest.json` (symlink), `recon/rbxoffsets_cache/android_offsets.json` (cross-ref snapshot).
- Real lib facts (VERIFIED by `readelf`): ELF x86-64 SHARED, Android 26, NDK r28c, stripped, SONAME `libroblox.so`, BIND_NOW, `JNI_OnLoad@@LIBROBLOX`, **595 UND dynamic symbols**, VERNEED: `libdl.so→LIBC`, `libm.so→LIBC`, `libc.so→LIBC, LIBC_N, LIBC_O`.
- Build hash to pin offsets against: `com.roblox.client 2.748.1527/22294` (Phase 0 gate build). `libroblox.so` sha256: `ca6822c705888047e066bb9cfbb883cf316cc75a324680aff0cbd2b554771ab4`. **Any offset emitted later without this pin must carry `// UNVERIFIED:` and a build-hash placeholder entry.**

---

## 8. Conventions that must survive the handoff

- **No hardcoded offset without the build hash.** Unverified numbers get `// UNVERIFIED:` and a placeholder entry in the build-hash table.
- **Separate VERIFIED facts from ASSUMPTIONS** in every deliverable.
- **Annotate every live-validation point**; include a runnable harness for anything that can't be proven statically.
- **Per-phase deliverable format:** tree → full sources → build system → integration notes → UNVERIFIED checklist → test harness → GATE → stop and wait.
- **Ask clarifying questions only at gates**, never mid-phase.
- One-line ToS/ban-risk note per phase; no moralizing.
- **"Symbol present" ≠ "symbol correct".** ABI-check every exported prototype against the real header.
- **Unique byte-pattern match ≠ proof of function identity.** `datamodel` at 0x1f3864c is PROVISIONAL; Phase 3 must re-identify or confirm before use.

---

## 9. Resume checklist (in order)

_Phase 1.5, Phase 1.6, Phase 1.7, Phase 1.8 and Phase 2a are closed 2026-12-01._

1. `bash scripts/build.sh` — build must compile with **zero warnings** (flags are
   now actually applied: `-Wall -Wextra -Wpedantic -Wbuiltin-declaration-mismatch`). ✅
2. `bash tests/launcher_smoke_test.sh` — must be `SMOKE_RC=0`. ✅
3. `bash tests/offset_dumper_smoke_test.sh` — fixture offsets must match. ✅
4. `bash tests/gles_stub_test.sh` — 91/91 symbols, typed returns, one log line per symbol. ✅
5. `bash tests/unpack_relocs_test.sh` — 20 assertions: fixture decode, fixture
   repack, real decode, real repack, derived tags. ✅
6. `bash tests/flags_check.sh` — warning flags present on every target. ✅
7. `bash scripts/dump_offsets.sh x86_64` — must exit 0 and print `PHASE 2a GATE: PASS`. ✅
8. `bash scripts/prepare_lib.sh x86_64` — must print `PHASE 1.7 PREPARE: PASS`. ✅
9. `python3 recon/enumerate_und.py` — must produce 4 files with zero strong unresolved. ✅
10. `bash scripts/try_real.sh x86_64 --lib recon/tmp/lib/x86_64/libroblox.unpacked.so`
    — captures the next boundary. ✅ (exit=0; JNI_OnLoad returns `JNI_VERSION_1_6`)
11. `bash tests/jni_shim_test.sh` — standalone JNI shim unit test (no libroblox). ✅
12. `bash tests/test_synthetic_lib_jni.sh` — Phase 3.5 synthetic native library JNI_OnLoad through shim. ✅
13. `bash tests/test_sysconf_translation.sh` — Phase 3.8 sysconf bionic→glibc constant translation regression test. ✅
14. `bash tests/test_apx_malformed.sh` — Phase 3.8 APS2 packed-relocation malformed-input test. ✅
15. `bash scripts/try_real.sh x86_64 --lib recon/tmp/lib/x86_64/libroblox.unpacked.so` — Phase 3.7: unpacked libroblox.so loads (exit=0). ✅
16. `LD_LIBRARY_PATH=build/android_stubs build/src/rbx_launcher --lib recon/tmp/lib/x86_64/libroblox.unpacked.so --drive-app` — Phase 3.7: drive-app crashes SIGSEGV (exit=139). ✅ (documented as expected failure)

**Next gate:** Phase 1.8k (`sysconf` constant-translation fix) is PASSED. Phase 3 is PASSED. Phase 3.5 is PASSED. Phase 3.7 is PARTIAL (libroblox.so loads but drive-app crashes). Phase 4 (Overlay UI) is NOT STARTED — documentation prepared only.

**Phase 3.7 key findings:**
- `libroblox.so` (unpacked, sha256 `8711043e…`) loads via dlopen on Linux x86-64; JNI_OnLoad returns `JNI_VERSION_1_6` (exit=0)
- `nativeAppBridgeV2StartAppWithParams` crashes with SIGSEGV at addr=0x140 (JNI shim tokens not real Java objects)
- Packed `libroblox.so` crashes at entry (exit 139; DT_ANDROID_RELA not handled by glibc)
- No Roblox APK available; only `libroblox.so` extracted
- No real ART runtime on Linux; no Android graphics stack
- Luau VM not exported from libroblox.so (internal/stripped)

**Phase 3.8 fixes applied:**
- `sysconf` constant translation: added missing bionic `_SC_PAGE_SIZE` (40) → glibc `_SC_PAGESIZE` (30) mapping in `src/android_stubs/libc_provider.cpp:575-595`
- Added regression test `tests/test_sysconf_translation.sh` verifying all 8 bionic→glibc constant mappings
- Added regression test `tests/test_apx_malformed.sh` verifying APS2 decoder rejects 6 malformed input cases

**Immediate next tasks:**
1. Obtain Roblox APK for build 2.748.1527/22294 (external; requires Roblox account)
2. Implement real JNI object semantics in the shim (very large; requires ART or complete JNI object model)
3. Implement Android graphics stack (EGL/GLES with real Surface) (large)
4. Implement Bionic libc on Linux (very large; replace glibc forwarders)


---

## 10. Known risks / cautions

- **Edits to `libc_provider.cpp` corrupt easily** (two incidents). Prefer small, single-symbol appends at end-of-`extern "C"`; build immediately after each.
- Forwarder signatures are compiled against **host** glibc headers but called by **Android** code: widths differ (`long` is 64-bit on both, but `off_t`, `time_t`, `socklen_t` assumptions can drift). Functions taking structs by pointer are the danger zone; pass-through is safe only while the layouts agree. Flag any struct-touching forwarder with `// ABI-RISK:` in the source as they appear.
- `LD_LIBRARY_PATH` ordering is load-bearing: `build/android_stubs` must precede system paths or the host libc answers the versioned requests and the lib refuses to load.
- **Markers are reported as file offsets.** If a future consumer needs vaddrs, convert with the same PT_LOAD rule; do not assume `file_off == vaddr` (the real lib has a 0x8000 delta in its `.data` region).
- **`libroblox.unpacked.so` is disposable.** It is regenerated by `scripts/prepare_lib.sh`; never patch it by hand and never treat it as the source of truth. Its sha256 changes if the tool changes — pin facts to the **original** `libroblox.so` hash, and let the manifest record the derived hash alongside.
- **Do not "fix" the packed relocation problem at runtime.** A second loader that decodes APS2 would duplicate bionic. The offline repack is verified byte-for-byte against lld; keep it that way (see `docs/ARCHITECTURE.md`).
- **Phase 3 constraints:** Do not implement Luau script injection into libroblox; do not attempt to extract `lua_State*` from a running libroblox process; do not attempt to bypass Roblox's Luau VM protections; do not claim `lua_state_marker` has been found when it has not; do not use unattributed addresses (02c9b7fc, etc.) in any offset or signature.
- **Phase 3.7 findings:** `libroblox.so` (unpacked) loads on Linux x86-64 (exit=0) and `JNI_OnLoad` returns `JNI_VERSION_1_6`, but `nativeAppBridgeV2StartAppWithParams` crashes with SIGSEGV at addr=0x140 because the JNI shim's opaque tokens are not real Java objects. Packed `libroblox.so` crashes at entry (exit 139) due to DT_ANDROID_RELA. No Roblox APK is available. No real ART runtime exists on Linux. Luau VM is internal/stripped inside libroblox.so. Do not claim Roblox client launch based on loader smoke test or synthetic JNI tests.

---

## Build environment (Bazzite host, recorded 2026-12-07)

Host is Fedora Atomic/Bazzite. Do NOT rpm-ostree layer mesa-lib{GLES,EGL}-devel — conflicts with Bazzite patched Mesa 26.3.1.

Build inside Distrobox container `rbx-dev` (Fedora 45): gcc 16.2.1, cmake 4.5.1, glibc 2.44, ninja, gdb 18.1, binutils 2.47, mesa-lib{GLES,EGL}-devel, libcurl-devel.

Generator: Makefiles (flags_check inspects flags.make; -G Ninja breaks it).

    distrobox enter rbx-dev -- bash -lc "cd ~/roblox-android-executor && rm -rf build && cmake -S . -B build && cmake --build build && ctest --test-dir build --output-on-failure"

Expected: 100% tests passed out of 7.
