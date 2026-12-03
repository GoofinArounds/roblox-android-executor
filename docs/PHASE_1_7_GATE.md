# Phase 1.7 Gate Report — unpacking bionic APS2 relocations

**Outcome: PASSED.** `libroblox.so` can now be loaded by glibc's `ld.so` well
enough to *walk its entire relocation table*. The `.init_array[0]` SIGSEGV that
defined the Phase 1.6 boundary is gone; the loader now stops on a named, missing
data import instead of jumping to address 0.

The original APK library is **untouched** (`sha256` verified below). Everything
in this phase operates on a **derived** file, `libroblox.unpacked.so`, produced
by `tools/unpack_android_relocs.py`.

---

## 1. What was built

| Path | Purpose |
|---|---|
| `tools/unpack_android_relocs.py` | APS2 decoder, encoder, and derived-image writer. Modes: `--verify`, `--repack`, `--unpack`. |
| `scripts/prepare_lib.sh` | Runs verify → repack oracle → unpack → `readelf` assertions in one gate. |
| `scripts/try_real.sh` | Now accepts `--lib <path>`; default target is still the original, never switched silently. |
| `tests/unpack_relocs_test.sh` | 20 assertions: hand-built fixture decode, fixture repack oracle, real-library decode, real-library repack oracle, derived dynamic tags. |
| `tests/flags_check.sh` | Permanent process guard for the Phase 1.6 warning-flag defect (see §7). |
| `CMakeLists.txt` | Both new tests registered with CTest. |
| `versions/ca6822c7….json` | New `reloc_repack` block recording the decoded/derived facts. |

---

## 2. The format, sourced rather than remembered

The Phase 1.6 registry note said "source first, code second", and that mattered:
my first attempt to decode the stream by guessing the field order produced a
count of 584,638 followed by a single zero byte — directionally right, formally
wrong. The correct specification came from the two places that actually matter:

- **Consumer:** `platform/bionic/linker/linker_relocs.h` (the APS2 decoder).
  Note that the *packer* was removed from current bionic; it no longer exists in
  the tree, so "read the packer" would have been a dead end.
- **Producer:** LLVM lld's `AndroidPackedRelocationSection` in
  `lld/ELF/SyntheticSections.cpp`. lld is what Android links with, so lld's
  encoder is the authoritative producer for this file.

The layout lld emits, and the tool implements:

```
'APS2'
SLEB128  relocation_count
SLEB128  initial r_offset
repeat group:
    SLEB128  group size            (number of relocations in the group)
    SLEB128  group flags
    if GROUPED_BY_OFFSET_DELTA:             SLEB128 r_offset delta  (shared)
    if GROUPED_BY_INFO:                     SLEB128 r_info          (shared)
    if GROUPED_BY_ADDEND and HAS_ADDEND:    SLEB128 r_addend delta  (shared)
    per relocation:
        if not GROUPED_BY_OFFSET_DELTA:     SLEB128 r_offset delta
        if not GROUPED_BY_INFO:             SLEB128 r_info
        if HAS_ADDEND and not GROUPED_BY_ADDEND: SLEB128 r_addend delta
```

Flags are `GROUPED_BY_INFO=1`, `GROUPED_BY_OFFSET_DELTA=2`,
`GROUPED_BY_ADDEND=4`, `GROUP_HAS_ADDEND=8`.

The two details that are easy to get wrong and that the oracle pins down:

- `r_offset` and `r_addend` are **running accumulators across the whole stream**,
  not per-group. `r_info` is always absolute when not grouped.
- A group **without** `HAS_ADDEND` resets the addend accumulator to 0. lld does
  this after grouped non-relative relocations (whose addends are necessarily 0),
  and a decoder that skips the reset desynchronises immediately.

lld's grouping thresholds are also part of the bytes: relatives are grouped into
runs only when ≥8 relocations sit exactly one word apart; non-relatives are
grouped only when ≥3 share `r_info` **and** (for RELA) share addend 0. The tool
reproduces these decisions, which is what makes `--repack` meaningful.

---

## 3. The correctness oracle

`--repack` decodes the stream, re-encodes it with the ported lld algorithm, and
requires **byte-for-byte equality** with the original APS2 bytes:

```
OK: repacked 584638 relocations into 2136954 bytes, byte-identical to
    the APS2 stream in recon/tmp/lib/x86_64/libroblox.so
```

That is the strongest available statement about the decoder: every one of the
2,136,954 original bytes — magic, counts, every group boundary, every SLEB128
delta, every addend reset — is reproduced from the relocation list alone. It is
not a round-trip through the tool's own encoder on the tool's own output; the
input was produced by lld, independently.

This oracle is also why **offline repack** was chosen over the alternatives
(see `docs/ARCHITECTURE.md`): a custom in-process loader would duplicate bionic
and add a whole new bug surface, and relinking with `-no-packed-relocs` is
impossible without source.

---

## 4. Decoded content of build 2.748.1527

Source: `recon/tmp/lib/x86_64/libroblox.so`,
`sha256 ca6822c7…71ab4` (unchanged by this phase).

```
stream     : RELA tag 0x60000011 at 0x17820 (2,136,954 bytes)
relocations: 584,638 (declared 584,638, consumed 2,136,954, trailing 0)
  R_X86_64_RELATIVE  584,551
  R_X86_64_GLOB_DAT       65
  R_X86_64_64             22
  R_X86_64_JUMP_SLOT     559   (from .rela.plt, already applied by glibc)
```

First relocation `0x6ac5e70` type 8 addend `0x3d8eb2`; last `0x7009510` type 1
addend 0. These match `llvm-readelf -rW`, which decodes the same stream, so two
independent implementations agree.

### `d_ptr` semantics — observed form

`DT_ANDROID_RELA`'s `d_ptr` is `0x17820`, which is a **file offset**, not a
virtual address: the first `PT_LOAD` starts at vaddr 0 here, so the two readings
coincide numerically, but in general they need not. The tool supports both, with
a documented rule: if the value is below the first `PT_LOAD`'s `p_vaddr` it
cannot be a vaddr, so it is treated as a file offset; otherwise it is translated
through `PT_LOAD`. The observed form for this build is recorded as **file
offset** in the versions manifest.

---

## 5. Derived image construction

`libroblox.unpacked.so` is the original file with a new RW `PT_LOAD` appended:

```
PHDR     0x70cc000  vaddr 0x8090000  (phdr table moved here)
DYNAMIC  0x70cc230  vaddr 0x8090230  0x250 bytes
LOAD     0x70cc000  vaddr 0x8090000  0xd61e50  RW  align 0x1000   <- new
.rela.dyn 0x70cc480  vaddr 0x8090480  0xd619d0 (584,638 × 24)     <- new
```

Design constraints that hold:

- New segment `p_offset ≡ p_vaddr (mod 0x1000)` — both `0x70cc000` and
  `0x8090000` are page-aligned, so the mapping is valid.
- `p_align = 0x1000` on the new segment, smaller than the existing `0x4000`,
  which is legal and avoids the original's alignment padding.
- `DT_RELA` / `DT_RELASZ` / `DT_RELAENT` present **exactly once** each. The
  original shipped a stray `DT_RELAENT` with no `DT_RELA`; the writer drops all
  existing standard RELA tags before adding its own, so readers never see a
  duplicate.
- `DT_ANDROID_RELA` / `DT_ANDROID_RELASZ` are deliberately left in place. glibc
  ignores unknown dynamic tags, and keeping them means the derived file still
  describes its own provenance.
- `DT_JMPREL` / `DT_PLTRELSZ` / `DT_PLTREL` and `.rela.plt` are untouched; the
  559 `JUMP_SLOT` entries keep loading exactly as before.
- `DT_NULL` termination intact — the dynamic array is rebuilt in the new segment
  and terminated.

### Moving the program header table

The original had exactly 9 phdrs with `PT_PHDR.p_filesz = 0x1f8` = 9 × 56, i.e.
**no spare slot**, and no room to grow in place. The table is therefore copied to
the new segment and `e_phnum` bumped 9 → 10, and `e_phoff` points at the new
location.

This is safe because of how glibc actually locates the phdr table: with `PT_PHDR`
present it uses `l_addr + p_vaddr` and **ignores `e_phoff`** (`elf/dl-load.c`);
only when `PT_PHDR` is absent does it pread from `e_phoff`. The tool updates both
consistently, so either path agrees. Section headers also move to EOF with
`e_shoff` patched, and `.dynamic` / `.rela.dyn` section entries are repointed —
cosmetic for the loader, but it keeps `readelf` honest.

---

## 6. Gate evidence

### 6.1 Original file unmodified

```
sha256(libroblox.so)          = ca6822c7…71ab4   (expected, unchanged)
sha256(libroblox.unpacked.so) = 8711043e42fcd1380d681fecd3719488f9164aaece18b82f78460dc8cdc07a9b
```

`prepare_lib.sh` is deterministic: repeated runs produce the same derived hash.

### 6.2 `scripts/prepare_lib.sh x86_64`

```
PHASE 1.7 PREPARE: PASS
```

and its steps assert, independently of the tool:

- `readelf -d` shows `DT_RELA`, `DT_RELASZ`, `DT_RELAENT`;
- `readelf -rW` histogram is exactly 584,551 / 65 / 22 / 559;
- no numeric (unrecognised) relocation type appears;
- `DT_ANDROID_RELA` is still present but a standard `DT_RELA` exists.

### 6.3 Test suite

```
PASS: 20 assertions (fixture decode, fixture repack, real decode,
      real repack, derived tags)
```

The fixture is a 22-byte APS2 stream **hand-encoded from the spec** (each byte's
derivation is commented in `tests/unpack_relocs_test.sh`) and embedded in a
minimal ELF. It is not produced by the tool's encoder, so the decode assertion
cannot inherit the tool's assumptions. The test also refuses to pass if the
assertion count drifts from 20.

### 6.4 Mutation test — the harness is not tautological

Two mutations, applied to throwaway copies:

| Mutation | Result |
|---|---|
| Negate the grouped offset delta (`offset -= …`) | fixture decode wrong **and** real `--repack` differs at byte 10 → test FAILS |
| Change lld's run threshold `MIN_RUN_LENGTH` 8 → 4 | real `--repack` produces 2,146,999 bytes vs 2,136,954 → test FAILS |

Both were caught by assertions, not by a crash. A test that passed either of
those would have been worthless.

### 6.5 CTest

`ctest --test-dir build` → **6/6 passed**:

```
1/6 extract_recon_selftest ... Passed
2/6 launcher_smoke_test ...... Passed
3/6 offset_dumper_smoke_test . Passed
4/6 gles_stub_test ........... Passed
5/6 unpack_relocs_test ....... Passed    5.63 sec
6/6 flags_check .............. Passed
100% tests passed out of 6
```

---

## 7. Process guard: the warning-flag defect

Phase 1.6 §5 established that `include(cmake/StandardSettings.cmake)` used to sit
*after* `add_subdirectory(src)`, so `-Wall -Wextra -Wpedantic` never applied to a
single target and every earlier "zero warnings" claim was unmeasurable.

A fix without a guard invites the same failure on the next target somebody adds.
`tests/flags_check.sh` now reads every `build/**/flags.make` and fails unless:

- `-Wall -Wextra -Wpedantic -Wbuiltin-declaration-mismatch` are all present in
  every one of them, and
- `-Wno-unused-parameter` appears **only** in `android_stubs` targets.

It also fails if it finds zero `flags.make` files, so an empty pass over nothing
cannot masquerade as success. Current run:

```
flags_check: 17 target(s) carry -Wall -Wextra -Wpedantic -Wbuiltin-declaration-mismatch
flags_check: -Wno-unused-parameter confined to android_stubs targets
```

This is registered in CTest, so the claim is checked on every test run rather
than being re-asserted by hand in a document.

---

## 8. New boundary (verbatim)

The original library still behaves exactly as it did at the end of Phase 1.6:

```
=== ORIGINAL (packed) ===
try_real target: /home/xvolfic/roblox-android-executor/recon/tmp/lib/x86_64/libroblox.so
scripts/try_real.sh: line 64: 40813 Segmentation fault         (core dumped) …
try_real launcher exit=139
```

The derived library no longer crashes:

```
=== DERIVED (unpacked) ===
try_real target: recon/tmp/lib/x86_64/libroblox.unpacked.so
[rbx_launcher] dlopen(recon/tmp/lib/x86_64/libroblox.unpacked.so) failed:
    recon/tmp/lib/x86_64/libroblox.unpacked.so: undefined symbol: AMEDIAFORMAT_KEY_I_FRAME_INTERVAL
try_real launcher exit=10
```

That is a fundamentally better failure. `AMEDIAFORMAT_KEY_I_FRAME_INTERVAL` is a
`GLOBAL OBJECT` import from **libmediandk.so** (NdkMediaFormat's key strings).
It could not surface before Phase 1.7: the loader never reached `GLOB_DAT`
resolution, because the table it needed to reach it did not exist in a form it
could read.

### The next import class: data, not functions

Because `GLOB_DAT` / `R_X86_64_64` relocations are now processed, the loader also
demands **data** symbols for the first time. There are 23 `OBJECT` imports:

```
libmediandk (10):
  AMEDIAFORMAT_KEY_BIT_RATE, AMEDIAFORMAT_KEY_CHANNEL_COUNT,
  AMEDIAFORMAT_KEY_COLOR_FORMAT, AMEDIAFORMAT_KEY_FRAME_RATE,
  AMEDIAFORMAT_KEY_HEIGHT, AMEDIAFORMAT_KEY_I_FRAME_INTERVAL,
  AMEDIAFORMAT_KEY_MIME, AMEDIAFORMAT_KEY_SAMPLE_RATE,
  AMEDIAFORMAT_KEY_STRIDE, AMEDIAFORMAT_KEY_WIDTH
libc (13): daylight@LIBC, environ@LIBC, in6addr_any@LIBC_N,
  in6addr_loopback@LIBC_N, optarg@LIBC, optind@LIBC, __sF@LIBC,
  __stack_chk_guard@LIBC, stderr@LIBC, stdin@LIBC, stdout@LIBC,
  timezone@LIBC, tzname@LIBC
```

Note the asymmetry: the `A*` keys are unversioned and belong to a library that
has no VERNEED entry (only `libdl`, `libm`, `libc` have version needs), while the
libc data symbols are versioned and must come from the Android `libc.so` that the
launcher already loads. Exporting a data symbol with the wrong version, or as
`RTLD_LOCAL`, will fail differently from a missing function, so this is the class
to design for next.

**Honest scope of the claim.** glibc resolves relocations before applying them,
so this run proves the 584,638-entry table is decoded and walked, and that the
`.init_array` crash is gone. It does **not** yet prove the `RELATIVE` entries
were *applied* — resolution aborts first. That observation belongs to the next
phase, once the data imports exist.

---

## 8. What this proves / What this does not prove

**Proven by Phase 1.7:**

- The 584,638-entry APS2 stream is decoded and walked by glibc's dynamic linker.
- The `.init_array[0]` SIGSEGV (address 0) is gone — constructors now execute.
- The repack oracle is byte-identical against lld's output (2,136,954 bytes).

**Not proven by Phase 1.7:**

- `RELATIVE` relocations were *applied* — resolution aborts first on the missing
  `AMEDIAFORMAT_KEY_I_FRAME_INTERVAL` symbol, so the linker never reaches the
  `RELATIVE` fixup phase. The `.init_array` crash is gone because constructors
  now run, but we don't yet know if the fixups are correct.
- `RELATIVE` application to general `.data.rel.ro` / `.bss` — unmeasured.

This observation belongs to the next phase, once the data imports exist.

---

## 9. Limits of the derived image

- It is a **derived artifact**, not a patched source of truth. It is regenerated
  by `scripts/prepare_lib.sh` and can be deleted at any time; the original is
  never written to.
- The `DT_ANDROID_RELA` stream is retained but inert. If a future loader ever
  honoured both tags, relocations would be applied twice; glibc does not, and
  the versions manifest records this.
- `REL` (`DT_ANDROID_REL`, `0x6000000f`) support exists in the tool for
  completeness, with implicit addends read from the mapped target as documented
  best-effort. It is untested against a real file because this build is RELA.
- Section headers are relocated but `.rela.dyn`'s `sh_link` points at the existing
  `.dynsym`, which is correct for these relocations.
- The derived file is ~132 MB because `DT_RELA` stores every relocation at 24
  bytes. This is expected and does not affect loading.

---

## 10. Stop

Phase 1.7 is complete and gated. Phase 1.8 (JNI / data-import providers), Phase 2b
(signature RE), and Phase 3 (Luau injection) are **not started** and are out of
scope for this report. The next boundary is the `OBJECT` import set in §8, not a
relocation problem.
