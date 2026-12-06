# Phase 1.31 — `0x51905dd` caller-chain trace (decision gate)

**Status:** COMPLETE (diagnostic only; no source changes).

**Verdict: `1.31 DEEP-CHAIN`.**

The three requested levels are all native, internal, and non-exported; level 3
(the dispatcher) is called from 7 internal functions (12 call sites) and *none*
of them executes during `--drive-app`. The chain therefore extends beyond the
3-level budget. A bounded 6-level look-up found 26 native ancestors, 7 of which
are `.data.rel.ro` vtable entries, and **0** exports — so the chain does not
terminate in a `Java_com_roblox_*` export or in a Java-registered callback
table.

Two findings sharpen the decision and are recorded in §5:

1. Level 3 is a **component dispatcher keyed on an enum in `%esi`**. The branch
   that reaches `0x5190a2a` is case `esi == 9`. The 12 direct call sites pass
   `{1,2,3,5,6,7,8}` — **never 9** — and `0x51822b8` is never address-taken, so
   that sub-chain is not reachable from any native call site even if the
   callers ran.
2. The 1.30 gate's edge `0x23d2874 <- 0x5190a2a` is **not supported by the
   call-edge data**: the factory `0x23d2874` is called from site `0x519151a`
   inside function `0x5190ce9`, not from `0x5190a2a`. `0x5190ce9` is installed
   into global callback slot `0x7265650` by the one-time initializer
   `0x23d0e78` and invoked by `call *0x7265650` at `0x23d2095`. That is the
   real factory path, and its anchor is the already-called export
   `Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2StartAppWithParams`.

---

## §1. Provenance

```text
=== 1_31 PROVENANCE
$ git rev-parse HEAD
01099918b2d71e157be2119d9e4adeb25e9c45b9

$ git log --oneline -1
0109991 1.30: real Wayland xdg-shell toplevel => VISIBLE-WINDOW; scene render BLOCKED-AT-STEP-3

$ sha256sum build/src/rbx_launcher
5700becb3ef2b5e61a61f2646789be6bd90f0558159981c2693324f9717dfb96  build/src/rbx_launcher

$ sha256sum recon/tmp/lib/x86_64/libroblox.unpacked.so build/android_stubs/libEGL.so
8711043e42fcd1380d681fecd3719488f9164aaece18b82f78460dc8cdc07a9b  recon/tmp/lib/x86_64/libroblox.unpacked.so
ab3675604bef15d0227028f57682142603b85ca7311a110ff2e64f9e03ede7a7  build/android_stubs/libEGL.so

$ git status --short -- src/
(empty — no source changes in this phase)
```

`$b = (unsigned long)&Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent - 0x1b121f0`.
All addresses below are file/vaddr offsets; runtime address = `$b + offset`.
Function boundaries are taken from `.eh_frame` FDEs, not from prologue guessing.

---

## §2. The `0x51905dd` upward trace

### §2.1 — Disassembly windows and enclosing-FDE starts

Full captured windows: `recon/logs/phase_1_31_windows.txt`.

**Level 1 — site `0x51905dd`; enclosing FDE start `0x5190511`.**

```text
=== 1_31 WINDOW L1 site=0x51905dd fde=0x5190511..0x5190817
 5190511:	55                   	push   %rbp
 5190512:	48 89 e5             	mov    %rsp,%rbp
 5190515:	41 57                	push   %r15
 ...
 51905c7:	49 8d 75 28          	lea    0x28(%r13),%rsi
 51905cb:	49 8d 55 50          	lea    0x50(%r13),%rdx
 51905cf:	49 8d 4d 78          	lea    0x78(%r13),%rcx
 51905d3:	49 83 c7 d8          	add    $0xffffffffffffffd8,%r15
 51905d7:	4c 89 ef             	mov    %r13,%rdi
 51905da:	4d 89 f8             	mov    %r15,%r8
 51905dd:	e8 48 04 00 00       	call   5190a2a <Java_org_fmod_FMOD_OutputAAudioHeadphonesChanged@@LIBROBLOX+0x23ba570>
```

Confirmed: `0x51905dd` is `call 0x5190a2a` inside `0x5190511`.

**Level 2 — sites `0x518f602` / `0x518f611`; enclosing FDE start `0x518f1fc`.**

```text
=== 1_31 WINDOW L2 site=0x518f602/0x518f611 fde=0x518f1fc..0x51901f8
 518f5fc:	4c 89 e7             	mov    %r12,%rdi
 518f5ff:	48 89 de             	mov    %rbx,%rsi
 518f602:	e8 0a 0f 00 00       	call   5190511 <Java_org_fmod_FMOD_OutputAAudioHeadphonesChanged@@LIBROBLOX+0x23ba057>
 518f607:	41 89 c7             	mov    %eax,%r15d
 518f60a:	4c 89 f7             	mov    %r14,%rdi
 518f60d:	48 8b 75 98          	mov    -0x68(%rbp),%rsi
 518f611:	e8 fb 0e 00 00       	call   5190511 <Java_org_fmod_FMOD_OutputAAudioHeadphonesChanged@@LIBROBLOX+0x23ba057>
 518f616:	84 c0                	test   %al,%al
```

Confirmed: both calls to level 1 are inside `0x518f1fc`.

**Level 3 — site `0x51825d2`; enclosing FDE start `0x51822b8`.**

```text
=== 1_31 WINDOW L3 site=0x51825d2 fde=0x51822b8..0x518265c
 51822b8:	55                   	push   %rbp
 51822b9:	48 89 e5             	mov    %rsp,%rbp
 51822bc:	41 57                	push   %r15
 ...
 51822c6:	80 3d 3b f6 ed 01 00 	cmpb   $0x0,0x1edf63b(%rip)        # 7061908
 51822cd:	74 27                	je     51822f6
 51822cf:	48 8d 05 aa 8b f0 01 	lea    0x1f08baa(%rip),%rax        # 708ae80
 51822d6:	80 38 00             	cmpb   $0x0,(%rax)
 51822d9:	74 1b                	je     51822f6
 51822db:	ff ce                	dec    %esi
 51822dd:	83 fe 0a             	cmp    $0xa,%esi
 51822e0:	0f 87 5d 03 00 00    	ja     5182643
 51822e6:	48 8d 05 3f ea 8b fb 	lea    -0x47415c1(%rip),%rax        # a40d2c
 51822ed:	48 63 0c b0          	movslq (%rax,%rsi,4),%rcx
 51822f1:	48 01 c1             	add    %rax,%rcx
 51822f4:	ff e1                	jmp    *%rcx
 51822f6:	ff ce                	dec    %esi
 51822f8:	83 fe 0a             	cmp    $0xa,%esi
 51822fb:	0f 87 42 03 00 00    	ja     5182643
 5182301:	48 8d 05 f8 e9 8b fb 	lea    -0x4741608(%rip),%rax        # a40d00
 5182308:	48 63 0c b0          	movslq (%rax,%rsi,4),%rcx
 518230c:	48 01 c1             	add    %rax,%rcx
 518230f:	ff e1                	jmp    *%rcx
```

The level-3 case that reaches level 2:

```text
--- L3 case-8 block -> L2 ---
 5182587:	48 8b 07             	mov    (%rdi),%rax
 518258a:	48 8b 77 08          	mov    0x8(%rdi),%rsi
 ...
 51825bc:	48 89 c7             	mov    %rax,%rdi
 51825bf:	b9 01 00 00 00       	mov    $0x1,%ecx
 51825c4:	48 83 c4 08          	add    $0x8,%rsp
 ...
 51825d2:	e9 25 cc 00 00       	jmp    518f1fc
```

Confirmed: `0x51825d2` is a tail-`jmp 0x518f1fc` inside `0x51822b8`.

### §2.2 — Enumeration table

| Level | Address (call site) | Enclosing function start | Exported? | pthread start? | In `.data.rel.ro`? |
|---|---|---|---|---|---|
| 1 | `0x51905dd` | `0x5190511` | not exported | no | no |
| 2 | `0x518f602` (and `0x518f611`) | `0x518f1fc` | not exported | no | no |
| 3 | `0x51825d2` | `0x51822b8` | not exported | no | no |

Calling relationship (verified by FDE + call edge):

```text
0x5190a2a
  <- 0x51905dd   (call, in 0x5190511)          level 1
  <- 0x518f602 / 0x518f611 (call, in 0x518f1fc) level 2
  <- 0x51825d2   (jmp, in 0x51822b8)           level 3
  <- 12 call sites in 7 internal functions     level 4 (out of budget)
```

### §2.3 — The three checks per level

**Exported?** (`nm -D` lookup of the level start)

```text
=== 1_31 CHECK exported
5190511: (no matching dynsym)
518f1fc: (no matching dynsym)
51822b8: (no matching dynsym)
```

**pthread start argument?** (full-disasm scan of the 55 `pthread_create@plt` sites; none of the three function starts appears in the argument setup)

```text
=== 1_31 CHECK pthread
$ grep -c 'call.*<pthread_create@plt>' /tmp/rbx_disasm_1_27.txt
55
5190511 refs near pthread_create: 0
518f1fc refs near pthread_create: 0
51822b8 refs near pthread_create: 0
```

**In `.data.rel.ro`?** (raw hex dump and authoritative relocation scan)

```text
=== 1_31 CHECK relro
5190511 raw .data.rel.ro hits: 0
518f1fc raw .data.rel.ro hits: 0
51822b8 raw .data.rel.ro hits: 0

$ readelf -rW ... | grep -c '<start>$'
5190511: 0
518f1fc: 0
51822b8: 0
```

No level is exported, no level is a pthread argument, and no level is a
`.data.rel.ro` relocation target.

### §2.4 — Runtime reachability probe

GDB breakpoints on the level entries and on the 7 level-4 caller functions,
running the normal `--drive-app` lifecycle (`recon/logs/probe_1_31_dispatch.gdb`,
`recon/logs/probe_1_31_callers.gdb`).

```text
=== 1_31 runtime
$ LD_LIBRARY_PATH=build/android_stubs \
  RBX_FAKE_SINGLETON=1 RBX_1_28_DIRECT=1 \
  RBX_1_29_FORWARD_EGL=1 RBX_1_29_PBUFFER=1 \
  gdb -q -batch -x recon/logs/probe_1_31_dispatch.gdb build/src/rbx_launcher

=== 1_31 base=0x7fffeebbc000
=== 1_31 L3-TOTAL=0 L3-ESI9=0 L2-TOTAL=0 L1-TOTAL=0
=== 1_31 EXITCODE=0 ===
```

```text
=== 1_31 L4-TOTALS c1(25f54e6)=0 c2(26403be)=0 c3(26405c3)=0 \
    c4(51d2cf2)=0 c5(51d3466)=0 c6(51d3d78)=0 c7(51ff3da)=0
=== 1_31 EXITCODE=0 ===
```

So levels 1–3 are never entered, and neither are any of the 7 internal
functions that call level 3.

### §2.5 — What level 3 actually selects (enum analysis)

`0x51822b8` dispatches on `%esi` (after `dec`, index 0..10). Both jump tables
were resolved from `.rodata`:

| index (`esi-1`) | at least one flag 0 → `0xa40d00` | both flags nonzero → `0xa40d2c` |
|---|---|---|
| 0 | `0x5182311` | `0x5182361` |
| 1 | `0x51824e7` | `0x51824e7` |
| 2 | `0x51823cd` | `0x51823cd` |
| 3 | `0x518241d` | `0x518241d` |
| 4 | `0x518237d` | `0x518237d` |
| 5 | `0x5182497` | `0x5182497` |
| 6 | `0x51825d7` | `0x5182365` |
| 7 | `0x5182537` | `0x5182361` |
| **8** | **`0x5182587` → `0x518f1fc` (level 2)** | `0x5182365` |
| 9 | `0x5182361` | `0x5182361` |
| 10 | `0x5182365` | `0x5182365` |

The only route from level 3 to level 2 is index 8, i.e. **`esi == 9`**, and it
exists only when at least one of the two `.data` flags (`0x7061908`,
`0x708ae80`) is **zero** — and both default to zero (`00` in the file). So the
default config is the *enabling* state; this is not a config gate blocking the
chain.

The 12 call sites set `%esi` to an immediate immediately before the call:

```text
=== 1_31 esi at the 12 level-3 call sites
site            esi
0x25f6abd        2
0x26404bc        5
0x264065d        7
0x51d314b        7
0x51d39c6        7
0x51d4414        6
0x51d442b        7
0x51d4442        1
0x51d4609        3
0x51d4696        1
0x51d46ad        5
0x51ff5e0        8
```

`0x51822b8` has exactly **12 references in the whole binary — all `call`
instructions and the prologue — with no `lea`, no `jmp`, and no relocation**,
so there is no indirect entry that could supply `esi == 9`. The level-2 route
is therefore not reachable from any native call site, even if every caller ran.

---

## §3. Classification

**`TRIGGER-DEEP-CHAIN`.**

| Class | Evidence | Next |
|---|---|---|
| TRIGGER-DLSYM | None of levels 1–3 is a `Java_com_roblox_*` export (`nm -D` = empty). | — |
| TRIGGER-LIFECYCLE | Levels 1–3 and all 7 level-4 caller functions are 0-hit under `--drive-app`; none matches a call the loader makes. | — |
| TRIGGER-CONFIG | Level 3 reads `0x7061908`/`0x708ae80`, but both default to 0 and 0 selects the table where case 8 reaches level 2. The flags select behaviour; they do not block the chain (and are moot with `esi != 9`). | — |
| TRIGGER-JAVA-CALLBACK | The three levels are direct-called native functions; none is a `.data.rel.ro` target. A 6-level look-up found 26 ancestors, all native, 7 of them C++ vtable entries (`R_X86_64_RELATIVE`), 0 exports, 0 Java registration tables. | — |
| **TRIGGER-DEEP-CHAIN** | Chain extends beyond 3 levels: 7 internal level-4 callers (12 sites), 26 ancestors within 6 levels, all dormant. | **1.31 DEEP-CHAIN** |

Why not the alternatives:

- **Not TRIGGER-DLSYM:** the levels are plain internal functions; `nm -D` has no
  symbol at any of the three starts.
- **Not TRIGGER-LIFECYCLE:** the lifecycle runs, but the whole subtree is
  dormant (`L3-TOTAL=0`, and all 7 callers 0-hit).
- **Not TRIGGER-CONFIG:** the two flags are zero by default, and zero is the
  state that *enables* the `esi==9` branch. There is nothing to flip.
- **Not TRIGGER-JAVA-CALLBACK:** no level and no level-4 caller is a
  `.data.rel.ro` relocation target; the chain is native C++ dispatch, not a
  Java registration table.

---

## §4. `1.x COMPLETE` declaration

**Not claimed in this phase.** `TRIGGER-JAVA-CALLBACK` is not supported by the
evidence: the chain does not terminate in a Java-populated function-pointer
table. §5 records a concrete native lead that should be tested before declaring
1.x complete.

---

## §5. DEEP-CHAIN — depth, a correction, and the next step

### §5.1 — Depth

- **Level 4:** 7 internal functions call the level-3 dispatcher at 12 sites:
  `0x25f54e6`, `0x26403be`, `0x26405c3`, `0x51d2cf2`, `0x51d3466`,
  `0x51d3d78`, `0x51ff3da`. All 7 are 0-hit under `--drive-app`.
- **Levels 5–6:** a bounded BFS over the direct-call graph reaches 26 ancestor
  functions within 6 levels. 7 are `.data.rel.ro` `R_X86_64_RELATIVE` entries
  (C++ vtables): `0x254d9e8`, `0x2570a60`, `0x25c3264`, `0x519c7c0`,
  `0x519ee02`, `0x262d3b2`, `0x52023c0`. **0** are exported. The chain is
  native virtual dispatch, not a Java callback table.

### §5.2 — The traced sub-chain is additionally enum-unreachable

The route from level 3 to level 2 (`0x51822b8` → `0x5182587` → `0x518f1fc`)
requires `esi == 9`. The 12 direct call sites pass only
`{1,2,3,5,6,7,8}`, and `0x51822b8` is never address-taken, so no caller can
supply 9. Even driving all 12 callers would not reach `0x5190a2a` through this
path. This sub-chain is a dead end.

### §5.3 — Correction to the 1.30 chain

The 1.30 gate (`docs/PHASE_1_30_GATE.md` §4.1) printed:

```text
<- 0x23d2874  (component factory, type 0 -> 0x337962a)
<- 0x5190a2a  (caller that never runs in --drive-app)
```

That parent edge is wrong. The factory's call site is `0x519151a`, inside
function `0x5190ce9`:

```text
 5191517:	4c 89 fe             	mov    %r15,%rsi
 519151a:	e8 55 13 24 fd       	call   23d2874 <...nativeAppBridgeV2StartAppWithParams+0x41b6>
```

`0x5190a2a` never calls `0x23d2874` (its calls go to `0x5190817`, `memset`,
`0x215de04`, `0x23d25ec`, `0x23d267c`, …). So the verifier's "one level short"
premise pointed at a branch that is separate from the factory.

### §5.4 — The real factory anchor (outside the 3-level chain)

`0x5190ce9` is installed into a global callback slot by a one-time initializer:

```text
 23d0e78:	48 8d 05 6a fe db 02 	lea    0x2dbfe6a(%rip),%rax   # 5190ce9
 23d0e7f:	48 89 05 ca 47 e9 04 	mov    %rax,0x4e947ca(%rip)   # 7265650
 23d0e86:	c3                   	ret
```

and the slot is invoked here:

```text
 23d2095:	ff 15 b5 35 e9 04    	call   *0x4e935b5(%rip)       # 7265650
```

So the real factory path is:

```text
0x23d2874 (factory) <- 0x519151a (in 0x5190ce9)
                    <- *0x7265650 (slot set by 0x23d0e78)
                    <- 0x23d2095 (in 0x23d1c7a)
```

The export that anchors this path is
`Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2StartAppWithParams`
at `0x23ce6be` (size 523). **The loader already calls it** — see
`recon/logs/probe_1_30_lifecycle.log`:

```text
[1.10] driver: nativeAppBridgeV2StartAppWithParams=0x7ffff0f8a6be
[1.10] driver: call nativeAppBridgeV2StartAppWithParams(env=0x7ffff79b2768, receiver=0x73000000, arg1=(nil))
[1.10] driver: return nativeAppBridgeV2StartAppWithParams
```

The body immediately uses `arg1` as a Java object:

```text
 23ce741:	48 8b 03             	mov    (%rbx),%rax
 23ce746:	48 89 df             	mov    %rbx,%rdi
 23ce749:	4c 89 f6             	mov    %r14,%rsi
 23ce74c:	ff 90 f8 00 00 00    	call   *0xf8(%rax)          # GetObjectClass(arg1)
```

`arg1` is `nullptr` in the current run, and the factory is 0-hit. The most
likely reason the deferred engine-start callback never runs is that this export
needs a non-null params object (the same situation 1.25 fixed for
`V2InitWithParams`), or that the callback is queued on a looper the 1.26 pump
does not service.

### §5.5 — Recommendation

The traced `0x51905dd` chain is a dead end (dormant + enum-unreachable). The
only concrete native lead is §5.4. One bounded test is warranted before
deciding:

**1.32 (one step):** call
`nativeAppBridgeV2StartAppWithParams` with a non-null params `jobject` (reuse
the 1.25 `V2InitWithParams` substitution), pump the looper, and break on
`0x5190ce9` and `0x23d2874`.

- If `0x5190ce9` / `0x23d2874` fires → the renderer ctor is reachable; continue
  to the draw path in 1.33.
- If not → declare 1.x complete and pivot to 2b.

Because the user's stated goal (Luau executor + ImGui overlay via the
`eglSwapBuffers` hook) does **not** require scene render, pivoting to 2b is a
valid choice even without the 1.32 test.

---

## §6. Default launch and ctest

```text
=== 1_31 DEFAULT
$ LD_LIBRARY_PATH=build/android_stubs ./build/src/rbx_launcher \
    --lib recon/tmp/lib/x86_64/libroblox.unpacked.so
default exit=0
(no `[egl_fwd]` / 1.29 / 1.30 lines: opt-in paths unchanged)

=== 1_31 CTEST
100% tests passed out of 6
Total Test time (real) =   8.96 sec
```

No source files were modified in this phase (`git status --short -- src/` is
empty), so the 1.30 hashes are unchanged.

---

## §7. 1.30b cosmetic correction

User observed a **black window** during 1.30's Wayland run. Builder's gate doc
claimed "cleared to bright green."

The clear colour was default black (`GL 0,0,0,0`), not green. Cause unknown;
likely a bug in the `glClearColor` setup path (possibly clearing a pbuffer
instead of the Wayland surface, or the clear colour never being set). This is a
cosmetic bug, not a milestone blocker. Fix in 1.32 or a dedicated cosmetic
phase.

**Not chased in 1.31.**

---

## §8. Verifier section (pending — leave unchecked)

- [ ] Verifier confirmed HEAD `01099918b2d71e157be2119d9e4adeb25e9c45b9` and
      launcher hash `5700becb…`.
- [ ] Verifier confirmed the FDE starts: `0x5190511`, `0x518f1fc`, `0x51822b8`.
- [ ] Verifier reran the exported/pthread/`.data.rel.ro` checks: all zero.
- [ ] Verifier reran `probe_1_31_dispatch.gdb`: `L3-TOTAL=0`, `L2-TOTAL=0`,
      `L1-TOTAL=0`, `EXITCODE=0`.
- [ ] Verifier reran `probe_1_31_callers.gdb`: all 7 level-4 functions 0-hit.
- [ ] Verifier checked the 12 level-3 call sites pass `{1,2,3,5,6,7,8}`
      (never 9) and `0x51822b8` has no address-taken reference.
- [ ] Verifier confirmed the §5.3 correction (`0x23d2874` is called from
      `0x519151a` in `0x5190ce9`, not from `0x5190a2a`).
- [ ] Verifier reran default launcher: exit 0; ctest 6/6.
- [ ] Verifier verdict: `1.31 DEEP-CHAIN` / `1.31 TRIGGER-FOUND` /
      `1.31 1X-COMPLETE`.
