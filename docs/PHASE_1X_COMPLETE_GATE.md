# Phase 1.x COMPLETE — gate

**Status:** COMPLETE (documentation/handoff only; no source changes, no probes).

**Verdict: `1.x COMPLETE`.**

Phase 1.x (1.0 → 1.32) is closed. The host loads libroblox, the JNI/bionic/EGL
scaffolding is complete, real EGL and a visible Wayland window work, and the
`eglSwapBuffers` hook is in place. Roblox scene render is out of scope: 1.32
(`GATE-UNREACHABLE`, commit `d3491f9`) proved it cannot be reached through a
drivable native entry. Phase 2b (Luau VM signature identification) is
user-side manual IDA/Ghidra work and is the next milestone.

---

## §1. Provenance

```text
=== 1x PROVENANCE
$ git rev-parse HEAD
d3491f9fa88e199b7e69ec4d811f29fb2e63f9ac

$ git log --oneline -3
d3491f9 1.32: non-null StartAppWithParams => GATE-UNREACHABLE (install subtree never built)
d86fdec 1.31: trace 0x51905dd 3 levels => TRIGGER-DEEP-CHAIN; correct 1.30 factory edge
0109991 1.30: real Wayland xdg-shell toplevel => VISIBLE-WINDOW; scene render BLOCKED-AT-STEP-3

$ git status --short -- src/
(empty — no source changes in this phase)
```

Only documentation files were touched in this phase: `docs/HANDOFF.md`,
`README.md`, and the new `docs/PHASE_2B_PROMPT.md` / this gate.

---

## §2. `docs/HANDOFF.md` — completion section diff

Inserted verbatim after the existing "Build environment" section:

```diff
diff --git a/docs/HANDOFF.md b/docs/HANDOFF.md
@@ -331,3 +331,51 @@ Generator: Makefiles (flags_check inspects flags.make; -G Ninja breaks it).
 Expected: 100% tests passed out of 6.
+
+---
+
+## Phase 1.x COMPLETE (recorded 2026-12-06)
+
+**What 1.x delivered (1.0 → 1.32):**
+- libroblox.so loads, JNI_OnLoad returns cleanly (`exit=0`)
+- Class provider (FindClass, GetObjectClass, GetMethodID, etc.) fully mocked
+- JNI method table populated (233 slots, all functional)
+- Thread-local JNIEnv (fixes 1.11 thread crash)
+- Full bionic↔glibc stub taxonomy: constants, dlsym, varargs, type widths, struct/handle translation
+- Real EGL through system Mesa (`libEGL.so.1` forwarding, 17 exports intact)
+- Real Wayland xdg-toplevel window, visible on screen (~1280x720, black clear color)
+- `eglSwapBuffers` hook working (3 successful swaps per run)
+- **Not achieved:** libroblox's scene renderer (requires Java-mediated init chain that has no drivable native entry)
+
+**What is NOT required by the stated goal:**
+The project's target ("in-process Luau executor for Atlas BSS, Dear ImGui overlay via `eglSwapBuffers` hook") needs:
+- Process alive + initialized → **done (1.9)**
+- `eglSwapBuffers` hook point → **done (1.30)**
+- ImGui overlay drawing to our EGL surface → **achievable now**
+- Luau VM access → **blocked on 2b**
+
+**Scene render (Roblox UI) is out of scope.** Attempting it requires a Java runtime implementation (~weeks), not on the critical path.
+
+**Run commands:**
+```
+# Default path (headless, no render):
+LD_LIBRARY_PATH=build/android_stubs ./build/src/rbx_launcher --lib recon/tmp/lib/x86_64/libroblox.unpacked.so
+
+# Full render path (visible Wayland window):
+LD_LIBRARY_PATH=build/android_stubs \
+RBX_FAKE_SINGLETON=1 RBX_1_28_DIRECT=1 \
+RBX_1_29_FORWARD_EGL=1 RBX_1_29_DRIVE=1 RBX_1_30_WAYLAND=1 \
+./build/src/rbx_launcher --lib recon/tmp/lib/x86_64/libroblox.unpacked.so --drive-app
+```
+
+**Known cosmetic issue:** window clears to black, not green as 1.30 gate claimed. `glClearColor` may not be reaching the Wayland-surface context. Fix deferred; not required for Luau/ImGui.
+
+**Next phase: 2b — Luau VM signatures.**
+
+2b is BLOCKED on manual IDA/Ghidra work for four symbols:
+- `luau_load`
+- `TaskScheduler`
+- `DataModel`
+- `lua_state_marker`
+
+Build `2.748.1527` is unpublished on rbxoffsets.com (latest published: `2.738.1397`). Manual signature extraction is the only path. See `docs/PHASE_2B_PROMPT.md` for the manual-work guide.
```

---

## §3. `README.md` — phase-index diff

```diff
diff --git a/README.md b/README.md
@@ -25,8 +25,9 @@ UI.
 | Phase 1.8j | Classify the zero-return path in `1aeb007` | ✅ PASSED 2026-12-04 — **OTHER**: libc `sysconf` constant mismatch makes allocator alignment non-power-of-two; `1aeb007` exits at `1aeb2ea` before any `1aeb37e` call. See `docs/PHASE_1_8J_GATE.md`. |
+| Phase 1.9–1.32 | Native lifecycle, real EGL, Wayland window, `eglSwapBuffers` hook; scene render unreachable via native entry | ✅ **COMPLETE** 2026-12-06 — see `docs/PHASE_1X_COMPLETE_GATE.md` |
 | Phase 2a | Static Offset Dumper | ✅ PASSED |
-| Phase 2b | Runtime Resolver | ⏳ BLOCKED |
+| Phase 2b | Runtime Resolver — Luau VM signatures (`luau_load`, `TaskScheduler`, `DataModel`, `lua_state_marker`) | ⏳ **NEXT** — user-side manual IDA/Ghidra; see `docs/PHASE_2B_PROMPT.md` |
 | Phase 3 | Executor Core & sUNC Compliance | ⏳ NOT STARTED |
 | Phase 4 | Overlay UI | ⏳ NOT STARTED |
```

---

## §4. `docs/PHASE_2B_PROMPT.md` — full content

The 2b prompt is a **manual-work guide** for the project owner, not a Builder
prompt. Full file:

````markdown
# Phase 2b — Luau VM signature guide (manual IDA/Ghidra work)

**Owner:** project owner (user-side reverse engineering), **not** the Builder
agent.
**Prepared by:** verifier, 2026-12-06.
**Status entering:** Phase 1.x COMPLETE (1.32 `GATE-UNREACHABLE`, commit
`d3491f9`). The host loads and runs libroblox, the EGL/Wayland window and the
`eglSwapBuffers` hook work; only Luau VM access is missing.

**Estimated effort:** 3–5 days of focused IDA/Ghidra work.

**Why manual:** build `com.roblox.client 2.748.1527/22294` is **not published**
on rbxoffsets.com (latest published is `2.738.1397`), and the four target
symbols are **internal / stripped** (no dynsym). There is no published byte
pattern for this build. Pattern bytes must be derived from the binary and
verified; they must never be invented.

---

## 0. Ground rules

- **Target file:** the original `libroblox.so`, sha256
  `ca6822c705888047e066bb9cfbb883cf316cc75a324680aff0cbd2b554771ab4`
  (build `2.748.1527/22294`). Ignore `recon/tmp/lib/x86_64/libroblox.unpacked.so`
  for pattern derivation — it only differs in relocation encoding; match against
  the original hash and record offsets relative to it.
- **Do not invent patterns.** Every unverified signature stays `null` with a
  note (the 2a contract in `src/offsets/signatures.cpp`). A wrong pattern is
  worse than no pattern.
- **Offsets are build-hash pinned.** Any offset written into
  `versions/<sha256>.json` belongs to this exact hash.
- **Separate VERIFIED from ASSUMPTION.** Mark each result in the worklog.
- **No scene-render work.** 1.32 closed that as unreachable via the native
  path; it is not on this phase's critical path.

---

## 1. What each symbol is

### 1.1 `luau_load` — highest priority

Luau's chunk loader. The public C API shape is:

```c
int luau_load(lua_State* L, const char* chunkname,
              const char* data, size_t size, int env);
```

- `L` is the target Luau state.
- `chunkname` is the source name shown in errors.
- `data`/`size` are the bytecode/source buffer.
- `env` selects the environment index (0 = globals).
- Returns `0` on success, non-zero on compile/load error.

It sits on top of the compiler/parser stack (`luau_compile`,
`luaD_protectedparser`/`luaY_parser` in the Luau fork). Finding it unlocks
`lua_state_marker` (its first argument) and gives the executor its entry point.

**What 2b needs:** the function start (file offset + vaddr), its size, and a
unique byte pattern. Everything else hangs off it.

### 1.2 `lua_state_marker`

A validation constant/offset used to decide that a candidate pointer really is
a live Luau `lua_State`.

- It is **not** an independent function. It is derived from the `lua_State`
  layout implied by `luau_load` (e.g. the offset of `global_State*` inside
  `lua_State`, or the `CommonHeader::tt` tag value expected for a thread).
- Once `luau_load` is known, break on its entry with a live state and record
  which field the prologue dereferences first (typically `L->global` or
  `L->tt`). That field/offset plus its expected value is the marker.
- Validate by capturing several real `lua_State*` values at runtime and
  confirming the marker holds for all of them and fails for random pointers.

**What 2b needs:** the offset (+ expected value) and a short pattern that lands
near the `luau_load` prologue dereference.

### 1.3 `TaskScheduler`

The engine's job scheduler singleton.

- Owns the `Job` collection and drives `JobsStep()` / `Job::Step`.
- Standard jobs include `Heartbeat`, `Stepped`, `RenderStepped`, and the
  `WaitingHybridScriptsJob` that carries the script context.
- It is reached through a singleton accessor or a global pointer to the
  scheduler object (usually a vtable-bearing object in `.data`/`.data.rel.ro`).

**What 2b needs:** the accessor function start (or the global slot it returns)
plus a unique pattern. Static fallback: walk the
`__start_ls_rbx_dyninit2/3/5/6` constructor tables, decode each 8-byte
constructor pointer, and find the one that stores a vtable pointer into BSS.

### 1.4 `DataModel`

The root of the game tree (what an executor injects into).

- Reached by a **pointer chain** from `TaskScheduler`, not usually a standalone
  symbol: `TaskScheduler → (a Job / script context) → DataModel`.
- The `WaitingHybridScriptsJob` path is the usual one; the job holds a pointer
  to the `DataModel`/script context.
- There is often a `DataModel::getDataModel`-style accessor, but in a stripped
  build it may be inlined.

**What 2b needs:** the member-chain offsets from `TaskScheduler` to `DataModel`
(record them as the pattern/notes), or the accessor start if one survives.

---

## 2. Where to search (pattern hints)

All string/offset hints are **leads, not facts** — verify each in this build.

### 2.1 Set up

```bash
# Inspect the original (code is identical to the unpacked image).
readelf -SW recon/tmp/lib/x86_64/libroblox.unpacked.so | grep -E '\.text|\.rodata|\.data'
# Strings with file offsets, for xrefs in IDA/Ghidra:
strings -a -t x recon/tmp/lib/x86_64/libroblox.unpacked.so > /tmp/rbx_strings.txt
```

Load the image in IDA/Ghidra at the ELF base; the disassembly in the repo
(`/tmp/rbx_disasm_1_27.txt`, `recon/logs/`) used the same vaddrs.

### 2.2 `luau_load`

Look for Luau parser/compiler error strings in `.rodata`, then xref them
upward:

```text
unexpected symbol
'%s' expected
malformed number
unfinished string
invalid escape sequence
stack overflow
not enough memory
```

The functions that reference these are the lexer/parser and
`luaD_protectedparser`/`luaY_parser`. `luau_load` is the caller that:

1. takes a `lua_State*` in `%rdi`,
2. takes a `const char* chunkname` in `%rsi`,
3. takes the source buffer in `%rdx` and its size in `%rcx`,
4. calls the compile/parse path and returns an `int`,
5. has a distinctive prologue that immediately reads `lua_State` fields.

Also useful: the bytecode header string `\x1bLua` or `Luau` and any
`luau_compile`-adjacent error text.

### 2.3 `TaskScheduler`

```text
TaskScheduler
WaitingHybridScriptsJob
Heartbeat
RenderStepped
Stepped
JobsStep
```

- Xref the strings to job-construction code and the scheduler accessor.
- Enumerate `.data.rel.ro` vtables (the 1.31/1.32 traces show they are
  `R_X86_64_RELATIVE` entries) and look for a class with several `Job`-like
  virtual methods.
- Cross-check the `__start_ls_rbx_dyninit*` constructor tables: one constructor
  usually writes the scheduler vtable into a BSS singleton.

### 2.4 `DataModel`

```text
DataModel
Workspace
Players
ReplicatedStorage
GetService
```

- Xref `DataModel`/service strings to the accessor that walks the service map.
- From the scheduler singleton, follow the `WaitingHybridScriptsJob` member to
  the script context/DataModel.
- Record each hop as `(base, +offset)` and verify every hop against a live
  object in gdb.

---

## 3. How to validate a signature

A signature is accepted only if **all** of the following hold:

1. **Unique match.** The pattern matches exactly once in the executable
   segments of the target `libroblox.so` (and therefore in the unpacked image).
   A pattern with `??` wildcards is fine, but it still must be unique.
2. **Correct call shape.** A gdb breakpoint at the candidate fires with the
   expected arguments:
   - `luau_load`: `$rdi` non-null `lua_State*`, `$rsi` points to a readable
     chunk name, `$rdx`/`$rcx` = source+size, return value `0` on a valid chunk.
   - `TaskScheduler`: singleton returns the same pointer on repeated calls; the
     object has a job vector at the expected offset.
   - `DataModel`: the pointer chain resolves to an object whose service lookup
     returns `Workspace`.
3. **Offset invariance across builds.** Where a second build is available
   (`2.738.1397` is published), the same pattern must locate the equivalent
   function there. Record both offsets. If the pattern only matches one build,
   mark it **build-specific** and say so; do not claim cross-build stability.
4. **Stability.** The pattern must not include build-unique data (absolute
   pointers, hash constants, string-table addresses). Prefer instruction
   bytes + `??` for RIP-relative displacements.

Optional but recommended: validate with the repo's scanner once the pattern is
in `src/offsets/signatures.cpp` (that code change is a later 2b integration
step, not part of this manual phase):

```bash
bash scripts/dump_offsets.sh x86_64
```

---

## 4. What to produce

### 4.1 `versions/<sha256>.json`

Update the `signatures` object for
`versions/ca6822c705888047e066bb9cfbb883cf316cc75a324680aff0cbd2b554771ab4.json`.
The existing serializer (`src/offsets/version_pin.cpp`) writes, per found
signature:

```json
"signatures": {
  "luau_load": {
    "found_at": 12345678,
    "vaddr": 12345678,
    "vaddr_hex": "0000000000bc614e",
    "pattern": "55 48 89 e5 ?? ?? ?? ?? 41 57"
  },
  "task_scheduler": { "...": "..." },
  "datamodel": { "...": "..." },
  "lua_state_marker": { "...": "..." }
},
"unverified": []
```

- `found_at` — **file offset** of the function start (the repo convention).
- `vaddr` / `vaddr_hex` — the corresponding virtual address.
- `pattern` — the unique wildcard pattern that finds it.

The current schema has **no `size` field**. Record the function size (bytes from
start to the next FDE/`ret` boundary) in the worklog table below; if a size
field is wanted in the JSON, that is a small serializer change in the 2b code
integration step.

If a symbol is not found, leave it `null` and keep it in `unverified` — do not
fabricate.

### 4.2 `docs/PHASE_2B_WORKLOG.md` (create during the work)

| symbol | status | file offset | vaddr | size | pattern | build(s) checked | runtime-verified |
|---|---|---|---|---|---|---|---|
| `luau_load` | UNVERIFIED | — | — | — | — | — | — |
| `lua_state_marker` | UNVERIFIED | — | — | — | — | — | — |
| `task_scheduler` | UNVERIFIED | — | — | — | — | — | — |
| `datamodel` | UNVERIFIED | — | — | — | — | — | — |

Add per-symbol notes: call-shape evidence, gdb transcript references, the exact
`lua_State` offset for the marker, the `TaskScheduler → DataModel` hop chain.

---

## 5. Suggested order and checkpoints

1. **`luau_load`** — find the parser/compiler cluster; identify the 5-argument
   loader; confirm with gdb; write offset + pattern.
2. **`lua_state_marker`** — from `luau_load`'s `%rdi`, capture a live state and
   record the validated field/offset.
3. **`task_scheduler`** — string/vtable walk or dyninit-constructor walk;
   confirm singleton stability.
4. **`datamodel`** — follow the scheduler job chain; validate `GetService
   ("Workspace")`.
5. Update the JSON and worklog; mark each row VERIFIED only when §3 passes.

**Stop and ask** if a candidate cannot be made unique or cannot be validated at
runtime within a day of work — record it as UNVERIFIED and move on rather than
guessing.

---

## 6. Handoff back to the code phase

When the four rows are VERIFIED:

1. Add the patterns to `src/offsets/signatures.cpp` (one small, isolated edit
   per symbol, build after each).
2. Re-run `bash scripts/dump_offsets.sh x86_64` and confirm the manifest
   `found_at`/`vaddr`/`pattern` match the worklog.
3. Open the 2b integration gate with the gdb transcripts and the refreshed
   `versions/<sha256>.json`.

Until then, 2b stays user-side and the Builder does not start it.
````

---

## §5. Default launch and ctest (no regression)

```text
=== 1x DEFAULT
$ LD_LIBRARY_PATH=build/android_stubs ./build/src/rbx_launcher \
    --lib recon/tmp/lib/x86_64/libroblox.unpacked.so
default exit=0

=== 1x CTEST
3/6 Test #3: offset_dumper_smoke_test .........   Passed    0.50 sec
4/6 Test #4: gles_stub_test ...................   Passed    0.18 sec
5/6 Test #5: unpack_relocs_test ...............   Passed    6.51 sec
6/6 Test #6: flags_check ......................   Passed    0.28 sec

100% tests passed out of 6
Total Test time (real) =   9.20 sec
```

No source files changed (`git status --short -- src/` empty), so the 1.32
launcher binary and its hash are unchanged; this phase is documentation-only.

---

## §6. Verifier section (pending — leave unchecked)

- [ ] Verifier confirmed HEAD `d3491f9fa88e199b7e69ec4d811f29fb2e63f9ac` and
      that `git status --short -- src/` is empty.
- [ ] Verifier confirmed `docs/HANDOFF.md` contains the Phase 1.x COMPLETE
      section verbatim after the Build environment section.
- [ ] Verifier confirmed `README.md` marks 1.9–1.32 COMPLETE and 2b as NEXT.
- [ ] Verifier confirmed `docs/PHASE_2B_PROMPT.md` exists and covers the four
      symbols, search hints, validation rules, and JSON deliverables.
- [ ] Verifier reran default launcher: exit 0; ctest 6/6.
- [ ] Verifier verdict: `1.x COMPLETE`.
