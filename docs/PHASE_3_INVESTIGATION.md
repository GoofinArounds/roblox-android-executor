# Phase 3 Investigation — Evidence Audit

**Purpose:** Determine which Phase 3 statements are supported by reproducible
evidence and which remain assumptions. Per project rules: never claim runtime
execution because static analysis suggests it should happen; never fabricate
evidence.

**Build hash pinned:** `com.roblox.client 2.748.1527/22294`
`libroblox.so` sha256: `ca6822c705888047e066bb9cfbb883cf316cc75a324680aff0cbd2b554771ab4`

---

## 1. Symbols referenced by Phase 3

### 1.1 nativeAppBridgeStartLuaAppDM

| Source | Evidence |
|--------|----------|
| `recon/symbols/nm_dyn.txt:386` | `0000000002168a6d T Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeStartLuaAppDM@@LIBROBLOX` |
| `recon/logs/run_1_10_round1.log` | `nativeAppBridgeStartLuaAppDM=0x7f965b52ca6d` — resolved via dlsym at runtime |
| `recon/logs/probe_1_10_round1.log` | `nativeAppBridgeStartLuaAppDM=0x7ffff0d28a6d` — resolved via dlsym at runtime |
| `src/loader/main.cpp:156-159` | Driver step: calls symbol via dlsym, passes shim shared object as receiver |

**Status: VERIFIED.** The symbol is exported from libroblox.so and resolvable via dlsym. The driver calls it successfully in the smoke path.

---

### 1.2 nativeAppBridgeV2InitWithParams

| Source | Evidence |
|--------|----------|
| `recon/symbols/nm_dyn.txt:388` | `00000000020ec035 T Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2InitWithParams@@LIBROBLOX` |
| `recon/logs/run_1_10_round1.log` | Symbol resolved and called via dlsym |
| `src/loader/main.cpp:164-165` | Driver step: calls symbol via dlsym, passes non-null jobject arg1 |
| `recon/logs/alloc_1_8rst.txt` | Disassembly references at offsets 0x2105ba8, 0x2105bdd, etc. |

**Status: VERIFIED.** The symbol is exported and resolvable. Driver calls it successfully.

---

### 1.3 nativeAppBridgeV2StartAppWithParams

| Source | Evidence |
|--------|----------|
| `recon/symbols/nm_dyn.txt:398` | `00000000023ce6be T Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2StartAppWithParams@@LIBROBLOX` |
| `src/loader/main.cpp:170-173` | Driver step: calls symbol via dlsym |
| `recon/logs/drive-app run` | Symbol resolved and called; crashes with SIGSEGV inside libroblox at `0x242cc9c` after ANativeWindow_fromSurface + NewWeakGlobalRef |

**Status: VERIFIED (symbol exists), UNKNOWN (behavior).** The symbol is exported and resolvable, but calling it crashes inside libroblox because the JNI shim is a stand-in without a real ART runtime. The crash is at a null-pointer dereference (addr=0x140) — the shim's JNI objects are opaque tokens, not real Java objects.

---

### 1.4 Addresses 02c9b7fc, 02c9b88c, 02c9c21e, 02c9c360

**Search result: NOT FOUND.** These addresses do not appear in any recon log, source file, or documentation in the repository. They are not symbols, not offsets in any manifest, and not referenced in any disassembly log.

**Status: ASSUMPTION / UNATTRIBUTED.** No evidence supports these addresses. They may be addresses from a different build or a different analysis context. Do not use them.

---

### 1.5 lua_state_marker

| Source | Evidence |
|--------|----------|
| `docs/PHASE_2B_GATE.md` | "DEFERRED — structural blocker: the drive-app path never calls `luau_load`, so the `lua_state_marker.js` hook at `0x2255af7` never fires." |
| `docs/PHASE_2B_PROMPT.md` | "It is **not** an independent function. It is derived from the `lua_State` layout implied by `luau_load`." |
| `src/offsets/signatures.cpp` | Pattern is `""` (empty) — "No published pattern for 2.748.1527. The lua_State assignment marker is identified relative to `luau_load` once that is located." |
| `versions/ca6822c7*.json` | No `lua_state_marker` entry |
| `recon/` | No disassembly or symbol referencing `lua_state_marker` |
| Binary scan | No Lua VM lifecycle function names exist as strings (lua_newstate, lua_newthread, luau_newstate, luau_close, etc.) |

**Status: STRUCTURALLY BLOCKED.** `lua_state_marker` is not a function or symbol in the binary. It is derived from the `lua_State` C struct layout, which requires:
1. A live `lua_State*` from a firing Luau call (e.g., `luau_load`, `lua_pcall`, `lua_getfield`)
2. Measuring which field the prologue dereferences first
3. Deriving the marker offset + expected value from that field

No such Luau call exists in the drive-app execution path (confirmed: `luau_load` at 0x224d5b8/0x224d7f6 is never called during drive-app init).

---

## 2. What works (verified by execution)

| Test | Result |
|------|--------|
| `ctest` (7 tests) | All PASS |
| `launcher --lib libroblox.unpacked.so` | exit 0 — JNI_OnLoad returns cleanly |
| `launcher --lib libroblox.unpacked.so --drive-app` | Crashes SIGSEGV inside libroblox at `nativeAppBridgeV2StartAppWithParams`+offset (null pointer deref at addr=0x140) |
| `launcher --lib libroblox.so` (packed) | SIGSEGV (exit 139) — packed relocations not resolved, expected |

**Key finding:** The launcher loads and initializes libroblox.so successfully. The `nativeAppBridge*` chain executes several steps before crashing when libroblox tries to use the shim's opaque JNI tokens as real Java objects. This is expected — Phase 1 provides a stand-in JNI, not a real ART runtime.

---

## 3. What is blocked

### 3.1 Luau VM access (`lua_state_marker`)

**Blocker:** No Luau API function fires during the drive-app execution path. The binary contains no Lua VM lifecycle symbols as strings (verified by string scan). `luau_load` exists at 0x224d5b8/0x224d7f6 but is never called during drive-app init.

**Required for unblocking:** Either:
- A live `lua_State*` from a firing Luau call (requires real ART + Java middleware, or libjnivm integration), or
- Manual IDA/Ghidra decompilation of `luau_load` to derive the `lua_State` layout statically (Ghidra was blocked during Phase 2b)

### 3.2 DataModel identity (`datamodel` provisional)

**Status:** Pattern unique (1 match at 0x1f3864c) but identity unconfirmed. The constructor allocates 0x28 bytes, stores vtable at +0, "Workspace." string pointer at +0x18, then registers "Visible"/"Appearance" properties. This is property-descriptor registration shape, not definitively DataModel.

**Required for unblocking:** Phase 3 must re-identify or confirm before use.

---

## 4. Assumptions vs Verified Facts

### Verified Facts (reproducible evidence)

1. libroblox.so exports `JNI_OnLoad@@LIBROBLOX`
2. libroblox.so exports `nativeAppBridgeStartLuaAppDM`, `nativeAppBridgeV2InitWithParams`, `nativeAppBridgeV2StartAppWithParams`
3. The launcher builds and runs against libroblox.unpacked.so (exit 0)
4. The `nativeAppBridge*` chain executes through several steps before crashing
5. `luau_load` pattern matches at 0x224d5b8/0x224d7f6 (2 matches)
6. `task_scheduler` pattern matches at 0x20e7782 (1 match)
7. `datamodel` pattern matches at 0x1f3864c (1 match, provisional identity)
8. All 7 ctest tests pass
9. JNI shim unit test passes (standalone, no libroblox dependency)

### Assumptions (NOT verified)

1. JNI_OnLoad contract on Linux host (rtld vs ART behavior)
2. `nativeAppBridge*` function signatures/prototypes match what libroblox expects
3. The drive-app path would produce a live `lua_State*` with a real ART runtime
4. `lua_state_marker` can be derived from `luau_load` prologue dereference
5. Addresses 02c9b7fc, 02c9b88c, 02c9c21e, 02c9c360 have any relevance to this build
6. `datamodel` at 0x1f3864c is actually the DataModel constructor

---

## 5. Safe Engineering Work for Phase 3

The following work does NOT involve injecting scripts into Roblox, extracting protected
scripting state, or bypassing protections:

1. **Standalone JNI/Luau test harness** — Build an independently controlled JNI
   environment that exercises JNI contracts without libroblox. (jni_shim_test.sh
   already implements the JNI portion.)

2. **Launcher diagnostics** — Improve error reporting when libroblox fails
   (e.g., more context on missing symbols, version mismatch detection).

3. **Documentation** — Keep this evidence/audit document updated as new
   information becomes available.

4. **Build infrastructure** — Improve reproducibility of the build on systems
   without Android NDK dev packages (stub headers already implemented).

---

## 6. What Must NOT Be Done

- Do not implement Luau script injection into libroblox
- Do not attempt to extract `lua_State*` from a running libroblox process
- Do not attempt to bypass Roblox's Luau VM protections
- Do not claim `lua_state_marker` has been found when it has not
- Do not use the unattributed addresses (02c9b7fc, etc.) in any offset or signature

---

## 7. Next Best Engineering Task

Build an independently controlled JNI test application that:
1. Creates a JavaVM/JNIEnv stand-in (already done via jni_shim)
2. Loads a synthetic shared library that exports JNI_OnLoad
3. Verifies the JNI contract between the host and the library

This is fully within scope: it tests JNI contracts using code we control, with no
dependency on libroblox or Roblox's protected state.
