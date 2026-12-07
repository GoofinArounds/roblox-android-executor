# Roblox Android Executor — Project Handoff

_Last updated: 2026-12-04 (UTC). Written as a session handoff; treat `docs/ARCHITECTURE.md` in the repo as the design doc and this file as the operational state. This file now lives in-repo (previously `~/Documents/roblox-android-executor-handoff.md`)._

---

## 1. What this project is

A from-scratch, Linux x86-64-native host for the **Android** build of Roblox:

- Loads the real, unmodified `libroblox.so` (Android ELF, NDK r28c, API 26) **in-process** on glibc Linux via `LD_LIBRARY_PATH`-based bionic/NDK compatibility shims.
- No emulator, no Waydroid, no Docker, no full Android userland.
- Final target: an in-process Luau executor that injects scripts into the Atlas BSS and renders an in-game overlay.

**ToS note (one line, no moralizing):** this is against Roblox ToS and carries ban risk on any account used with it.

---

## 2. Current status

| Phase | Scope | State |
|---|---|---|
| 0 | Recon of real APK/lib, ELF facts, build-hash pinning of facts | **PASSED** on `com.roblox.client 2.748.1527/22294` |
| 1 | Loader + JNI stand-in + first `dlopen` of real lib | **PASSED** (smoke green; first real failure was `__cxa_finalize, version LIBC`, exit 10) |
| 1.5 | bionic `libc`/`libm`/`libdl` provider shims so the real `.so` fully links | **PASSED** 2026-12-01 — probe reaches `glBindRenderbuffer` (GLES boundary); 418/418 versioned UND symbols exported. Then an **ABI-correctness pass** fixed 8 wrong signatures + a duplicate symbol; build is now warning-free. See `docs/PHASE_1_5_GATE.md`. |
| 1.6 | Headless `libGLESv2.so` / `libEGL.so` providers (74 + 17 UND symbols) | **PASSED** 2026-12-01 — all 91 exports header-typed and bound by the real lib (89 `LD_DEBUG` bindings); probe now crashes in `.init_array[0]` because the lib uses bionic **packed relocations** (`DT_ANDROID_RELA`) that glibc cannot apply. See `docs/PHASE_1_6_GATE.md`. |
| 1.7 | Unpack APS2 packed relocations into standard `DT_RELA` (derived image) | **PASSED** 2026-12-01 — `tools/unpack_android_relocs.py` decodes 584,638 relocations and re-encodes them **byte-identically** to lld's APS2 stream; derived `libroblox.unpacked.so` loads and fails on a named missing data import instead of jumping to 0. See `docs/PHASE_1_7_GATE.md`. |
| 1.8 | Enumerate + stub all framework data symbols; confirm versioned libc globals | **PASSED** 2026-12-01 — 23 `OBJECT` imports resolved: 10 `AMEDIAFORMAT_KEY_*` from `libmediandk.so` (literal AOSP values), 13 versioned libc data symbols exported by `libc.so`. New boundary: explicit `abort()` in library's allocator init (exit 134). See `docs/PHASE_1_8_GATE.md`. |
| 1.8b | Diagnose allocator abort (signal handler, log forwarding, getentropy) | **PASSED** 2026-12-01 — signal handler with `dladdr` backtrace installed; log forwarder emits `[liblog]`/`[libc-assert]`; `getentropy` forwarder added. New boundary: same abort (exit 134). See `docs/PHASE_1_8B_GATE.md`. |
| 1.8c | Full disassembly + breakpoint sweep of allocator abort | **PASSED** 2026-12-01 — five objdump files produced; catch-load gdb script hit breakpoints at 1ae98ce and 1aebac5; initial classification Branch F (silent quota failure) **superseded by 1.8d**. See `docs/PHASE_1_8C_GATE.md`. |
| 1.8d | Discriminate 0x80-allocation failure path (TLS fast-fail vs normal slab) | **PASSED** 2026-12-01 — gdb breakpoint sweep hit 1aeb8bb, 1aeb8e5, 1aeb909, 1aebac5, 1aeba26, 2c700d4, 2c700d9, 2c70190; fast-fail path (1aeba45) NEVER hit; normal path (1aeb909 → 1aebac5) taken for 0x80 alloc and returned NULL; 6a6892e can return the sentinel on NULL TLS, so fast-fail is not structurally impossible; however 1aeba45 never fired in this run. Classification: **A) NORMAL PATH CONFIRMED**. See `docs/PHASE_1_8D_GATE.md`. |
| 1.8e | NULL-return site classification | **PASSED** 2026-12-01 — single-site `ret@1aebd33`; six constructor-time entries test the same return. See `docs/PHASE_1_8E_GATE.md`. |
| 1.8f | `1aebdfa` NULL-reason disambiguation | **PASSED** — see `docs/PHASE_1_8F_GATE.md`. |
| 1.8g | `1aebeac` NULL-reason disambiguation | **PASSED** — see `docs/PHASE_1_8G_GATE.md`. |
| 1.8h | `1aec3a3` deep disambiguation | **PASSED**, rebaselined 2026-12-04 with full rerun log — `1aec7b7` jne is NOT taken (ZF=1); `1aecc61` target is `1aecd7d`. See `docs/PHASE_1_8H_GATE.md`. |
| 1.8i | Deepest zero-return disambiguation | **PASSED**, rebaselined 2026-12-04 with full rerun log — `1aeb007` returns 0; `1aecd26/2b/2e` are non-executed on the `r13=0` tail-jump path. See `docs/PHASE_1_8I_GATE.md`. |
| 1.8j | Classify the zero-return path in `1aeb007` | **PASSED** 2026-12-04 — **OTHER**: bionic `_SC_PAGESIZE=39` is forwarded untranslated to glibc, where 39 is `_SC_BC_STRING_MAX` and returns `1000`; the allocator computes alignment `0x3e8`, fails the power-of-two guard at `1aeb09d` → `1aeb2ea`, and returns 0 before any `1aeb37e` call. See `docs/PHASE_1_8J_GATE.md`. |
| 2a | **Static** offset dumper (file-only, no runtime) | **PASSED** 2026-12-01 — 10/10 marker pairs with real file offsets; signatures recorded as null/UNVERIFIED (no published pattern for this build); cross-reference live (HTTP 200). See `docs/PHASE_2A_GATE.md`. |
| 2b | Runtime resolver (signature work) | **PASSED** — 3 committed (`luau_load`, `TaskScheduler`, `datamodel` provisional), 1 deferred (`lua_state_marker`) |
| 3 | Luau injection | IN PROGRESS |
| 4 | Overlay UI | NOT STARTED |

**Where it stops right now:** Phase 1.8j is closed. The symbol-resolution wall is
down: all strong undefined symbols are resolvable. The derived
`libroblox.unpacked.so` (built by `scripts/prepare_lib.sh`) carries standard
`DT_RELA` and runs constructors, but the library's allocator initialization
still calls `abort()` (exit 134) because every constructor-time allocation
returns NULL.

The NULL is now traced end-to-end. Inside `1aeb007`, the size helper
`1aeb30a` returns `0x101d0`; the alignment global `[0x70b0960]` is `0x3e8`
(1000), so `1aeb09d jne 1aeb2ea` is taken and the function returns 0 **before
calling `1aeb37e`**. The only writer of `[0x70b0960]`/`[0x70b0968]` observed in
the 1.8j run is the `sysconf` store at `1ae9d20`/`1ae9d27`: the library requests bionic
`_SC_PAGESIZE` (`0x27`, 39), but the host libc shim forwards 39 to glibc,
where 39 is `_SC_BC_STRING_MAX` and returns 1000 instead of the page size
(4096). This is a **host-shim constant-translation bug**, not a relocation,
symbol, or Android-environment wall. The shim source is
`src/android_stubs/libc_provider.cpp:499`; it is intentionally **not modified**
in Phase 1.8j (diagnostic-only gate).

Phase 1.8k (fixing the `sysconf` translation) is **not started**, and Phase 1.9
is **not started**. Phase 2b (runtime resolver for `luau_load` / `TaskScheduler`
/ `DataModel` / `lua_state_marker`) is **PASSED** — 3 committed (`luau_load`,
`TaskScheduler`, `datamodel` provisional), 1 deferred (`lua_state_marker`) for
unpublished build `2.748.1527`. Phase 3 (Luau injection) is **IN PROGRESS**.

---

## 3. Repo layout

```
/home/xvolfic/roblox-android-executor/
├── CMakeLists.txt              # top-level; builds launcher + stubs/providers + offsets
├── Makefile                    # convenience wrapper around cmake
├── cmake/                      # helper modules
├── toolchain/                  # toolchain files (Android stub ABI target flags)
├── docs/
│   ├── ARCHITECTURE.md         # design intent (read this too)
│   ├── HANDOFF.md              # this file (operational state)
│   ├── PHASE_1_5_GATE.md       # Phase 1.5 gate + ABI-correctness section
│   ├── PHASE_1_6_GATE.md       # Phase 1.6 gate: GLES2/EGL providers + loader wall
│   ├── PHASE_1_7_GATE.md       # Phase 1.7 gate: APS2 unpack + repack oracle
│   ├── PHASE_1_8_GATE.md       # Phase 1.8 gate: data symbol enumeration + stubbing
│   ├── PHASE_1_8B_GATE.md      # Phase 1.8b gate: abort diagnosis (signal handler, getentropy)
│   ├── PHASE_1_8C_GATE.md      # Phase 1.8c gate: full allocator disassembly + breakpoint sweep
│   ├── PHASE_1_8D_GATE.md      # Phase 1.8d gate: 0x80 allocation path discrimination
│   ├── PHASE_1_8E_GATE.md      # Phase 1.8e gate: NULL-return site classification
│   ├── PHASE_1_8F_GATE.md      # Phase 1.8f gate: 1aebdfa NULL-reason disambiguation
│   ├── PHASE_1_8G_GATE.md      # Phase 1.8g gate: 1aebeac NULL-reason disambiguation
│   ├── PHASE_1_8H_GATE.md      # Phase 1.8h gate: 1aec3a3 deep disambiguation
│   ├── PHASE_1_8I_GATE.md      # Phase 1.8i gate: deepest zero-return disambiguation
│   ├── PHASE_1_8J_GATE.md      # Phase 1.8j gate: 1aeb007 zero-return classification (sysconf mismatch)
│   └── PHASE_2A_GATE.md        # Phase 2a gate report
├── versions/
│   └── <sha256>.json           # offsets manifest keyed by libroblox.so content hash
├── recon/
│   ├── symbols/                # build-hash-pinned symbol snapshot (Phase 1.5)
│   ├── gles2_und.txt           # Phase 1.6: 74 GLES2 UND symbols (name/version/lib)
│   ├── egl_und.txt             # Phase 1.6: 17 EGL UND symbols (name/version/lib)
│   ├── und_full.txt            # Phase 1.8: all 594 UND symbols
│   ├── und_unresolved.txt      # Phase 1.8: 11 WEAK unresolved (not blockers)
│   ├── und_object.txt          # Phase 1.8: 23 OBJECT imports
│   ├── und_libc_versioned.txt  # Phase 1.8: 13 versioned libc data symbols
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
├── tools/
│   └── unpack_android_relocs.py  # Phase 1.7: APS2 decode/encode + derived image
├── scripts/
│   ├── build.sh                # canonical build entry
│   ├── prepare_lib.sh          # Phase 1.7 gate: verify → repack oracle → unpack
│   ├── try_real.sh             # gate probe; `--lib <path>` selects the target
│   └── dump_offsets.sh         # Phase 2a gate: dump + validate manifest
├── tests/
│   ├── launcher_smoke_test.sh  # stub-only smoke test (must stay green)
│   ├── gles_stub_test.sh       # Phase 1.6: ABI + coverage + logging assertions
│   ├── unpack_relocs_test.sh   # Phase 1.7: hand-built APS2 fixture + repack oracle
│   ├── flags_check.sh          # process guard: warning flags on every target
│   └── offset_dumper_smoke_test.sh  # synthetic-SO fixture; proves file offsets
└── src/
    ├── loader/main.cpp         # host launcher; parses --lib, dlopens, calls JNI_OnLoad
    ├── jni_shim/               # vendored jni.h + JNI env stand-in
    ├── binder_shim/            # minimal libbinder stand-in
    ├── linker_shim/            # bionic path resolution + canonical property table
    ├── offsets/                # Phase 2a static dumper
    │   ├── offsets.h
    │   ├── markers.cpp         # ELF parse + __start_/__stop_ extraction (file offsets)
    │   ├── sigscan.cpp         # wildcard byte-pattern scanner
    │   ├── signatures.cpp      # signature registry (empty = UNVERIFIED)
    │   ├── version_pin.cpp     # sha256 + manifest writer
    │   ├── rbxoffsets_client.cpp  # cross-reference (libcurl, strict success)
    │   ├── dump_offsets.cpp    # CLI
    │   └── CMakeLists.txt
    └── android_stubs/
        ├── android_stub.cpp    # Android framework stubs (AAsset*, ALooper*, ...)
        ├── libc_provider.cpp   # bionic libc shim (forwarders → host glibc via dlsym)
        ├── libc_provider_extra.cpp # remaining LIBC/LIBC_N surface
        ├── libc_provider.map   # bionic version script: LIBC / LIBC_N / LIBC_O
        ├── libm_provider.cpp   # bionic libm shim (double + float math forwarders)
        ├── libm_provider.map
        ├── libdl_provider.cpp  # bionic libdl shim (dlvsym-based)
        ├── libdl_provider.map
        ├── log_stub.cpp, egl_stub.cpp, glesv2_stub.cpp,
        ├── openmaxal_stub.cpp, opensles_stub.cpp, medialndk_stub.cpp,
        └── roblox_stub.cpp
```

Build outputs land in `build/`; stubs are symlinked/copied so that `LD_LIBRARY_PATH=$BUILD_DIR/android_stubs` satisfies sonames `libc.so`, `libm.so`, `libdl.so`, `liblog.so`, `libEGL.so`, `libGLESv2.so`, etc.

---

## 4. Key technical decisions (hard-won; do not "clean up" without reading this)

1. **Provider model.** Each bionic soname is a real shared object exporting the bionic ABI surface, implemented as thin forwarders to host glibc:
   - `libc`: function pointers resolved via `dlsym(RTLD_DEFAULT, "sym")` (host glibc is already global).
   - `libm`: `dlsym(RTLD_NEXT, "sym")` — avoids self-recursion where a forwarder's name collides with glibc's.
   - `libdl`: `dlvsym(RTLD_NEXT, "sym", "GLIBC_2.34")`; `dlvsym` itself is *not* shadowed, so it is safe to call directly.
2. **Version scripts.** The real lib requests `LIBC`, `LIBC_N`, `LIBC_O` versions. Working syntax (colon-child syntax fails):
   ```
   LIBC   { global: a; b; c; local: *; };
   LIBC_N { global: ...; } LIBC;
   LIBC_O { global: ...; } LIBC_N;
   ```
   The `symver` attribute mechanism **does not work** here (it demands `name@nodename`); do not retry it.
3. **Symbol placement matters.** `__fread_chk`, `__fwrite_chk`, `__write_chk`, `in6addr_any`, `in6addr_loopback` are `LIBC_N`; `__sendto_chk` is `LIBC_O`; everything else C-runtime-ish (incl. `__memcpy_chk`, `__stack_chk_*`, `__gnu_strerror_r`, stdio globals) is base `LIBC`. A symbol only resolves if its version matches the request. **A symbol listed in two version nodes exports only under the first**, so never duplicate an entry.
4. **Map/impl drift is the #1 bug source.** Symbols frequently exist in `libc_provider.map` but have no implementation in `libc_provider.cpp` (e.g. `getsockname`, `ioctl`, `poll`, `freeaddrinfo` were map-only). Always check both files.
5. **`wchar.h` signatures are picky in C++.** `wmemchr/wmemcmp/wmemcpy/wmemmove/wmemset` must match glibc's prototypes exactly (`wchar_t` params where glibc uses them; overloads inside `extern "C"` are illegal). `wcsxfrm` takes `size_t`, not `wchar_t*`.
6. **The file has been corrupted twice by edits.** A mangled line once merged `asctime` with `strftime` (`RTLD_DEF_t` garbage). After every edit, build immediately; after two failed edits, inspect with `sed -n` rather than guessing.
7. **JNI wiring.** `g_jni_on_load(vm, nullptr)` — the reserved arg is null in the host stand-in. `JNIEnv*` typedef is placed before the interface struct in the vendored `jni/jni.h`; `GetVersion` signature corrected; `GetEnv`/`Attach*` write `*penv` via shared statics.
8. **Toolchain reality.** Nothing can be compiled or executed on the "target" in principle, but on this host the build is real: CMake + host gcc, and the probe actually runs. Every offset-free fact here is still marked VERIFIED/ASSUMPTION per the project convention.
9. **ABI, not presence (the Phase 1.5 lesson).** "The symbol is exported" is not "the symbol is correct". Include the real `<math.h>`/`<string.h>`/`<stdlib.h>` in provider TUs so the compiler checks each definition against glibc's prototype; any remaining `-Wbuiltin-declaration-mismatch` (or a hard `ambiguating`/`conflicting declaration`) is a bug, not a warning to suppress. See `docs/PHASE_1_5_GATE.md` §ABI.
10. **Two header traps found while adding those includes:**
    - glibc declares C++ const-overloads for `memchr`/`strchr`/`strrchr`/`strstr`/`strpbrk`, so the ABI-correct `char* f(const char*, ...)` definition is "ambiguating" in a `<string.h>` TU. Those five live in `libc_provider_extra.cpp` (header-light).
    - glibc >= 2.38 declares `strtol`/`strtoll`/`strtoul`/`strtoull` with `__REDIRECT` to `__isoc23_*`; a definition in a `<stdlib.h>` TU silently exports `__isoc23_strtol`. Those four also live in the header-light extra TU. `#undef` alone does **not** undo the asm alias.
11. **One canonical property table.** `rbx_system_property_get` in `linker_shim.cpp` is the single source; the launcher exports it via `-rdynamic`, and the versioned `__system_property_get@LIBC` in `libc_provider_extra.cpp` forwards to it through a **weak** reference. Both paths (unversioned launcher lookup and versioned libc.so lookup) therefore read the same table.
12. **Binding can be perfect while the image is unusable.** `libroblox.so` carries its non-PLT relocations as bionic APS2 (`DT_ANDROID_RELA`, tag `0x60000011`), not as `DT_RELA`. glibc's `ld.so` has no handler for that tag, so it applies the 559 `.rela.plt` `JUMP_SLOT` entries and skips the other **584,638** relocations (584,551 `R_X86_64_RELATIVE`, 65 `GLOB_DAT`, 22 `R_X86_64_64`). Every vtable pointer, `.data.rel.ro` entry and `.init_array` constructor reads as zero at runtime. The symptom is a `SIGSEGV` at address 0 from the first constructor, right after a fully successful symbol-binding phase — which looks like a stub bug and is not. Diagnostic tell: `readelf -r` shows only `.rela.plt`, `.rela.dyn` is typed `ANDROID_RELA`, `.init_array` is all zeros, and the dynamic section has `0x60000011` where `DT_RELA` should be. Use `llvm-readelf -r` to see the real relocation list.
13. **`add_compile_options()` only affects targets created after it in that directory scope.** `CMakeLists.txt` used to call `add_subdirectory(src)` before including `cmake/StandardSettings.cmake`, so `-Wall -Wextra -Wpedantic` never reached a single target — every "zero warnings" result before Phase 1.6 was measured with warnings off. The include now precedes `add_subdirectory`, `-Wbuiltin-declaration-mismatch` was added, and `src/android_stubs/` opts out of `-Wunused-parameter` **only** (ABI shims must match prototypes while consuming nothing). If a warning count ever reads suspiciously clean, check `build/.../flags.make`.
14. **Enumerate, then prove coverage is exact.** `recon/gles2_und.txt` (74) + `recon/egl_und.txt` (17) are the contract; `nm -D` must show exactly that set with no extras. `tests/gles_stub_test.sh` additionally compiles a TU that takes the address of all 91 names with only `<GLES2/gl2.h>`/`<EGL/egl.h>` included, which is what proves none of them is a vendor extension hiding in the UND set.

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
    — captures the next boundary. ✅ (now `exit=134`, `abort` in library allocator init)

**Next gate:** the initialization-environment wall (Phase 1.8b). The symbol
resolution is complete; the library runs constructors but aborts in its own
allocator init because a global allocator state (`0x70b0980`) remains at its
file-initial `-1`, likely due to missing Android system properties / binder
services. Phase 1.8b must prove `RELATIVE` fixups reach a working `.init_array`
entry. Phase 2b still requires manual IDA/Ghidra work for `luau_load` /
`TaskScheduler` / `DataModel` / `lua_state_marker` (0/4, unpublished build).
Neither is started.

---

## 10. Known risks / cautions

- **Edits to `libc_provider.cpp` corrupt easily** (two incidents). Prefer small, single-symbol appends at end-of-`extern "C"`; build immediately after each.
- Forwarder signatures are compiled against **host** glibc headers but called by **Android** code: widths differ (`long` is 64-bit on both, but `off_t`, `time_t`, `socklen_t` assumptions can drift). Functions taking structs by pointer are the danger zone; pass-through is safe only while the layouts agree. Flag any struct-touching forwarder with `// ABI-RISK:` in the source as they appear.
- `LD_LIBRARY_PATH` ordering is load-bearing: `build/android_stubs` must precede system paths or the host libc answers the versioned requests and the lib refuses to load.
- **Markers are reported as file offsets.** If a future consumer needs vaddrs, convert with the same PT_LOAD rule; do not assume `file_off == vaddr` (the real lib has a 0x8000 delta in its `.data` region).
- **`libroblox.unpacked.so` is disposable.** It is regenerated by `scripts/prepare_lib.sh`; never patch it by hand and never treat it as the source of truth. Its sha256 changes if the tool changes — pin facts to the **original** `libroblox.so` hash, and let the manifest record the derived hash alongside.
- **Do not "fix" the packed relocation problem at runtime.** A second loader that decodes APS2 would duplicate bionic. The offline repack is verified byte-for-byte against lld; keep it that way (see `docs/ARCHITECTURE.md`).

## Build environment (Bazzite host, recorded 2026-12-04)

Host is Fedora Atomic/Bazzite. Do NOT rpm-ostree layer mesa-lib{GLES,EGL}-devel — conflicts with Bazzite patched Mesa 26.3.1.

Build inside Distrobox container `rbx-dev` (Fedora 45): gcc 16.2.1, cmake 4.5.1, glibc 2.44, ninja, gdb 18.1, binutils 2.47, mesa-lib{GLES,EGL}-devel, libcurl-devel.

Generator: Makefiles (flags_check inspects flags.make; -G Ninja breaks it).

    distrobox enter rbx-dev -- bash -lc "cd ~/roblox-android-executor && rm -rf build && cmake -S . -B build && cmake --build build && ctest --test-dir build --output-on-failure"

Expected: 100% tests passed out of 6.

---

## Phase 1.x COMPLETE (recorded 2026-12-06)

**What 1.x delivered (1.0 → 1.32):**
- libroblox.so loads, JNI_OnLoad returns cleanly (`exit=0`)
- Class provider (FindClass, GetObjectClass, GetMethodID, etc.) fully mocked
- JNI method table populated (233 slots, all functional)
- Thread-local JNIEnv (fixes 1.11 thread crash)
- Full bionic↔glibc stub taxonomy: constants, dlsym, varargs, type widths, struct/handle translation
- Real EGL through system Mesa (`libEGL.so.1` forwarding, 17 exports intact)
- Real Wayland xdg-toplevel window, visible on screen (~1280x720, black clear color)
- `eglSwapBuffers` hook working (3 successful swaps per run)
- **Not achieved:** libroblox's scene renderer (requires Java-mediated init chain that has no drivable native entry)

**What is NOT required by the stated goal:**
The project's target ("in-process Luau executor for Atlas BSS, Dear ImGui overlay via `eglSwapBuffers` hook") needs:
- Process alive + initialized → **done (1.9)**
- `eglSwapBuffers` hook point → **done (1.30)**
- ImGui overlay drawing to our EGL surface → **achievable now**
- Luau VM access → **done (2b) — `luau_load`, `task_scheduler`, `datamodel` (provisional) signatures committed; `lua_state_marker` deferred to Phase 3

**Scene render (Roblox UI) is out of scope.** Attempting it requires a Java runtime implementation (~weeks), not on the critical path.

**Run commands:**
```
# Default path (headless, no render):
LD_LIBRARY_PATH=build/android_stubs ./build/src/rbx_launcher --lib recon/tmp/lib/x86_64/libroblox.unpacked.so

# Full render path (visible Wayland window):
LD_LIBRARY_PATH=build/android_stubs \
RBX_FAKE_SINGLETON=1 RBX_1_28_DIRECT=1 \
RBX_1_29_FORWARD_EGL=1 RBX_1_29_DRIVE=1 RBX_1_30_WAYLAND=1 \
./build/src/rbx_launcher --lib recon/tmp/lib/x86_64/libroblox.unpacked.so --drive-app
```

**Known cosmetic issue:** window clears to black, not green as 1.30 gate claimed. `glClearColor` may not be reaching the Wayland-surface context. Fix deferred; not required for Luau/ImGui.

**Next phase: 3 — Luau injection.**

2b is PASSED — `luau_load` (2 matches), `task_scheduler` (1 match), and `datamodel` (1 match, provisional identity) signatures committed; `lua_state_marker` deferred to Phase 3 (requires live `lua_State*` from a firing Luau call).

Build `2.748.1527` is unpublished on rbxoffsets.com (latest published: `2.738.1397`). Signatures were extracted via manual IDA/Ghidra/objdump work; see `docs/PHASE_2B_GATE.md`.
