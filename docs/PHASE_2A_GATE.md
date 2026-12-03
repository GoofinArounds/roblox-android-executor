# Phase 2a Gate Report — Static Offset Dumper

_Date: 2026-12-01. Build pin: `com.roblox.client 2.748.1527/22294`.
`libroblox.so` sha256: `ca6822c705888047e066bb9cfbb883cf316cc75a324680aff0cbd2b554771ab4`._
_ToS note: this project is against Roblox ToS and carries ban risk on any account used with it._

**Verdict: PASSED.** `scripts/dump_offsets.sh x86_64` exits 0 and writes a
sha256-keyed manifest with all 10 marker pairs as **file offsets**. All four
attempted signatures are recorded as `null` with notes (the sanctioned outcome:
no published rbxoffsets.com pattern exists for this build). The cross-reference
reached the live endpoint (HTTP 200) and explicitly reports that 2.748.1527 is
not published.

Scope discipline: this phase is **static file analysis only**. No process is
launched, attached to, or injected.

---

## 1. Tree of files added/changed

```
src/offsets/
├── offsets.h                  # shared types + API
├── markers.cpp                # ELF64 parse + __start_/__stop_ -> file offsets
├── sigscan.cpp                # wildcard byte-pattern scanner
├── signatures.cpp             # signature registry (empty pattern = UNVERIFIED)
├── version_pin.cpp            # SHA-256 + manifest writer
├── rbxoffsets_client.cpp      # cross-reference (libcurl; strict success)
├── dump_offsets.cpp           # CLI
└── CMakeLists.txt
src/CMakeLists.txt             # add_subdirectory(offsets)
CMakeLists.txt                 # ctest: offset_dumper_smoke_test
scripts/dump_offsets.sh        # Phase 2a gate driver + validator
tests/offset_dumper_smoke_test.sh
versions/<sha256>.json         # output manifest (generated)
recon/offsets/latest.json      # symlink (generated)
recon/rbxoffsets_cache/        # cross-ref snapshot (generated)
docs/PHASE_2A_GATE.md          # this report
```

## 2. Marker extraction — actual output

All 10 required families found. `start`/`stop` are **file offsets** derived via
`PT_LOAD`; `size` is `stop - start`.

| family | start (file) | stop (file) | size |
|---|---|---|---|
| `fflags` | `0x70a8d70` | `0x70c6128` | 119736 |
| `fstates` | `0x70c76b0` | `0x70c78f0` | 576 |
| `fvers` | `0x70c6128` | `0x70c7698` | 5488 |
| `dyninit2` | `0x70c93a8` | `0x70c93b0` | 8 |
| `dyninit3` | `0x70c78f0` | `0x70c7910` | 32 |
| `dyninit5` | `0x70c93b0` | `0x70c93b8` | 8 |
| `dyninit6` | `0x70c9398` | `0x70c93a8` | 16 |
| `cls_meta` | `0x70c7910` | `0x70c9318` | 6664 |
| `mem_meta` | `0x70c9318` | `0x70c9398` | 128 |
| `pb_defaults` | `0x70c7698` | `0x70c76b0` | 24 |

Notes:

- `pb_defaults` uses the **unprefixed** `__start_pb_defaults` /
  `__stop_pb_defaults` pair (verified with `readelf -sW`), unlike the
  `ls_rbx_`-prefixed families.
- `dyninit1` / `dyninit4` are weak UND in this build and not part of the
  required set.
- `dyninit5`'s stop vaddr sits **exactly at** the file-end of the last
  `PT_LOAD`; the dumper maps that end boundary to `p_offset + p_filesz`
  instead of failing. This is the one boundary case that needed explicit
  handling.
- The `.data` region has a `0x8000` vaddr→file-offset delta, which is why the
  file-offset rule matters.

## 3. Signatures — honest UNVERIFIED

| signature | result | note |
|---|---|---|
| `luau_load` | `null` | No published pattern for 2.748.1527 |
| `task_scheduler` | `null` | Planned marker-walk method documented; no bytes invented |
| `datamodel` | `null` | Blocked behind `task_scheduler` |
| `lua_state_marker` | `null` | Identified relative to `luau_load` |

Per the gate's acceptable branch: every attempted signature is listed with
`found_at: null` and a note; these become Phase 2b input. No pattern bytes were
invented.

## 4. Cross-reference

- Endpoint: `https://www.rbxoffsets.com/api/v1/android/offsets`
- Result: **HTTP 200** with a real-browser User-Agent.
- Published latest: `2.738.1397`. Published versions listed by the endpoint do
  **not** include `2.748.1527`, so numeric drift is not comparable. The manifest
  records `local_version_published: false`.
- Failure modes implemented and never faked: non-200 → use
  `recon/rbxoffsets_cache/` snapshot (`status: "cached"`) if present, else
  `status: "unreachable"`. No libcurl at build time → `status: "disabled"`.

## 5. Manifest schema

`versions/<sha256>.json`:

```json
{
  "hash": "com.roblox.client 2.748.1527/22294",
  "manifest_version_name": "2.748.1527",
  "manifest_version_code": 22294,
  "libroblox_sha256": "ca6822...1ab4",
  "markers": {
    "fflags": {"start": 118066544, "stop": 118186280, "size": 119736,
                "start_vaddr": 118067568, "stop_vaddr": 118187304,
                "found": true, "unverified": false}
  },
  "signatures": {"luau_load": null, "...": null},
  "unverified": ["luau_load", "task_scheduler", "datamodel", "lua_state_marker"],
  "cross_reference": {
    "status": "ok", "cached": false, "http_code": 200,
    "local_version": "2.748.1527", "local_version_published": false,
    "published_latest": "2.738.1397"
  }
}
```

(Offsets are decimal integers in the JSON; hex vaddrs are also emitted for
readability. The table in §2 is the same data in hex.)

## 6. Test harness

```bash
cd /home/xvolfic/roblox-android-executor

# 1. build (must be warning-free)
bash scripts/build.sh

# 2. synthetic-SO fixture: proves vaddr -> file offset, not symbol presence
bash tests/offset_dumper_smoke_test.sh      # expect "PASS: fixture offsets match"

# 3. Phase 2a gate
bash scripts/dump_offsets.sh x86_64         # expect "PHASE 2a GATE: PASS"

# 4. stub smoke must stay green
bash tests/launcher_smoke_test.sh           # expect SMOKE_RC=0
```

The fixture test builds a real `.so` with GNU-ld-generated
`__start_`/`__stop_` pairs, then independently derives the expected section
file offsets from `readelf -SW` and asserts the dumper's `start`/`stop`/`size`
match. That is the difference between "the symbol exists" and "the offset is
correct".

## 7. GATE

- [x] `scripts/dump_offsets.sh x86_64` exits 0.
- [x] `versions/<sha256>.json` written and keyed by content hash.
- [x] All 10 marker pairs present with `start`, `stop`, `size` (all non-empty).
- [x] Markers are **file offsets**, cross-checked by the fixture test.
- [x] Zero signatures matched, and every attempted signature is `null` with a
      note (acceptable branch).
- [x] Cross-reference report present (`ok`, HTTP 200, local version not
      published).
- [x] `recon/offsets/latest.json` symlink created.
- [x] Build warning-free; launcher smoke still green.

## 8. Stop and wait

Phase 2a is complete. Phase 2b (runtime resolver) is **not started** and remains
blocked on: **manual IDA/Ghidra work to locate
`luau_load` / `TaskScheduler` / `DataModel` for 2.748.1527**. The loader wall
(APS2 repack) and the symbol-resolution wall (data imports) are now resolved by
Phases 1.7 and 1.8. Phase 3 is not started.

## 9. Manual-RE backlog — explicit Phase 2b prerequisite

The signature registry carries four targets. All four are `found_at: null`, and
the cross-reference shows this build is **not published** by the offset
provider, so no third-party pattern exists for it yet. **0 / 4 matched.**

| signature | status | what manual RE must produce |
|---|---|---|
| `luau_load` | `null` — no published pattern | Function start offset in `libroblox.so` for 2.748.1527, confirmed by its call shape (`lua_State*`, `const char* chunkname`, `const char* chunk`, `size_t`, ...). Highest priority: everything else hangs off it. |
| `lua_state_marker` | `null` — `null` by construction | Cannot be located independently; it is defined relative to whichever `lua_State` layout `luau_load` implies. Follows `luau_load`. |
| `task_scheduler` | `null` — no published pattern | The `TaskScheduler` singleton accessor (or the pointer it returns), verified by its `Job` vector layout / `JobsStep` relationship. |
| `datamodel` | `null` — no published pattern | The `DataModel` pointer reachable from `task_scheduler`'s state, typically via a well-known member chain rather than a standalone pattern. |

Until at least `luau_load` and `lua_state_marker` are identified by hand, the
runtime resolver has nothing to resolve, and implementing it would only produce
a faster path to the same `null`. This backlog is a Phase 2b gate item, not a
Phase 2a defect: the phase's acceptable branch explicitly permits zero matches
when nothing is published.

Two consequences worth recording for whoever does the RE work:

1. **Offsets are content-addressed.** Everything is keyed by
   `sha256(libroblox.so)` = `ca6822c7…71ab4`. A Roblox update invalidates the
   table by construction; there is no version string to fall back on.
2. **The library now loads under glibc** (Phase 1.7+1.8) but aborts during
   initialization (exit 134) due to missing Android environment. Static
   identification in IDA/Ghidra is unaffected; runtime confirmation of a
   candidate offset is now possible but will hit the init-time abort.

