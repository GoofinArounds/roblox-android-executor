# Architecture

Phase 0 status: draft. Living document, updated per phase.

## Target runtime model

The executor loads the Roblox Android client's native libraries directly on
a Linux x86-64 host. The client was written against Bionic, ART and the
Android runtime; the executor must supply the pieces the Linux process would
otherwise lack.

## Module boundaries

- `loader` — entry point that resolves and dlopens `libroblox.so` plus its
  dependency chain, with bionic-compatible path resolution, TLS setup, and
  `__system_property_get` / libc gap shims. Phase 1.
- `linker_shim` — bionic-compatible linker path resolution and TLS. Phase 1.
- `jni_shim` — JNI environment shim (libjnivm integration or equivalent). Phase 1.
- `binder_shim` — minimal Binder IPC shim. Phase 1.
- `art_substitute` — ART substitute pieces needed to boot the VM layer. Phases 1-2.
- `executor` — in-process injection and Luau execution core. Phase 3.
- `overlay` — EGL `eglSwapBuffers` hook, Dear ImGui backend, input handling. Phase 4.

## Reference projects mapping

- Cordial — Android Roblox runtime on Linux (bionic linker + JNI shims).
- Nuah — Linux executor, claimed internal injection vs Android binary.
- libjnivm — JNI VM substitute.
- roblox-offset-dumper — automated offset extraction for `libroblox.so`.
- rbxoffsets.com — community Android offsets per build hash.
- Dobby / And64InlineHook — in-process hooking.
- KittyMemory — memory patching.
- Zygisk + Dear ImGui overlay templates — EGL hooking pattern.
- sUNC / UNC — compatibility standards; implement against the test suite.

## Phase 1 — JNI header stand-in

The Linux x86-64 host has no Android NDK, so Phase 1 vendors a minimal
host-side JNI API subset at `src/jni_shim/jni/{jni.h,jni_md.h}`. It defines the
`JNIEnv` / `JavaVM` interface tables, JNI version constants and the
`JNI_OnLoad` entry contract used by the launcher and the stub build. The real
NDK r28c headers must replace the stand-in before Phase 3 Luau execution.

## Phase 1 — Android stub strategy

`libroblox.so` (real build 2.748.1527-22294, x86-64, NDK r28c) has exactly
three classes of DT_NEEDED entries:

1. Android framework sonames — `libandroid.so`, `liblog.so`, `libOpenMAXAL.so`,
   `libmediandk.so`, `libGLESv2.so`, `libEGL.so`, `libOpenSLES.so`. Phase 1
   provides one stub shared library per soname under `src/android_stubs/`,
   each exporting a minimal benign surface that logs
   `[stub] libfoo: symbol_name called` via `fprintf(stderr)`. That log line is
   the Phase 1 usage report: it names exactly which Android API surface
   `libroblox.so` is reaching for.
2. Bionic libc sonames — `libdl.so`, `libm.so`, `libc.so`. glibc has no `libdl.so`
   / `libm.so` / `libc.so` dev SONAMEs (only versioned `libc.so.6` etc.), so
   Phase 1 ships empty soname stubs for these three to prove resolution.
3. Nothing else (no ART, no `libnativehelper`, no Android runtime sonames).

All 10 stubs land in `${CMAKE_BINARY_DIR}/android_stubs/`; `try_real.sh` puts
that directory on `LD_LIBRARY_PATH` for the real-binary probe.

## Phase 1 — VERIFIED finding: bionic symbol version tags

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
glibc's `libc.so.6` does not define those versions, so the next Phase 1/2 work
item is a bionic libc/libm/libdl provider: SONAMEs `libc.so` / `libm.so` /
`libdl.so` built with a version script defining `LIBC`, `LIBC_N`, `LIBC_O`,
whose symbols forward to the loaded glibc (via `dlsym` on the global scope).
The Phase 1 gate error below names the first such symbol.

## Phase 1 — gate reinterpretation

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

## Phase 1 risk entry

- libroblox.so and libbacktrace-native.so both statically link OpenSSL. On glibc, symbol interposition between the two may cause the wrong EVP_*/X509_* to resolve. Loader shim must consider per-.so symbol scoping (RTLD_LOCAL + handle-scoped dlsym), not RTLD_GLOBAL).

- Phase 0 finding (real build 2.748.1527-22294): the cross-library symbol
  collision scan (`symbol_collisions`) returned EMPTY, so no bare-symbol
  interposition hazard exists between the scanned native libraries in this
  build. The OpenSSL interposition risk above is therefore downgraded for
  Phase 1: the loader shim does not need to defend against cross-.so OpenSSL
  symbol resolution in this build, though RTLD_LOCAL + handle-scoped dlsym
  remain the default plan.

## Phase 2 note

- libtrampoline.so has 0 exports on all three ABIs. It is either a stub, or its useful symbols are hidden (not in .dynsym). Phase 2 must inspect the .symtab via objcopy/nm -a rather than assuming it is empty.

- Phase 0 finding (real build 2.748.1527-22294): libbacktrace-native.so still
  exports bare `Initialize`, `Disable`, `Crash`, `DumpWithoutCrash`; they did
  not collide with anything in this build. Phase 3 hooking must still use
  dlsym(handle, name), never dlsym(RTLD_DEFAULT, name). Keep that rule.

## Phase plan

See the phase list in `README.md`. Each phase ends with a GATE; stop and wait
for owner confirmation before proceeding to the next phase.

## Duplicate-symbol resolution (`__system_property_get`)

Two modules can provide `__system_property_get`: the launcher (via
`linker_shim.cpp`, exported by `-rdynamic`) and the bionic `libc.so` provider
(the versioned `__system_property_get@LIBC` that `libroblox.so` actually
requests). Left alone, they are two independent tables: the launcher's copy wins
for unversioned lookups, the provider's copy wins for versioned lookups, and the
two can silently disagree.

Resolution: **one canonical table**, `rbx_system_property_get` in
`linker_shim.cpp`. The launcher exports it; the provider declares it
`__attribute__((weak))` and forwards to it. Consequences:

- Versioned `__system_property_get@LIBC` (what the real lib binds to) →
  provider forwarder → `rbx_system_property_get`.
- Unversioned `__system_property_get` (stub smoke path) → launcher wrapper →
  the same `rbx_system_property_get`.
- If the provider is ever loaded without the launcher, the weak reference is
  null and the forwarder reports "not found" instead of inventing a second
  table.

Chosen over the reverse direction (provider canonical, launcher forwards)
because the launcher is the executable and is guaranteed present; a provider-
canonical table would need the launcher to dlopen the provider before it could
read properties.

### Load-order invariant that makes the weak forward valid

The weak forward is correct **only** because `libc.so` is never loaded on its
own. `rbx_launcher` always reaches it through `libroblox.so`'s `DT_NEEDED`
chain, and the launcher (the executable) always exports
`rbx_system_property_get` via `-rdynamic` before that dlopen happens. The weak
reference therefore resolves at load time.

Load the provider **standalone** — `dlopen("libc.so")` from a test, an `ldd`
style probe, or linking it into a tool as an ordinary shared dependency — and
the weak reference resolves to NULL and the forwarder reports "not found". That
is the intended failure, not a bug. Practical rules:

- Do not write a test that exercises `libc.so` without `rbx_launcher` and expect
  property lookups to succeed.
- Do not "fix" the weak reference by making it strong; that reintroduces the
  duplicate-table problem this section exists to prevent.
- Do not load `libc.so` by absolute path from a new entry point; go through the
  launcher so the export is in scope.

## Phase 1.6 — headless GLES2/EGL provider layer

`libGLESv2.so` and `libEGL.so` are real provider implementations now, not
placeholder stubs. Design rules that must survive:

- **Header-typed, no invented prototypes.** Both TUs include `<GLES2/gl2.h>` /
  `<EGL/egl.h>` and define inside `extern "C"`, so the compiler checks every
  definition against Khronos. This is the Phase 1.5 lesson applied up front.
- **No `RTLD_NEXT`.** There is no driver beneath this layer; forwarding would
  resolve to nothing. Every entry point is a self-contained no-op that returns
  "success" where callers branch.
- **Handle sentinels, not NULL.** `eglGetDisplay` / `eglCreateContext` /
  `eglCreateWindowSurface` return distinct static addresses; GL name generators
  return monotonic non-zero `GLuint`s. Returning NULL or 0 sends callers down
  failure branches that are not the boundary being measured.
- **One log line per symbol per process**, rate-limited by a function-local
  `static bool`. `tests/gles_stub_test.sh` asserts this rather than trusting it.
- **Enumerated coverage.** `recon/gles2_und.txt` (74) and `recon/egl_und.txt`
  (17) are the contract; `nm -D` must show exactly that set, no extras. The test
  also compiles a TU that takes the address of all 91 names using only the
  Khronos headers, which proves none of them is a vendor extension.

### The next wall is the loader, not graphics

`libroblox.so` is linked with bionic **packed relocations**
(`DT_ANDROID_RELA` / `SHT_ANDROID_RELA`, APS2). glibc's `ld.so` implements only
standard RELA/RELR, so it applies the 559 `.rela.plt` `JUMP_SLOT` entries and
silently skips the other **584,638** relocations (584,551 `R_X86_64_RELATIVE`,
65 `GLOB_DAT`, 22 `R_X86_64_64`). Every vtable pointer, `.data.rel.ro` entry and
`.init_array` constructor is therefore zero at runtime, and the loader jumps to
address 0 from the first constructor.

Diagnostic tell for next time: `readelf -r` shows only `.rela.plt`, `readelf -S`
shows `.rela.dyn` typed `ANDROID_RELA`, and the dynamic section carries tag
`0x60000011` instead of `DT_RELA`. `llvm-readelf -r` decodes the packed stream
and is the right tool for inspecting it. See `docs/PHASE_1_6_GATE.md` §7 for the
evidence and the repack options.

## Phase 1.7 — unpacking APS2 into standard RELA

**Status: implemented and gated.** `tools/unpack_android_relocs.py` converts the
APS2 stream into ordinary `Elf64_Rela` entries in a derived
`libroblox.unpacked.so`; `scripts/prepare_lib.sh` runs the whole conversion and
its assertions. See `docs/PHASE_1_7_GATE.md`.

### Decision: offline repack, not a custom loader

Three approaches were considered for making the packed relocations usable:

| Option | Verdict |
|---|---|
| **Offline repack to DT_RELA** | **Chosen.** Deterministic, testable against lld's own output, no runtime code to trust. |
| Custom in-process loader that decodes APS2 | Rejected: duplicates bionic's relocation logic, a large new bug surface inside the thing being debugged. |
| Relink with `-no-packed-relocs` | Impossible: no source. |

The repack is verified by an oracle rather than by inspection: re-encoding the
decoded list with a port of lld's grouping algorithm must reproduce the original
APS2 bytes **exactly**. That makes the format understanding falsifiable, which a
"it loads now" claim never is.

## Phase 1.8 — data symbol stubs

**Status: implemented and gated.** The Phase 1.7 APS2 fix exposed 23 `OBJECT`-type
imports that glibc's `GLOB_DAT`/`R_X86_64_64` processing now reaches:

- **10 `AMEDIAFORMAT_KEY_*`** — unversioned data pointers from `libmediandk.so`.
  Values are the literal string keys from AOSP `NdkMediaFormat.cpp` (NDK r28c,
  API 21+): `"bitrate"`, `"channel-count"`, `"color-format"`, `"frame-rate"`,
  `"height"`, `"i-frame-interval"`, `"mime"`, `"sample-rate"`, `"stride"`,
  `"width"`. Declared in `NdkMediaFormat.h` as `extern const char*`, so the
  definitions are writable `const char*` pointers matching that exact width.

- **13 versioned libc data symbols** — `environ`, `stdin`, `stdout`, `stderr`,
  `__sF`, `__stack_chk_guard`, `in6addr_any`, `in6addr_loopback`, `optarg`,
  `optind`, `daylight`, `timezone`, `tzname`. All exported by
  `build/android_stubs/libc.so` with correct version nodes (`LIBC`, `LIBC_N`).

The `__sF` symbol is bionic-specific (glibc does not export it). It is defined
as a static array `unsigned char __sF[3 * 256]` in `libc_provider_extra.cpp`,
with `stdin`/`stdout`/`stderr` pointing at offsets 0, 256, 512 respectively.
Tagged `// UNVERIFIED: __sF-as-FILE*-array` — the size and layout are guessed
from bionic's `FILE` structure; if the real library accesses fields beyond the
pointers, this may need adjustment.

### glibc resolve-then-apply ordering and boundary sequencing

glibc's dynamic linker **resolves all symbols first, then applies relocations**.
This means:

1. The `DT_RELA` table is fully decoded and every `GLOB_DAT`/`JUMP_SLOT` target
   is resolved to an address **before** any `RELATIVE` relocation is applied.
2. If any strong undefined symbol is missing, `dlopen` fails with "undefined
   symbol" and **no relocations are applied** — not even `RELATIVE`.
3. Only when *all* symbols resolve does the linker apply `RELATIVE` fixups and
   run `.init_array` constructors.

This ordering is why the Phase 1.6 boundary was a silent SIGSEGV (missing
`GLOB_DAT` → resolution failure → no `RELATIVE` → `.init_array` stayed zero),
and why Phase 1.7's repack changed the failure mode to a named missing symbol
(resolution reached, but one symbol missing), and why Phase 1.8's data stubs
changed it again to an abort *inside* a constructor (all symbols resolved,
`RELATIVE` applied, constructors running).

**Implication for future gates:** a "symbol resolved" boundary does not prove
`RELATIVE` fixups work; a "constructor running" boundary does not prove all
constructors run. Each phase must explicitly state what the observed boundary
proves and what it leaves unproven.

### Phase 1.8b diagnostic notes

- **getentropy forwarder rationale** — The `getentropy` WEAK undefined symbol
  (one of 11 WEAK UND entries) was forwarded to glibc's `getentropy` (exported
  as `getentropy@@LIBC`). This is a mitigation for a probable silent-weak-null
  path in the bundled allocator (Scudo or variant). The Phase 1.8b probe showed
  the boundary is unchanged (classification (a): same abort), so `getentropy`
  is not the abort cause, but the forwarder remains as a correct implementation.

- **WEAK UND classification: 10 of 11 benign** — The 11 WEAK unresolved symbols
  are: 4× `ZSTD_trace_*` (conditional call pattern), 2× `__gcov_*` (coverage
  only), 4× `__start/stop_ls_rbx_dyninit{1,4}` (resolve to 0 → zero-loop;
  `dyninit2/3/5/6` present, consistent with Phase 2a's 8-of-10 extraction).
  The remaining `getentropy` is the only one with potential runtime impact.

- **At least one vs. all `RELATIVE` distinction** — Phase 1.8b frame 6
  (`libroblox.unpacked.so+0x2c70195`) proves **at least one** `RELATIVE` fixup
  executed correctly (the `.init_array` entry was fixed from 0 to real code).
  **Correctness of the full `RELATIVE` set is NOT proven** — the allocator
  global at `0x70b0980` is a pthread key with -1 sentinel (lazy-init),
  correctly handled at runtime by `cmp -1; je <init>` at 1ae98e1/1ae99a2/6a68932.
  Other `.data.rel.ro`/`.bss` entries unmeasured. A "constructor
  running" boundary does not prove all `RELATIVE` fixups are correct.

### Phase 1.8c allocator diagnostic (superseded by 1.8d)

The Phase 1.8c probe identified the abort cause as a **silent quota failure cascade (Branch F)** in libroblox's custom allocator (Scudo-like):

- **Abort site**: `0x2c70190` (call abort), return address `0x2c70195` in frame 6.
- **Call chain**: 1ae98ce (allocator init) → 1aebac5 (main alloc) → 1aebd34 (quota check) → 1aebdfa (slab refill) → 1aebeac (small slab allocator) → NULL → abort at 0x2c70190.
- **Branch A (TLS init)**: In this run 1ae98ce tail-jumped to 6a6892e and the observed TLS value was 0x7ffff5abb580 (valid). 6a6892e can return the sentinel on NULL TLS, but 1aeba45 never fired here.
- **Branch B (quota check)**: 1aebd34 compares `[heap+0xb8]` (limit) vs `[heap+b0]` (count). Return value **discarded** at 1aebcd0 (`mov 0x18(%rbx),%rdx` overwrites RAX). Limit is **0 (uninitialized)** — construction-order bug.
- **Branch C (slab refill)**: 1aebdfa → 1aebeac returns NULL because quota failure left slabs unpopulated.
- **Branch D (disabled size class)**: Not hit (entry[0x18] != 0x10008).
- **Branch F (silent quota failure)**: Limit = 0 (uninitialized) at 1aebd34 entry. Quota check passes (0 ≤ 0) but no slabs created. Return discarded at 1aebcd0 → silent cascade → slab refill returns NULL → abort.

**Key fix**: The quota limit at `[heap+0xb8]` is **0 (uninitialized)** due to a construction-order bug in libroblox. Pre-populating the limit or patching the quota check would unblock.

**Note:** This diagnosis was **superseded by Phase 1.8d**. The Phase 1.8d breakpoint sweep falsified this hypothesis. The failing 0x80 allocation **never entered 1aebd34** (quota check) — it went through 1aeb8bb → 1aeb909 → 1aebac5 and failed inside 1aebac5. See `docs/PHASE_1_8D_GATE.md` for the corrected diagnosis.

### Allocator failure paths (Phase 1.8d)

The Phase 1.8d breakpoint sweep identified two distinct failure paths in libroblox's custom allocator (Scudo-like) for the failing 0x80-byte allocation:

| Path | Entry | Condition | Outcome |
|---|---|---|---|
| **A — Normal slab path** | 1aeb8bb → 1aeb909 → 1aebac5 | TLS key initialized, normal slab allocation | **Taken** — 1aebac5 returned NULL for all observed size classes (0x21, 0x9f, 0x80); the 0x80 caller is the first to check rax == NULL and abort |
| **B — Fast-fail (TLS uninitialized)** | 1aeb8bb → 1aeba45 → 1aeda4a → 1aeb973 | TLS key uninitialized/sentinel | **Never taken** — 1aeba45 never hit |

**Phase 1.8d findings (from breakpoint sweep at 1aeb8bb, 1aeb8e5, 1aeb909, 1aeba45, 1aebac5, 1aeba26):**

1. **1aeb909 (NORMAL PATH) fired 3×** — for allocations 0x21, 0x9f, and 0x80
2. **1aeba45 (FAST-FAIL path) NEVER fired** — 0 hits
3. **1aebac5 entered twice for the failing 0x80 alloc** (initial + retry after 6a69157)
4. **1aebac5 returned NULL both times** → `1aeba26` logged failure → abort at `0x2c70190`

**Root cause (Path A):** The 0x80-byte allocation goes through the normal slab path (1aeb909 → 1aebac5) and fails inside 1aebac5 (returning NULL for all observed size classes; the 0x80 caller is the first to abort on NULL). The fast-fail path (1aeba45) was **never taken** in this run. 6a6892e can return the sentinel on NULL TLS, so Path B is not structurally impossible in general; it simply did not occur here.

**6a6892e disassembly proof:** The TLS getter at 6a6892e reads the pthread key at 0x70b0980, calls `pthread_getspecific`, and if that returns NULL falls back to the sentinel 0x6fee080. The default block is 0x70af580. 6a6892e therefore **can return the sentinel on NULL TLS**, so Path B is not structurally impossible; in the 1.8d run, however, the TLS value was valid and 1aeba45 never fired.

**Key fix for 1.8e:** The failure is in 1aebac5 (small slab allocator) returning NULL across all observed size classes (0x21, 0x9f, 0x80). Investigate 1aebeac as a general init/slab failure, not a size-class-0x80-specific bug. The slab allocator at 1aebeac (called by 1aebdfa) is the place to trace the specific NULL return path.

### Format facts that must not be re-derived from memory

- The producer is LLVM lld (`AndroidPackedRelocationSection`); the bionic *packer*
  was removed from current AOSP, so it is not a usable reference.
- `r_offset` and `r_addend` are running accumulators across the entire stream;
  `r_info` is absolute.
- A group without `HAS_ADDEND` resets the addend accumulator to 0.
- lld groups only runs of ≥8 relatives one word apart, and ≥3 non-relatives
  sharing `r_info` and zero addend. Grouping is not free choice: it is part of
  the byte stream.

### `d_ptr` for `DT_ANDROID_RELA`

Observed in this build: `0x17820`, a **file offset**, not a vaddr. The first
`PT_LOAD` has `p_vaddr = 0` here, so both readings coincide, but the tool does
not rely on that. Rule: a value below the first `PT_LOAD`'s `p_vaddr` cannot be a
vaddr and is treated as a file offset; otherwise translate through `PT_LOAD`.
The manifest records the observed form so a future build with a non-zero first
vaddr is checked rather than assumed.

### Derived-image invariants

- New RW `PT_LOAD` appended at EOF, `p_align = 0x1000`, `p_offset ≡ p_vaddr
  (mod p_align)`.
- Exactly one `DT_RELA` / `DT_RELASZ` / `DT_RELAENT` (the original's stray
  `DT_RELAENT` is dropped).
- `DT_ANDROID_RELA` retained and ignored; `DT_JMPREL` / `.rela.plt` untouched.
- `DT_NULL` termination preserved.
- Program header table moved into the new segment (the original had zero spare
  slots), `e_phnum` bumped. This is safe because glibc uses `PT_PHDR.p_vaddr`
  and ignores `e_phoff` when `PT_PHDR` is present; both are updated anyway.


## Why Phase 2 is split into 2a and 2b

The original Phase 2 ("offset dumper for Atlas BSS") mixed two very different
kinds of risk:

- **2a — static file analysis.** Parse `libroblox.so` on disk, turn
  `__start_`/`__stop_` symbol pairs into **file offsets**, define signatures,
  and pin results by sha256. No process, no launch, no attach. Deterministic and
  testable with a synthetic `.so` fixture.
- **2b — runtime resolver.** Actually resolve `luau_load`, `TaskScheduler`, and
  `DataModel` inside a live-ish load, which requires the GLES2 surface to be
  stubbed first (`glBindRenderbuffer` and ~60 siblings) and requires real
  reverse-engineering of the signatures.

Doing both in one phase would couple a deterministic, reviewable artifact to
unstable runtime prerequisites. So 2a ships first as a pure data product
(manifest of marker file offsets + honest signature status), and 2b is blocked
until the GLES stubs and the manual signature ID land. This keeps every gate
falsifiable: "did the offsets match the fixture?" is a yes/no question.

## Marker rule: file offset, not vaddr

A `__start_ls_rbx_*` / `__stop_ls_rbx_*` symbol's `st_value` is a **virtual
address** in the loaded image. A file-based consumer (the offset dumper, a
patch manifest, an external tool) cannot use a vaddr directly, and the two are
**not equal**: in the real 2.748.1527 build the `.data` region has a `0x8000`
delta between vaddr and file offset.

Rule: always convert through `PT_LOAD` program headers.

```
for each PT_LOAD with p_filesz != 0:
    if vaddr in [p_vaddr, p_vaddr + p_filesz):
        file_offset = p_offset + (vaddr - p_vaddr)
```

A `__stop_*` boundary may land exactly at `p_vaddr + p_filesz` (one past the
last file byte); that is a valid end marker and maps to
`p_offset + p_filesz`. `dyninit5` in this build is exactly that case. The dumper
therefore emits `start`/`stop` as file offsets (plus `start_vaddr`/`stop_vaddr`
for transparency) and never assumes `file_off == vaddr`.
