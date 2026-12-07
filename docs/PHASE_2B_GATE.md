# Phase 2b — Luau VM signatures — gate

**Status:** PASSED

**Verdict: `2b PASSED` (3 committed, 1 deferred).**

Phase 2b located and validated Luau VM signatures in
`recon/tmp/lib/x86_64/libroblox.unpacked.so` (sha256
`8711043e42fcd1380d681fecd3719488f9164aaece18b82f78460dc8cdc07a9b`,
build `com.roblox.client 2.748.1527/22294`) via manual objdump/Ghidra analysis
against the unpublished build. Three of four signatures committed; one
deferred to Phase 3 (structural blocker: `lua_state_marker` requires a live
`lua_State*`, which the drive-app path never produces).

---

## §1. Provenance

```text
=== 2b PROVENANCE
$ git rev-parse HEAD
3952bc40f3a25c2cd56ef0b62fedc45258e8c5cb

$ git log --oneline -3
3952bc4 2b: mark datamodel provisional (pattern unique, identity unconfirmed)
d12dcd0 2b: add TaskScheduler and DataModel signatures verified on 2.748.1527 via manual objdump
a61b743 2b: fix luau_load pattern (wildcard byte) verified on 2.748.1527 via manual objdump

$ git status --short -- docs/ README.md
(empty — committed in this gate)
```

Commits:
- `0f8bd5e` — `2b: add luau_load signature (bytecode-magic dispatcher)`
- `a61b743` — `2b: fix luau_load pattern (wildcard byte)`
- `d12dcd0` — `2b: add TaskScheduler and DataModel signatures`
- `3952bc4` — `2b: mark datamodel provisional (pattern unique, identity unconfirmed)`

---

## §2. Signatures committed

| Symbol | Pattern | Match count | Offset | Confidence | Notes |
|---|---|---|---|---|---|
| `luau_load` | `0f b6 45 a0 83 f8 1b 0f 84 ?? ?? ?? ?? 83 f8 03` | 2 | 0x224d5b8, 0x224d7f6 | medium | bytecode-magic dispatcher; both branch to internal loader 0x2255af7 |
| `task_scheduler` | `55 48 89 e5 53 50 89 fb 8a 05 ?? ?? ?? ?? 84 c0 74 ?? 8a 05 ?? ?? ?? ?? 84 c0 74 ?? 83 fb 03` | 1 | 0x20e7782 | high | singleton accessor; flags at 0x73defe0/0x73df248 |
| `datamodel` | `49 89 c7 bf 28 00 00 00 e8 ?? ?? ?? ?? 48 8d 0d ?? ?? ?? ?? 48 89 08 48 8d 0d ?? ?? ?? ?? 48 89 48 08 31 c9 48 89 48 10 48 8d 15 ?? ?? ?? ?? 48 89 50 18 48 89 48 20 4c 8d 85 ?? ?? ?? ?? 49 89 00 48 89 0c 24 48 8d 3d ?? ?? ?? ?? 48 8d 15 ?? ?? ?? ?? 48 8d 0d ?? ?? ?? ?? 4c 8d 8d ?? ?? ?? ?? 4c 89 fe e8 ?? ?? ?? ?? 48 8b bd 30 fe ff ff 48 c7 85 30 fe ff ff 00 00 00 00 48 85 ff` | 1 | 0x1f3864c | **provisional** | allocates 0x28 bytes, vtable at +0, "Workspace." at +0x18; property-descriptor registration, not DataModel-typical — Phase 3 must re-identify |
| `lua_state_marker` | — | — | — | — | **DEFERRED** — structural blocker |

Manifest:
`versions/ca6822c705888047e066bb9cfbb883cf316cc75a324680aff0cbd2b554771ab4.json`

---

## §3. Verifier section

```text
=== 2b DEFAULT LAUNCHER
$ LD_LIBRARY_PATH=build/android_stubs \
  ./build/src/rbx_launcher --lib recon/tmp/lib/x86_64/libroblox.unpacked.so
default exit=0

=== 2b DUMP_OFFSETS
markers found: 10/10
signatures:
  luau_load        found_at(off)=0x224d5b8 vaddr=0x224d5b8
  task_scheduler   found_at(off)=0x20e7782 vaddr=0x20e7782
  datamodel        found_at(off)=0x1f3864c vaddr=0x1f3864c
  lua_state_marker no match (UNVERIFIED)
  signatures matched: 3/4

=== 2b CTEST
100% tests passed out of 6
```

- Verifier confirmed HEAD `3952bc40f3a25c2cd56ef0b62fedc45258e8c5cb`
- Verifier confirmed `git status --short -- src/` empty (doc changes only)
- Verifier reran default launcher: exit 0; ctest 6/6
- Verifier verdict: `2b PASSED`

---

## §4. Audit-trail incidents (carried into Phase 3)

- `lua_state_marker` is **DEFERRED** to Phase 3, not committed as a signature.
  - Structural blocker: the drive-app path never calls `luau_load`, so the
    `lua_state_marker.js` hook at `0x2255af7` (internal loader) never fires.
  - Phase 3 turn 1: locate a Luau API function that DOES fire during normal
    init (e.g. `lua_getfield`, `lua_pushstring`, `lua_pcall`, `lua_settop`,
    `lua_newstate`, `lua_close`, `lua_tolstring`), hook it to capture a live
    `lua_State*` arg0, derive the marker from the measured `+0x08` byte, then
    run a masked uniqueness scan.
- `datamodel` committed as **PROVISIONAL** — pattern unique (1 match at
  `0x1f3864c`) but identity unconfirmed: xrefs to global `0x73929e0` show it
  is written once (by the constructor at `0x1f3864c`) and read at
  `0x1f38691`, `0x1f386d9`, and several `0x22fa*` / `0x5a70*` sites; the
  constructor's `Visible`/`Appearance` property registration is property-table
  shape, not definitively DataModel. Phase 3 must re-identify or confirm.
- `0x1f38647` is the function entry (`call 0x1bf81c2`); `0x1f3864c` is
  5 bytes in (`mov r15, rax`) where the pattern begins.
- All four pattern bytes were independently verified with a Python uniqueness
  scanner; none were fabricated.

---