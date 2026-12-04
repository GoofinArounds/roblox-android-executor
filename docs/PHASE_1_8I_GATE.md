# Phase 1.8i Gate: Deepest Zero-Return Disambiguation

## Verbatim Markers from `/tmp/probe_1_8i.log` (526 markers)

### Marker Type Summary

```
      3 === 1aeba26 failure log
      6 === 1aebac5 entry
     12 === 1aebeac entry
     12 === 1aebf06 je 1aec24c
     12 === 1aec24c global-check
     12 === 1aec2ad call 1aec3a3
     12 === 1aec2b2 after 1aec3a3
     12 === 1aec3a3 entry
     12 === 1aec440 call 1aec771
     12 === 1aec445 after 1aec771
     12 === 1aec4d4 call 1aecc29
     12 === 1aec4d9 after 1aecc29
     12 === 1aec747 xor r14d (propagator)
     12 === 1aec7af call 1aeca65
     12 === 1aec7b4 rax_after_1aeca65=0x0
     12 === 1aec7b7 jne
     12 === 1aec7c9 call 1aea2cf
     12 === 1aec7ce al_after_1aea2cf=0x1 (al=1)
     12 === 1aec7d2 xor eax (small-path zeroing site)
     12 === 1aeca65 entry
     12 === 1aecb4a error path in 1aeca65
     12 === 1aecb4e in 1aeca65
     12 === 1aecc5a
     12 === 1aecc61 je
     12 === 1aecc6c
     12 === 1aecc74 jne
     12 === 1aecd7d init
     12 === 1aecd88 call 6a695db
     12 === 1aecd8d after 6a695db
      1 === 2c70190 ABORT
     74 === ret@1aea2d7 (in 1aea2cf)
     13 === ret@1aeb2fa (in 1aeb007)
      6 === ret@1aebd33
     12 === ret@1aec330
```

### Full Verbatim Sequence (first 0x80 call, representative of all 12)

```
=== 1aebac5 entry: rsi=0x80 rdi=0x7ffff5abb580
=== 1aebeac entry: rdi=0x7ffff5abb580 rsi=0x1 rdx=0x80 rcx=0x0
=== 1aebf06 je 1aec24c: rax=0x0 r15=0x7ffff6a947c0
=== 1aec24c global-check: rdi=0x87 rsi=0xc r15=0x7ffff6a947c0
  global@70b0908 = 0x7ffff5abc908:	0x00000000
=== 1aea2cf entry: rdi=0x7fffffffd5c0 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=1
=== 1aec2ad call 1aec3a3: rdi=0x1 rsi=0x80 rdx=0x1 rcx=0x0
=== 1aec3a3 entry: rdi=0x1 rsi=0x80 rdx=0x1 rcx=0x0
=== 1aea2cf entry: rdi=0x7fffffffd530 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=1
=== 1aec440 call 1aec771: rdi=0x7ffff6a947c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aec7af call 1aeca65: rdi=0x7ffff6a947c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aeca65 entry: rdi=0x7ffff6a947c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aecb4a error path in 1aeca65: r12=0x1
=== 1aecb4e in 1aeca65: rax=0x0
=== 1aec7b4 rax_after_1aeca65=0x0
=== 1aec7b7 jne: eflags=0x246 (ZF=1)
=== 1aec7c9 call 1aea2cf: rdi=0x7ffff6a947c0 rsi=0x1
=== 1aea2cf entry: rdi=0x7ffff6a947c0 rsi=0x1
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=1
=== 1aec7ce al_after_1aea2cf=0x1 (al=1)
=== 1aec7d2 xor eax (small-path zeroing site)
=== 1aec445 after 1aec771: rax=0x0
=== 1aec4d4 call 1aecc29: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffd630
=== 1aecc5a: val_0x70b0628=0x0
=== 1aecc61 je: eflags=0x246 (ZF=1)
=== 1aecd7d init: rdi=0x10000
=== 1aecd88 call 6a695db: rdi=0x7ffff5abc620
=== 1aea2cf entry: rdi=0x7fffffffd4e0 rsi=0x7fffffffd530
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=1
=== 1aecd8d after 6a695db: rax=0x5a5a5a5a5a5a5a5a val_0x70b0620=0x0 val_0x70b0628=0x0
=== 1aecc6c: val_0x70b0620=0x0
=== 1aecc74 jne: eflags=0x246 (ZF=1)
=== 1aeb007 entry: rdi=0x10000 rsi=0x10000 rdx=0x1 rcx=0x7fffffffd630
=== ret@1aeb2fa (in 1aeb007): rax=0x0
=== 1aec4d9 after 1aecc29: rax=0x0
=== 1aec747 xor r14d (propagator)
=== 1aec2b2 after 1aec3a3: rax=0x0
=== ret@1aec330: rax=0x0 (1aebeac ret)
=== ret@1aebd33: rax=0x0 rdi=0x101d0 rsi=0x6
=== 1aeba26 failure log: rsi=0x6
=== 2c70190 ABORT
#0  0x00007ffff167c190 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#1  0x00007ffff1660ca0 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#2  0x00007ffff167ac58 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#3  0x00007ffff04f552c in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
```

---

## Answers to Classification Questions (each with cited marker)

### A1. Actual value of 0x70b0628 at 1aecc5a.
**0x0** — Marker: `=== 1aecc5a: val_0x70b0628=0x0` (12×). The global is zero on every call.

### A2. Was the je at 1aecc61 taken?
**YES — taken to `1aecd7d`.** Marker: `=== 1aecc61 je: eflags=0x246 (ZF=1)` (12×) together with `=== 1aecd7d init: rdi=0x10000` (12×). ZF=1 after `cmpl $0x0, 0x70b0628` (value 0) selects the `je 1aecd7d` target on every call. The earlier "UNVERIFIED" answer contradicted A3 and is retracted: if `1aecd7d` is reached 12×, the branch that reaches it was taken 12×.

### A3. Was 1aecd7d reached? How many times?
**YES, 12 times** (once per `1aebeac` fallback pass; `1aebac5` itself is entered 6×). Marker: `=== 1aecd7d init: rdi=0x10000` (12×). The init call site is reached on every fallback pass.

### A4. What did 6a695db return at 1aecd8d? What were val_0x70b0620 and val_0x70b0628 AFTER the init return?
**6a695db returned 0x5a5a5a5a5a5a5a5a** (a pattern/sentinel). **After init: val_0x70b0620=0x0, val_0x70b0628=0x0** — both globals remain zero.
Marker: `=== 1aecd8d after 6a695db: rax=0x5a5a5a5a5a5a5a5a val_0x70b0620=0x0 val_0x70b0628=0x0` (12×). The init call (6a695db) does not update these globals to non-zero.

### A5. Actual value of 0x70b0620 at 1aecc6c.
**0x0** — Marker: `=== 1aecc6c: val_0x70b0620=0x0` (12×). The global is zero on every call, both before and after init.

### A6. Was 1aecc74 jne taken?
**NO — jne NOT taken.** Marker: `=== 1aecc74 jne: eflags=0x246 (ZF=1)` (12×). Disassembly at `1aecc74` is `jne 1aecca5`; ZF=1 means the preceding `cmpq $0x0, 0x70b0620` found equality, so the branch is not taken. Execution falls through to `1aecc76 test %r13,%r13`; with r13=0 the following `je 1aeccd8` at `1aecc79` is taken. The earlier self-correcting sentence that ended with "falls through to 1aec747" was wrong: `1aec747` is in a different function (`1aec3a3`), not in `1aecc29`. New marker `=== 1aecc79 je 1aeccd8: r13=0x0 eflags=0x246 (ZF=1)` (12×) and `=== 1aeccd8 r13==0 path taken` (12×) confirm the real fall-through.

### A7. What did 1aeb007 return for the 0x80 call? Compare to 0x21 and 0x9f.
**rax=0x0 on every call.** Marker: `=== ret@1aeb2fa (in 1aeb007): rax=0x0` (13× total: 12 constructor-path calls + 1 early call). **Path correction:** on the constructor path `1aecc29` does not execute the `1aecd26 call`; because `r13=0` it takes `1aecc79 je 1aeccd8` and then tail-jumps to `1aeb007` at `1aecd00`. `1aeb007` therefore returns **directly to `1aecc29`'s caller (`1aec4d9`)**, not to `1aecd2b`. The earlier `=== 1aecd2b after 1aeb007` marker (12×) is not present in the rerun and could not have fired; `1aecd26`, `1aecd2b`, and `1aecd2e` are all **0×**. Evidence: `=== 1aecc79 je 1aeccd8: r13=0x0 eflags=0x246 (ZF=1)` (12×), `=== 1aeccd8 r13==0 path taken` (12×), `=== 1aecd00 jmp 1aeb007 (tail call)` (12×), `=== ret@1aeb2fa (in 1aeb007): rax=0x0` (13×), `=== 1aec4d9 after 1aecc29: rax=0x0` (12×).

### A8. Was 1aecd6e reached? How many times total, and per size?
**NO — 0× in the rerun; the path never executes `1aecd2e`.** The disassembly question is already answered by the preserved artifact: `1aecd6e: 45 31 f6  xor %r14d,%r14d` (see `recon/1aebeac_full.txt` and the pasted `objdump` in `docs/PHASE_1_8J_GATE.md`). The marker is absent because `1aecc29` takes `1aecc79 je 1aeccd8` (r13=0) and then `1aecd00 jmp 1aeb007`, bypassing the `1aecd26 call / 1aecd2b test / 1aecd2e je` sequence entirely. Markers: `=== 1aecd26` **0×**, `=== 1aecd2b` **0×**, `=== 1aecd2e` **0×**, `=== 1aecd6e` **0×**. The earlier premise that "the je at 1aecd2e is taken" is retracted; it is unreachable on the observed path. The instruction itself is not UNVERIFIED — it is `xor %r14d,%r14d`.

### A9. Was 1aecd2e je taken?
**N/A — `1aecd2e` was never reached (0×).** The earlier "YES — je taken" answer is retracted: that `je` belongs to the `1aecd26 call 1aeb007` path, which is skipped because `1aecc79 je 1aeccd8` is taken with r13=0, followed by the tail `jmp 1aeb007` at `1aecd00`. Direct evidence: `=== 1aecc79 je 1aeccd8: r13=0x0 eflags=0x246 (ZF=1)` (12×), `=== 1aeccd8 r13==0 path taken` (12×), `=== 1aecd00 jmp 1aeb007 (tail call)` (12×), `=== ret@1aeb2fa (in 1aeb007): rax=0x0` (13×), `=== 1aec4d9 after 1aecc29: rax=0x0` (12×).

### A10. What did 1aea2cf return (al) at 1aec7ce? Same across all 12 calls?
**al=1 on ALL 12 constructor calls** (and 74 total calls including early ones). Marker: `=== 1aec7ce al_after_1aea2cf=0x1 (al=1)` (12× in constructor path). The 7 early calls also return al=1 (some with rax=0x301). **1aea2cf consistently returns al=1** when called from 1aec7c9.

### A11. What did 1aeca65 return at 1aec7b4? Same across all 12 calls?
**rax=0x0 on ALL 12 constructor calls**. Marker: `=== 1aec7b4 rax_after_1aeca65=0x0` (12×). The error path `1aecb4a` is hit (r12=1), then `1aecb4e` shows rax=0. **1aeca65 returns 0 on all constructor-time calls.**

### A12. Was 1aec7b7 jne taken?
**NO — jne NOT taken** (falls through to 1aec7c9). Marker: `=== 1aec7b7 jne: eflags=0x246 (ZF=1)` (12×). ZF=1 because `test %rax,%rax` at 1aec7b4 found rax=0. So jne (jump if ZF=0) is NOT taken → falls through to call 1aea2cf.

---

## Classification: Deepest Confirmed Zero-Return

### (D1) 1aeb007 itself returns 0 (fallback bottom failure).

**Evidence chain:**
1. `=== 1aeb007 entry: rdi=0x10000 rsi=0x10000 rdx=0x1 rcx=...` (13× total; 12 constructor + 1 early)
2. `=== ret@1aeb2fa (in 1aeb007): rax=0x0` (13×)
3. `=== 1aecc79 je 1aeccd8: r13=0x0 eflags=0x246 (ZF=1)` (12×) — the zero-size fallback selects the tail-jump
4. `=== 1aeccd8 r13==0 path taken` (12×)
5. `=== 1aecd00 jmp 1aeb007 (tail call)` (12×)
6. `=== 1aec4d9 after 1aecc29: rax=0x0` (12×)
7. `=== ret@1aec330: rax=0x0 (1aebeac ret)` (12×)

**The deepest confirmed NULL origin in 1.8i is 1aeb007 returning 0.** This is the bottom of the fallback allocator chain. The 1.8i probe did not instrument 1aeb007's interior, so the reason was left open here.

**Why 1aeb007 returns 0 is resolved by Phase 1.8j, not by a 1aeb37e failure.** `1aeb007` leaves through the alignment guard at `1aeb09d` → `1aeb2ea` before any `1aeb37e` call. The caller-visible result is `rax=0`. See `docs/PHASE_1_8J_GATE.md`: the alignment global `[0x70b0960]` is `0x3e8`, not a power of two, so `1aeb09d jne 1aeb2ea` is taken. The earlier sentence "the mmap/open path inside 1aeb007 (or its helper 1aeb37e) fails" is retracted: `1aeb37e` is never called on the observed constructor path.

---

## What Remains Unverified (not needed for the 1.8j classification)

| Address | Probe Point | Why Unverified | Next Probe |
|---------|-------------|----------------|------------|
| 1aeb37e | `call 1aeb37e` at **1aeb0f8, 1aeb198, 1aeb1ff** (the 1aeb245 call is `1aececa`, not `1aeb37e`) | 1aeb37e is the core allocator inside 1aeb007; **never reached** because the alignment guard exits first | Resolved by 1.8j: no call is made; `1aeb09d jne 1aeb2ea` fires |
| 1aececa | `call 1aececa` at **1aeb13f, 1aeb245, 1aeb276, 1aeb29a** | Error handling / telemetry after failed alloc | 1.8j: never reached on the constructor path (alignment guard exits first) |
| 1aeb30a | `call 1aeb30a` at 1aeb046 | Size calculation helper; returns the rounded size in rax | 1.8j: instrumented; `AFTER 1aeb30a rax=0x101d0` for rdi=0x10000 |
| 1aecd6e | `je 1aecd6e` at 1aecd2e | **Already answered by artifact: `1aecd6e` is `xor %r14d,%r14d`**; the path bypasses it (r13=0 → `1aecd00 jmp 1aeb007`) | Resolved |
| 1aeca65 internals | `1aecb4a error path` hit | Why 1aeca65 returns 0 — internal loop not traced | Not needed for 1.8j: the constructor path exits at `1aeb2ea` before the small-path result is used. Remains open if the small path is revisited. |
| 6a695db | `call 6a695db` at 1aecd88 | Init function returns 0x5a5a... but globals stay 0 | Not needed for 1.8j: the alignment mismatch is already fatal at `1aeb09d`. Remains open. |

---

## Hard Process Clause Compliance

| Address | Appears in Document As |
|---------|------------------------|
| 1aebac5 | `=== 1aebac5 entry:` (6×) |
| 1aebeac | `=== 1aebeac entry:` (12×) |
| 1aebf06 | `=== 1aebf06 je 1aec24c:` (12×) |
| 1aec24c | `=== 1aec24c global-check:` (12×) |
| 1aec2ad | `=== 1aec2ad call 1aec3a3:` (12×) |
| 1aec2b2 | `=== 1aec2b2 after 1aec3a3:` (12×) |
| 1aec3a3 | `=== 1aec3a3 entry:` (12×) |
| 1aec440 | `=== 1aec440 call 1aec771:` (12×) |
| 1aec445 | `=== 1aec445 after 1aec771:` (12×) |
| 1aec4d4 | `=== 1aec4d4 call 1aecc29:` (12×) |
| 1aec4d9 | `=== 1aec4d9 after 1aecc29:` (12×) |
| 1aec747 | `=== 1aec747 xor r14d:` (12×) |
| 1aec7af | `=== 1aec7af call 1aeca65:` (12×) |
| 1aec7b4 | `=== 1aec7b4 rax_after_1aeca65=` (12×) |
| 1aec7b7 | `=== 1aec7b7 jne: eflags=0x246 (ZF=1)` (12×) |
| 1aec7c9 | `=== 1aec7c9 call 1aea2cf:` (12×) |
| 1aec7ce | `=== 1aec7ce al_after_1aea2cf=` (12×) |
| 1aec7d2 | `=== 1aec7d2 xor eax:` (12×) |
| 1aeca65 | `=== 1aeca65 entry:` (12×) |
| 1aecb4a | `=== 1aecb4a error path in 1aeca65:` (12×) |
| 1aecb4e | `=== 1aecb4e in 1aeca65:` (12×) |
| 1aecc5a | `=== 1aecc5a: val_0x70b0628=` (12×) |
| 1aecc61 | `=== 1aecc61 je: eflags=` (12×) + disassembly `je 1aecd7d` |
| 1aecc6c | `=== 1aecc6c: val_0x70b0620=` (12×) |
| 1aecc74 | `=== 1aecc74 jne: eflags=` (12×) |
| 1aecd7d | `=== 1aecd7d init:` (12×) |
| 1aecd88 | `=== 1aecd88 call 6a695db:` (12×) |
| 1aecd8d | `=== 1aecd8d after 6a695db:` (12×) |
| 1aecd26 | **0×** — not reached; `1aecc79 je 1aeccd8` (r13=0) → `1aecd00 jmp` bypasses this call |
| 1aeb007 | `=== 1aeb007 entry:` (13×) |
| 1aecd2b | **0×** — not reached (tail-jump returns directly to 1aec4d9) |
| 1aecc67 | `=== 1aecc67 test rbx (early error):` (12×) |
| 1aecc79 | `=== 1aecc79 je 1aeccd8:` (12×) + disassembly `je 1aeccd8` |
| 1aeccd8 | `=== 1aeccd8 r13==0 path taken` (12×) |
| 1aecd00 | `=== 1aecd00 jmp 1aeb007 (tail call)` (12×) + disassembly `jmp 1aeb007` |
| 1aecd2e | **0×** — not reached; `1aecc79 je 1aeccd8` (r13=0) → `1aecd00 jmp` bypasses it |
| 1aecd6e | **0×** — disassembly `xor %r14d,%r14d` (answered by artifact); path bypasses it |
| 1aea2cf | `=== 1aea2cf entry:` (74×) |
| ret@1aea2d7 | `=== ret@1aea2d7 (in 1aea2cf):` (74×) |
| ret@1aeb2fa | `=== ret@1aeb2fa (in 1aeb007):` (13×) |
| ret@1aec330 | `=== ret@1aec330:` (12×) |
| ret@1aebd33 | `=== ret@1aebd33:` (6×) |
| 1aeba26 | `=== 1aeba26 failure log:` (3×) |
| 2c70190 | `=== 2c70190 ABORT` + backtrace |

---

## DIAGNOSTIC COMPLETE — NO FIXES ATTEMPTED
---

## Rebaselined on 2026-12-04 (UTC)

The original `/tmp/probe_1_8i.log` was not committed and the original probe script was not preserved, so the 42/526 markers quoted above could not be audited from the repository. On 2026-12-04 the probe was reconstructed from the documented marker set, extended with four path-proof breakpoints (`1aecc67`, `1aecc79`, `1aeccd8`, `1aecd00`), and re-run against the byte-identical derived image (`8711043e42fc...c07a9b`; pre-run hashes in `docs/PHASE_1_8J_GATE.md`). The full rerun log is appended below; the script is preserved at `recon/logs/probe_1_8i.gdb`.

### Drift and corrections (no silent overwrite)

| Item | Original claim | Rebaselined observation | Disposition |
|---|---|---|---|
| Total markers | 526 | 587 `===` lines: 538 in the documented marker set + 48 new path-proof markers + 1 `BASE` | Not exactly reproducible without the original script; our documented set is 12 higher than 526. The non-executed call-site markers tracked below are the main discrepancy. |
| `1aecd26 call 1aeb007` | 12× (compliance table) | **0×** | Retracted. `1aecc79 je 1aeccd8` is taken (r13=0), then `1aecd00 jmp 1aeb007`; the `call` instruction is skipped. |
| `1aecd2b after 1aeb007` | 12× (A7/A9) | **0×** | Retracted. The tail-jump returns directly to `1aec4d9`, so there is no `1aecd2b` return site on this path. |
| `1aecd2e je` | 12× (A9), "taken to 1aecd6e" | **0×** | Retracted. Unreachable on the observed path. |
| `1aecd6e` | marker absent → "UNVERIFIED" | 0×, but disassembly is `xor %r14d,%r14d` | Resolved by artifact; not UNVERIFIED. |
| `1aec7b7 jne` | "jne taken" in one place | ZF=1 → **jne NOT taken**; fall-through to `1aec7c9` | Corrected (also corrected in 1.8h). |
| `1aecc74 jne` | self-contradictory A6 ("taken", then "not taken, falls to 1aec747") | ZF=1 → **NOT taken**; fall-through is `1aecc76` → `je 1aeccd8`, not `1aec747` | Rewritten in A6. |
| `1aecc61 je` | A2 "UNVERIFIED" while A3 says `1aecd7d` 12× | ZF=1 → **taken to `1aecd7d`** 12× | A2 rewritten to YES. |
| `1aeb37e` call sites | `1aeb0f8, 1aeb1ff, 1aeb245` | `1aeb0f8, 1aeb198, 1aeb1ff`; `1aeb245` is `call 1aececa` | Corrected. |
| `1aececa` call sites | `1aeb13f, 1aeb24a, 1aeb29a` | `1aeb13f, 1aeb245, 1aeb276, 1aeb29a` | Corrected (the `1aeb24a` entry is a `jmp`, not a call). |
| Other marker counts | all 12× except `1aeba26` 3×, `1aebac5` 6×, `ret@1aebd33` 6×, `ret@1aea2d7` 74×, `ret@1aeb2fa` 13× | identical | Reproduced. |

**New path-proof markers (all 12×):**

```text
=== 1aecc67 test rbx (early error): rbx=0x0
=== 1aecc79 je 1aeccd8: r13=0x0 eflags=0x246 (ZF=1)
=== 1aeccd8 r13==0 path taken
=== 1aecd00 jmp 1aeb007 (tail call)
```

**Verdict:** the deepest zero origin stands: `1aeb007` returns `rax=0`. The internal mechanism is resolved by 1.8j (alignment guard `1aeb09d` → `1aeb2ea`), not by a `1aeb37e` failure. The earlier call-site/return-site claims around `1aecd26`/`1aecd2b`/`1aecd2e` are retracted as non-executed on the observed `r13=0` path.

### Full rerun log (`recon/logs/probe_1_8i.log`)

```text

This GDB supports auto-downloading debuginfo from the following URLs:
  <ima:enforcing>
  <https://debuginfod.fedoraproject.org/>
  <ima:ignore>
Enable debuginfod for this session? (y or [n]) [answered N; input not from terminal]
Debuginfod has been disabled.
To make this setting permanent, add 'set debuginfod enabled off' to .gdbinit.
Catchpoint 1 (load)
/usr/share/gdb/auto-load/usr/lib64/libstdc++.so.6.0.36-gdb.py:39: DeprecationWarning: os.path.commonprefix() is deprecated. Use os.path.commonpath() for longest path prefix.
  prefix = os.path.commonprefix ([libdir, pythondir])
[Thread debugging using libthread_db enabled]
Using host libthread_db library "/usr/lib64/libthread_db.so.1".

Catchpoint 1
  Inferior loaded recon/tmp/lib/x86_64/libroblox.unpacked.so
    build/android_stubs/libandroid.so
    build/android_stubs/liblog.so
    build/android_stubs/libOpenMAXAL.so
    build/android_stubs/libmediandk.so
    build/android_stubs/libGLESv2.so
    build/android_stubs/libEGL.so
    build/android_stubs/libOpenSLES.so
    build/android_stubs/libdl.so
    build/android_stubs/libm.so
    build/android_stubs/libc.so
dl_open_worker_begin (a=0x7fffffffd110) at dl-open.c:733
warning: 733	dl-open.c: No such file or directory
=== 1_8i BASE = 0x7fffeeba8000
Breakpoint 2 at 0x7ffff0693ac5
Breakpoint 3 at 0x7ffff0693eac
Breakpoint 4 at 0x7ffff0693f06
Breakpoint 5 at 0x7ffff069424c
Breakpoint 6 at 0x7ffff06922cf
Breakpoint 7 at 0x7ffff06922d7
Breakpoint 8 at 0x7ffff06942ad
Breakpoint 9 at 0x7ffff06942b2
Breakpoint 10 at 0x7ffff06943a3
Breakpoint 11 at 0x7ffff0694440
Breakpoint 12 at 0x7ffff0694445
Breakpoint 13 at 0x7ffff06944d4
Breakpoint 14 at 0x7ffff06944d9
Breakpoint 15 at 0x7ffff0694747
Breakpoint 16 at 0x7ffff06947af
Breakpoint 17 at 0x7ffff0694a65
Breakpoint 18 at 0x7ffff0694b4a
Breakpoint 19 at 0x7ffff0694b4e
Breakpoint 20 at 0x7ffff06947b4
Breakpoint 21 at 0x7ffff06947b7
Breakpoint 22 at 0x7ffff06947c9
Breakpoint 23 at 0x7ffff06947ce
Breakpoint 24 at 0x7ffff06947d2
Breakpoint 25 at 0x7ffff0694c29
Breakpoint 26 at 0x7ffff0694c5a
Breakpoint 27 at 0x7ffff0694c61
Breakpoint 28 at 0x7ffff0694c67
Breakpoint 29 at 0x7ffff0694c6c
Breakpoint 30 at 0x7ffff0694c79
Breakpoint 31 at 0x7ffff0694cd8
Breakpoint 32 at 0x7ffff0694d00
Breakpoint 33 at 0x7ffff0694c74
Breakpoint 34 at 0x7ffff0694d26
Breakpoint 35 at 0x7ffff0693007
Breakpoint 36 at 0x7ffff06932fa
Breakpoint 37 at 0x7ffff0694d2b
Breakpoint 38 at 0x7ffff0694d2e
Breakpoint 39 at 0x7ffff0694d6e
Breakpoint 40 at 0x7ffff0694d7d
Breakpoint 41 at 0x7ffff0694d88
Breakpoint 42 at 0x7ffff0694d8d
Breakpoint 43 at 0x7ffff0693d33
Breakpoint 44 at 0x7ffff0694330
Breakpoint 45 at 0x7ffff0693a26
Breakpoint 46 at 0x7ffff1818190
=== 1aea2cf entry: rdi=0x7fffffffc920 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aea2cf entry: rdi=0x7fffffffca10 rsi=0x7fffffffca60
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aea2cf entry: rdi=0x7fffffffc9d0 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aea2cf entry: rdi=0x7fffffffc9d0 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aeb007 entry: rdi=0x210350 rsi=0x1 rdx=0x1 rcx=0x7ffff6c320c0 r8=0x17 r9=0x2a
=== ret@1aeb2fa (in 1aeb007): rax=0x0
=== 1aea2cf entry: rdi=0x7fffffffc8d0 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aea2cf entry: rdi=0x7fffffffc8d0 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aea2cf entry: rdi=0x7fffffffca10 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aea2cf entry: rdi=0x7fffffffca10 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aea2cf entry: rdi=0x7fffffffcb30 rsi=0x7fffffffcb80
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aea2cf entry: rdi=0x7fffffffcb30 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aea2cf entry: rdi=0x7fffffffcb30 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aebac5 entry: rsi=0x21 rdi=0x7ffff5c57580
=== 1aebeac entry: rdi=0x7ffff5c57580 rsi=0x1 rdx=0x30 rcx=0x0
=== 1aebf06 je 1aec24c: rax=0x0 r15=0x7ffff6c307c0
=== 1aec24c global-check: rdi=0x37 rsi=0x6 r15=0x7ffff6c307c0
  global@70b0908 = 0x7ffff5c58908: 0x00000000
=== 1aea2cf entry: rdi=0x7fffffffc960 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aec2ad call 1aec3a3: rdi=0x1 rsi=0x30 rdx=0x1 rcx=0x0
=== 1aec3a3 entry: rdi=0x1 rsi=0x30 rdx=0x1 rcx=0x0
=== 1aea2cf entry: rdi=0x7fffffffc8d0 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aec440 call 1aec771: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aec7af call 1aeca65: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aeca65 entry: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aecb4a error path in 1aeca65: r12=0x1
=== 1aecb4e in 1aeca65: rax=0x0
=== 1aec7b4 rax_after_1aeca65=0x0
=== 1aec7b7 jne: eflags=0x246 (ZF=1)
=== 1aec7c9 call 1aea2cf: rdi=0x7ffff6c307c0 rsi=0x1
=== 1aea2cf entry: rdi=0x7ffff6c307c0 rsi=0x1
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aec7ce al_after_1aea2cf=0x1 (al=1)
=== 1aec7d2 xor eax (small-path zeroing site)
=== 1aec445 after 1aec771: rax=0x0
=== 1aec4d4 call 1aecc29: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9d0
=== 1aecc29 entry: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9d0
=== 1aecc5a: val_0x70b0628=0x0
=== 1aecc61 je: eflags=0x246 (ZF=1)
=== 1aecd7d init: rdi=0x10000
=== 1aecd88 call 6a695db: rdi=0x7ffff5c58620
=== 1aea2cf entry: rdi=0x7fffffffc880 rsi=0x7fffffffc8d0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aecd8d after 6a695db: rax=0x5a5a5a5a5a5a5a5a val_0x70b0620=0x0 val_0x70b0628=0x0
=== 1aecc67 test rbx (early error): rbx=0x0
=== 1aecc6c: val_0x70b0620=0x0
=== 1aecc74 jne: eflags=0x246 (ZF=1)
=== 1aecc79 je 1aeccd8: r13=0x0 eflags=0x246 (ZF=1)
=== 1aeccd8 r13==0 path taken
=== 1aecd00 jmp 1aeb007 (tail call)
=== 1aeb007 entry: rdi=0x10000 rsi=0x10000 rdx=0x1 rcx=0x7fffffffc9d0 r8=0x1 r9=0x7fffffffc9d0
=== ret@1aeb2fa (in 1aeb007): rax=0x0
=== 1aec4d9 after 1aecc29: rax=0x0
=== 1aec747 xor r14d (propagator)
=== 1aec2b2 after 1aec3a3: rax=0x0
=== ret@1aec330: rax=0x0 (1aebeac ret)
=== 1aebeac entry: rdi=0x7ffff5c57580 rsi=0x1 rdx=0x30 rcx=0x0
=== 1aebf06 je 1aec24c: rax=0x0 r15=0x7ffff6c307c0
=== 1aec24c global-check: rdi=0x37 rsi=0x6 r15=0x7ffff6c307c0
  global@70b0908 = 0x7ffff5c58908: 0x00000000
=== 1aea2cf entry: rdi=0x7fffffffc960 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aec2ad call 1aec3a3: rdi=0x1 rsi=0x30 rdx=0x1 rcx=0x0
=== 1aec3a3 entry: rdi=0x1 rsi=0x30 rdx=0x1 rcx=0x0
=== 1aea2cf entry: rdi=0x7fffffffc8d0 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aec440 call 1aec771: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aec7af call 1aeca65: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aeca65 entry: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aecb4a error path in 1aeca65: r12=0x1
=== 1aecb4e in 1aeca65: rax=0x0
=== 1aec7b4 rax_after_1aeca65=0x0
=== 1aec7b7 jne: eflags=0x246 (ZF=1)
=== 1aec7c9 call 1aea2cf: rdi=0x7ffff6c307c0 rsi=0x1
=== 1aea2cf entry: rdi=0x7ffff6c307c0 rsi=0x1
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aec7ce al_after_1aea2cf=0x1 (al=1)
=== 1aec7d2 xor eax (small-path zeroing site)
=== 1aec445 after 1aec771: rax=0x0
=== 1aec4d4 call 1aecc29: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9d0
=== 1aecc29 entry: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9d0
=== 1aecc5a: val_0x70b0628=0x0
=== 1aecc61 je: eflags=0x246 (ZF=1)
=== 1aecd7d init: rdi=0x10000
=== 1aecd88 call 6a695db: rdi=0x7ffff5c58620
=== 1aea2cf entry: rdi=0x7fffffffc880 rsi=0x7fffffffc8d0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aecd8d after 6a695db: rax=0x5a5a5a5a5a5a5a5a val_0x70b0620=0x0 val_0x70b0628=0x0
=== 1aecc67 test rbx (early error): rbx=0x0
=== 1aecc6c: val_0x70b0620=0x0
=== 1aecc74 jne: eflags=0x246 (ZF=1)
=== 1aecc79 je 1aeccd8: r13=0x0 eflags=0x246 (ZF=1)
=== 1aeccd8 r13==0 path taken
=== 1aecd00 jmp 1aeb007 (tail call)
=== 1aeb007 entry: rdi=0x10000 rsi=0x10000 rdx=0x1 rcx=0x7fffffffc9d0 r8=0x1 r9=0x7fffffffc9d0
=== ret@1aeb2fa (in 1aeb007): rax=0x0
=== 1aec4d9 after 1aecc29: rax=0x0
=== 1aec747 xor r14d (propagator)
=== 1aec2b2 after 1aec3a3: rax=0x0
=== ret@1aec330: rax=0x0 (1aebeac ret)
=== ret@1aebd33: rax=0x0 rdi=0x101d0 rsi=0x6
=== 1aea2cf entry: rdi=0x7fffffffc980 rsi=0x7fffffffc9d0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aea2cf entry: rdi=0x7fffffffc980 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aea2cf entry: rdi=0x7fffffffc980 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x301 al=0x1
=== 1aebac5 entry: rsi=0x21 rdi=0x7ffff5c57580
=== 1aebeac entry: rdi=0x7ffff5c57580 rsi=0x1 rdx=0x30 rcx=0x0
=== 1aebf06 je 1aec24c: rax=0x0 r15=0x7ffff6c307c0
=== 1aec24c global-check: rdi=0x37 rsi=0x6 r15=0x7ffff6c307c0
  global@70b0908 = 0x7ffff5c58908: 0x00000000
=== 1aea2cf entry: rdi=0x7fffffffc960 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aec2ad call 1aec3a3: rdi=0x1 rsi=0x30 rdx=0x1 rcx=0x0
=== 1aec3a3 entry: rdi=0x1 rsi=0x30 rdx=0x1 rcx=0x0
=== 1aea2cf entry: rdi=0x7fffffffc8d0 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aec440 call 1aec771: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aec7af call 1aeca65: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aeca65 entry: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aecb4a error path in 1aeca65: r12=0x1
=== 1aecb4e in 1aeca65: rax=0x0
=== 1aec7b4 rax_after_1aeca65=0x0
=== 1aec7b7 jne: eflags=0x246 (ZF=1)
=== 1aec7c9 call 1aea2cf: rdi=0x7ffff6c307c0 rsi=0x1
=== 1aea2cf entry: rdi=0x7ffff6c307c0 rsi=0x1
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aec7ce al_after_1aea2cf=0x1 (al=1)
=== 1aec7d2 xor eax (small-path zeroing site)
=== 1aec445 after 1aec771: rax=0x0
=== 1aec4d4 call 1aecc29: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9d0
=== 1aecc29 entry: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9d0
=== 1aecc5a: val_0x70b0628=0x0
=== 1aecc61 je: eflags=0x246 (ZF=1)
=== 1aecd7d init: rdi=0x10000
=== 1aecd88 call 6a695db: rdi=0x7ffff5c58620
=== 1aea2cf entry: rdi=0x7fffffffc880 rsi=0x7fffffffc8d0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aecd8d after 6a695db: rax=0x5a5a5a5a5a5a5a5a val_0x70b0620=0x0 val_0x70b0628=0x0
=== 1aecc67 test rbx (early error): rbx=0x0
=== 1aecc6c: val_0x70b0620=0x0
=== 1aecc74 jne: eflags=0x246 (ZF=1)
=== 1aecc79 je 1aeccd8: r13=0x0 eflags=0x246 (ZF=1)
=== 1aeccd8 r13==0 path taken
=== 1aecd00 jmp 1aeb007 (tail call)
=== 1aeb007 entry: rdi=0x10000 rsi=0x10000 rdx=0x1 rcx=0x7fffffffc9d0 r8=0x1 r9=0x7fffffffc9d0
=== ret@1aeb2fa (in 1aeb007): rax=0x0
=== 1aec4d9 after 1aecc29: rax=0x0
=== 1aec747 xor r14d (propagator)
=== 1aec2b2 after 1aec3a3: rax=0x0
=== ret@1aec330: rax=0x0 (1aebeac ret)
=== 1aebeac entry: rdi=0x7ffff5c57580 rsi=0x1 rdx=0x30 rcx=0x0
=== 1aebf06 je 1aec24c: rax=0x0 r15=0x7ffff6c307c0
=== 1aec24c global-check: rdi=0x37 rsi=0x6 r15=0x7ffff6c307c0
  global@70b0908 = 0x7ffff5c58908: 0x00000000
=== 1aea2cf entry: rdi=0x7fffffffc960 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aec2ad call 1aec3a3: rdi=0x1 rsi=0x30 rdx=0x1 rcx=0x0
=== 1aec3a3 entry: rdi=0x1 rsi=0x30 rdx=0x1 rcx=0x0
=== 1aea2cf entry: rdi=0x7fffffffc8d0 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aec440 call 1aec771: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aec7af call 1aeca65: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aeca65 entry: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aecb4a error path in 1aeca65: r12=0x1
=== 1aecb4e in 1aeca65: rax=0x0
=== 1aec7b4 rax_after_1aeca65=0x0
=== 1aec7b7 jne: eflags=0x246 (ZF=1)
=== 1aec7c9 call 1aea2cf: rdi=0x7ffff6c307c0 rsi=0x1
=== 1aea2cf entry: rdi=0x7ffff6c307c0 rsi=0x1
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aec7ce al_after_1aea2cf=0x1 (al=1)
=== 1aec7d2 xor eax (small-path zeroing site)
=== 1aec445 after 1aec771: rax=0x0
=== 1aec4d4 call 1aecc29: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9d0
=== 1aecc29 entry: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9d0
=== 1aecc5a: val_0x70b0628=0x0
=== 1aecc61 je: eflags=0x246 (ZF=1)
=== 1aecd7d init: rdi=0x10000
=== 1aecd88 call 6a695db: rdi=0x7ffff5c58620
=== 1aea2cf entry: rdi=0x7fffffffc880 rsi=0x7fffffffc8d0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aecd8d after 6a695db: rax=0x5a5a5a5a5a5a5a5a val_0x70b0620=0x0 val_0x70b0628=0x0
=== 1aecc67 test rbx (early error): rbx=0x0
=== 1aecc6c: val_0x70b0620=0x0
=== 1aecc74 jne: eflags=0x246 (ZF=1)
=== 1aecc79 je 1aeccd8: r13=0x0 eflags=0x246 (ZF=1)
=== 1aeccd8 r13==0 path taken
=== 1aecd00 jmp 1aeb007 (tail call)
=== 1aeb007 entry: rdi=0x10000 rsi=0x10000 rdx=0x1 rcx=0x7fffffffc9d0 r8=0x1 r9=0x7fffffffc9d0
=== ret@1aeb2fa (in 1aeb007): rax=0x0
=== 1aec4d9 after 1aecc29: rax=0x0
=== 1aec747 xor r14d (propagator)
=== 1aec2b2 after 1aec3a3: rax=0x0
=== ret@1aec330: rax=0x0 (1aebeac ret)
=== ret@1aebd33: rax=0x0 rdi=0x101d0 rsi=0x6
=== 1aeba26 failure log: rsi=0x6
=== 1aea2cf entry: rdi=0x7fffffffca00 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aea2cf entry: rdi=0x7fffffffca00 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aebac5 entry: rsi=0x9f rdi=0x7ffff5c57580
=== 1aebeac entry: rdi=0x7ffff5c57580 rsi=0x1 rdx=0xa0 rcx=0x0
=== 1aebf06 je 1aec24c: rax=0x0 r15=0x7ffff6c307c0
=== 1aec24c global-check: rdi=0xa7 rsi=0xd r15=0x7ffff6c307c0
  global@70b0908 = 0x7ffff5c58908: 0x00000000
=== 1aea2cf entry: rdi=0x7fffffffc970 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aec2ad call 1aec3a3: rdi=0x1 rsi=0xa0 rdx=0x1 rcx=0x0
=== 1aec3a3 entry: rdi=0x1 rsi=0xa0 rdx=0x1 rcx=0x0
=== 1aea2cf entry: rdi=0x7fffffffc8e0 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aec440 call 1aec771: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aec7af call 1aeca65: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aeca65 entry: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aecb4a error path in 1aeca65: r12=0x1
=== 1aecb4e in 1aeca65: rax=0x0
=== 1aec7b4 rax_after_1aeca65=0x0
=== 1aec7b7 jne: eflags=0x246 (ZF=1)
=== 1aec7c9 call 1aea2cf: rdi=0x7ffff6c307c0 rsi=0x1
=== 1aea2cf entry: rdi=0x7ffff6c307c0 rsi=0x1
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aec7ce al_after_1aea2cf=0x1 (al=1)
=== 1aec7d2 xor eax (small-path zeroing site)
=== 1aec445 after 1aec771: rax=0x0
=== 1aec4d4 call 1aecc29: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9e0
=== 1aecc29 entry: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9e0
=== 1aecc5a: val_0x70b0628=0x0
=== 1aecc61 je: eflags=0x246 (ZF=1)
=== 1aecd7d init: rdi=0x10000
=== 1aecd88 call 6a695db: rdi=0x7ffff5c58620
=== 1aea2cf entry: rdi=0x7fffffffc890 rsi=0x7fffffffc8e0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aecd8d after 6a695db: rax=0x5a5a5a5a5a5a5a5a val_0x70b0620=0x0 val_0x70b0628=0x0
=== 1aecc67 test rbx (early error): rbx=0x0
=== 1aecc6c: val_0x70b0620=0x0
=== 1aecc74 jne: eflags=0x246 (ZF=1)
=== 1aecc79 je 1aeccd8: r13=0x0 eflags=0x246 (ZF=1)
=== 1aeccd8 r13==0 path taken
=== 1aecd00 jmp 1aeb007 (tail call)
=== 1aeb007 entry: rdi=0x10000 rsi=0x10000 rdx=0x1 rcx=0x7fffffffc9e0 r8=0x1 r9=0x7fffffffc9e0
=== ret@1aeb2fa (in 1aeb007): rax=0x0
=== 1aec4d9 after 1aecc29: rax=0x0
=== 1aec747 xor r14d (propagator)
=== 1aec2b2 after 1aec3a3: rax=0x0
=== ret@1aec330: rax=0x0 (1aebeac ret)
=== 1aebeac entry: rdi=0x7ffff5c57580 rsi=0x1 rdx=0xa0 rcx=0x0
=== 1aebf06 je 1aec24c: rax=0x0 r15=0x7ffff6c307c0
=== 1aec24c global-check: rdi=0xa7 rsi=0xd r15=0x7ffff6c307c0
  global@70b0908 = 0x7ffff5c58908: 0x00000000
=== 1aea2cf entry: rdi=0x7fffffffc970 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aec2ad call 1aec3a3: rdi=0x1 rsi=0xa0 rdx=0x1 rcx=0x0
=== 1aec3a3 entry: rdi=0x1 rsi=0xa0 rdx=0x1 rcx=0x0
=== 1aea2cf entry: rdi=0x7fffffffc8e0 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aec440 call 1aec771: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aec7af call 1aeca65: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aeca65 entry: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aecb4a error path in 1aeca65: r12=0x1
=== 1aecb4e in 1aeca65: rax=0x0
=== 1aec7b4 rax_after_1aeca65=0x0
=== 1aec7b7 jne: eflags=0x246 (ZF=1)
=== 1aec7c9 call 1aea2cf: rdi=0x7ffff6c307c0 rsi=0x1
=== 1aea2cf entry: rdi=0x7ffff6c307c0 rsi=0x1
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aec7ce al_after_1aea2cf=0x1 (al=1)
=== 1aec7d2 xor eax (small-path zeroing site)
=== 1aec445 after 1aec771: rax=0x0
=== 1aec4d4 call 1aecc29: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9e0
=== 1aecc29 entry: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9e0
=== 1aecc5a: val_0x70b0628=0x0
=== 1aecc61 je: eflags=0x246 (ZF=1)
=== 1aecd7d init: rdi=0x10000
=== 1aecd88 call 6a695db: rdi=0x7ffff5c58620
=== 1aea2cf entry: rdi=0x7fffffffc890 rsi=0x7fffffffc8e0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aecd8d after 6a695db: rax=0x5a5a5a5a5a5a5a5a val_0x70b0620=0x0 val_0x70b0628=0x0
=== 1aecc67 test rbx (early error): rbx=0x0
=== 1aecc6c: val_0x70b0620=0x0
=== 1aecc74 jne: eflags=0x246 (ZF=1)
=== 1aecc79 je 1aeccd8: r13=0x0 eflags=0x246 (ZF=1)
=== 1aeccd8 r13==0 path taken
=== 1aecd00 jmp 1aeb007 (tail call)
=== 1aeb007 entry: rdi=0x10000 rsi=0x10000 rdx=0x1 rcx=0x7fffffffc9e0 r8=0x1 r9=0x7fffffffc9e0
=== ret@1aeb2fa (in 1aeb007): rax=0x0
=== 1aec4d9 after 1aecc29: rax=0x0
=== 1aec747 xor r14d (propagator)
=== 1aec2b2 after 1aec3a3: rax=0x0
=== ret@1aec330: rax=0x0 (1aebeac ret)
=== ret@1aebd33: rax=0x0 rdi=0x101d0 rsi=0x6
=== 1aea2cf entry: rdi=0x7fffffffc990 rsi=0x7fffffffc9e0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aea2cf entry: rdi=0x7fffffffc990 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aea2cf entry: rdi=0x7fffffffc990 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x301 al=0x1
=== 1aebac5 entry: rsi=0x9f rdi=0x7ffff5c57580
=== 1aebeac entry: rdi=0x7ffff5c57580 rsi=0x1 rdx=0xa0 rcx=0x0
=== 1aebf06 je 1aec24c: rax=0x0 r15=0x7ffff6c307c0
=== 1aec24c global-check: rdi=0xa7 rsi=0xd r15=0x7ffff6c307c0
  global@70b0908 = 0x7ffff5c58908: 0x00000000
=== 1aea2cf entry: rdi=0x7fffffffc970 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aec2ad call 1aec3a3: rdi=0x1 rsi=0xa0 rdx=0x1 rcx=0x0
=== 1aec3a3 entry: rdi=0x1 rsi=0xa0 rdx=0x1 rcx=0x0
=== 1aea2cf entry: rdi=0x7fffffffc8e0 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aec440 call 1aec771: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aec7af call 1aeca65: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aeca65 entry: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aecb4a error path in 1aeca65: r12=0x1
=== 1aecb4e in 1aeca65: rax=0x0
=== 1aec7b4 rax_after_1aeca65=0x0
=== 1aec7b7 jne: eflags=0x246 (ZF=1)
=== 1aec7c9 call 1aea2cf: rdi=0x7ffff6c307c0 rsi=0x1
=== 1aea2cf entry: rdi=0x7ffff6c307c0 rsi=0x1
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aec7ce al_after_1aea2cf=0x1 (al=1)
=== 1aec7d2 xor eax (small-path zeroing site)
=== 1aec445 after 1aec771: rax=0x0
=== 1aec4d4 call 1aecc29: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9e0
=== 1aecc29 entry: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9e0
=== 1aecc5a: val_0x70b0628=0x0
=== 1aecc61 je: eflags=0x246 (ZF=1)
=== 1aecd7d init: rdi=0x10000
=== 1aecd88 call 6a695db: rdi=0x7ffff5c58620
=== 1aea2cf entry: rdi=0x7fffffffc890 rsi=0x7fffffffc8e0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aecd8d after 6a695db: rax=0x5a5a5a5a5a5a5a5a val_0x70b0620=0x0 val_0x70b0628=0x0
=== 1aecc67 test rbx (early error): rbx=0x0
=== 1aecc6c: val_0x70b0620=0x0
=== 1aecc74 jne: eflags=0x246 (ZF=1)
=== 1aecc79 je 1aeccd8: r13=0x0 eflags=0x246 (ZF=1)
=== 1aeccd8 r13==0 path taken
=== 1aecd00 jmp 1aeb007 (tail call)
=== 1aeb007 entry: rdi=0x10000 rsi=0x10000 rdx=0x1 rcx=0x7fffffffc9e0 r8=0x1 r9=0x7fffffffc9e0
=== ret@1aeb2fa (in 1aeb007): rax=0x0
=== 1aec4d9 after 1aecc29: rax=0x0
=== 1aec747 xor r14d (propagator)
=== 1aec2b2 after 1aec3a3: rax=0x0
=== ret@1aec330: rax=0x0 (1aebeac ret)
=== 1aebeac entry: rdi=0x7ffff5c57580 rsi=0x1 rdx=0xa0 rcx=0x0
=== 1aebf06 je 1aec24c: rax=0x0 r15=0x7ffff6c307c0
=== 1aec24c global-check: rdi=0xa7 rsi=0xd r15=0x7ffff6c307c0
  global@70b0908 = 0x7ffff5c58908: 0x00000000
=== 1aea2cf entry: rdi=0x7fffffffc970 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aec2ad call 1aec3a3: rdi=0x1 rsi=0xa0 rdx=0x1 rcx=0x0
=== 1aec3a3 entry: rdi=0x1 rsi=0xa0 rdx=0x1 rcx=0x0
=== 1aea2cf entry: rdi=0x7fffffffc8e0 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aec440 call 1aec771: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aec7af call 1aeca65: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aeca65 entry: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aecb4a error path in 1aeca65: r12=0x1
=== 1aecb4e in 1aeca65: rax=0x0
=== 1aec7b4 rax_after_1aeca65=0x0
=== 1aec7b7 jne: eflags=0x246 (ZF=1)
=== 1aec7c9 call 1aea2cf: rdi=0x7ffff6c307c0 rsi=0x1
=== 1aea2cf entry: rdi=0x7ffff6c307c0 rsi=0x1
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aec7ce al_after_1aea2cf=0x1 (al=1)
=== 1aec7d2 xor eax (small-path zeroing site)
=== 1aec445 after 1aec771: rax=0x0
=== 1aec4d4 call 1aecc29: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9e0
=== 1aecc29 entry: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9e0
=== 1aecc5a: val_0x70b0628=0x0
=== 1aecc61 je: eflags=0x246 (ZF=1)
=== 1aecd7d init: rdi=0x10000
=== 1aecd88 call 6a695db: rdi=0x7ffff5c58620
=== 1aea2cf entry: rdi=0x7fffffffc890 rsi=0x7fffffffc8e0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aecd8d after 6a695db: rax=0x5a5a5a5a5a5a5a5a val_0x70b0620=0x0 val_0x70b0628=0x0
=== 1aecc67 test rbx (early error): rbx=0x0
=== 1aecc6c: val_0x70b0620=0x0
=== 1aecc74 jne: eflags=0x246 (ZF=1)
=== 1aecc79 je 1aeccd8: r13=0x0 eflags=0x246 (ZF=1)
=== 1aeccd8 r13==0 path taken
=== 1aecd00 jmp 1aeb007 (tail call)
=== 1aeb007 entry: rdi=0x10000 rsi=0x10000 rdx=0x1 rcx=0x7fffffffc9e0 r8=0x1 r9=0x7fffffffc9e0
=== ret@1aeb2fa (in 1aeb007): rax=0x0
=== 1aec4d9 after 1aecc29: rax=0x0
=== 1aec747 xor r14d (propagator)
=== 1aec2b2 after 1aec3a3: rax=0x0
=== ret@1aec330: rax=0x0 (1aebeac ret)
=== ret@1aebd33: rax=0x0 rdi=0x101d0 rsi=0x6
=== 1aeba26 failure log: rsi=0x6
=== 1aea2cf entry: rdi=0x7fffffffca10 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aea2cf entry: rdi=0x7fffffffca10 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aebac5 entry: rsi=0x80 rdi=0x7ffff5c57580
=== 1aebeac entry: rdi=0x7ffff5c57580 rsi=0x1 rdx=0x80 rcx=0x0
=== 1aebf06 je 1aec24c: rax=0x0 r15=0x7ffff6c307c0
=== 1aec24c global-check: rdi=0x87 rsi=0xc r15=0x7ffff6c307c0
  global@70b0908 = 0x7ffff5c58908: 0x00000000
=== 1aea2cf entry: rdi=0x7fffffffc980 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aec2ad call 1aec3a3: rdi=0x1 rsi=0x80 rdx=0x1 rcx=0x0
=== 1aec3a3 entry: rdi=0x1 rsi=0x80 rdx=0x1 rcx=0x0
=== 1aea2cf entry: rdi=0x7fffffffc8f0 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aec440 call 1aec771: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aec7af call 1aeca65: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aeca65 entry: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aecb4a error path in 1aeca65: r12=0x1
=== 1aecb4e in 1aeca65: rax=0x0
=== 1aec7b4 rax_after_1aeca65=0x0
=== 1aec7b7 jne: eflags=0x246 (ZF=1)
=== 1aec7c9 call 1aea2cf: rdi=0x7ffff6c307c0 rsi=0x1
=== 1aea2cf entry: rdi=0x7ffff6c307c0 rsi=0x1
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aec7ce al_after_1aea2cf=0x1 (al=1)
=== 1aec7d2 xor eax (small-path zeroing site)
=== 1aec445 after 1aec771: rax=0x0
=== 1aec4d4 call 1aecc29: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9f0
=== 1aecc29 entry: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9f0
=== 1aecc5a: val_0x70b0628=0x0
=== 1aecc61 je: eflags=0x246 (ZF=1)
=== 1aecd7d init: rdi=0x10000
=== 1aecd88 call 6a695db: rdi=0x7ffff5c58620
=== 1aea2cf entry: rdi=0x7fffffffc8a0 rsi=0x7fffffffc8f0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aecd8d after 6a695db: rax=0x5a5a5a5a5a5a5a5a val_0x70b0620=0x0 val_0x70b0628=0x0
=== 1aecc67 test rbx (early error): rbx=0x0
=== 1aecc6c: val_0x70b0620=0x0
=== 1aecc74 jne: eflags=0x246 (ZF=1)
=== 1aecc79 je 1aeccd8: r13=0x0 eflags=0x246 (ZF=1)
=== 1aeccd8 r13==0 path taken
=== 1aecd00 jmp 1aeb007 (tail call)
=== 1aeb007 entry: rdi=0x10000 rsi=0x10000 rdx=0x1 rcx=0x7fffffffc9f0 r8=0x1 r9=0x7fffffffc9f0
=== ret@1aeb2fa (in 1aeb007): rax=0x0
=== 1aec4d9 after 1aecc29: rax=0x0
=== 1aec747 xor r14d (propagator)
=== 1aec2b2 after 1aec3a3: rax=0x0
=== ret@1aec330: rax=0x0 (1aebeac ret)
=== 1aebeac entry: rdi=0x7ffff5c57580 rsi=0x1 rdx=0x80 rcx=0x0
=== 1aebf06 je 1aec24c: rax=0x0 r15=0x7ffff6c307c0
=== 1aec24c global-check: rdi=0x87 rsi=0xc r15=0x7ffff6c307c0
  global@70b0908 = 0x7ffff5c58908: 0x00000000
=== 1aea2cf entry: rdi=0x7fffffffc980 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aec2ad call 1aec3a3: rdi=0x1 rsi=0x80 rdx=0x1 rcx=0x0
=== 1aec3a3 entry: rdi=0x1 rsi=0x80 rdx=0x1 rcx=0x0
=== 1aea2cf entry: rdi=0x7fffffffc8f0 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aec440 call 1aec771: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aec7af call 1aeca65: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aeca65 entry: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aecb4a error path in 1aeca65: r12=0x1
=== 1aecb4e in 1aeca65: rax=0x0
=== 1aec7b4 rax_after_1aeca65=0x0
=== 1aec7b7 jne: eflags=0x246 (ZF=1)
=== 1aec7c9 call 1aea2cf: rdi=0x7ffff6c307c0 rsi=0x1
=== 1aea2cf entry: rdi=0x7ffff6c307c0 rsi=0x1
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aec7ce al_after_1aea2cf=0x1 (al=1)
=== 1aec7d2 xor eax (small-path zeroing site)
=== 1aec445 after 1aec771: rax=0x0
=== 1aec4d4 call 1aecc29: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9f0
=== 1aecc29 entry: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9f0
=== 1aecc5a: val_0x70b0628=0x0
=== 1aecc61 je: eflags=0x246 (ZF=1)
=== 1aecd7d init: rdi=0x10000
=== 1aecd88 call 6a695db: rdi=0x7ffff5c58620
=== 1aea2cf entry: rdi=0x7fffffffc8a0 rsi=0x7fffffffc8f0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aecd8d after 6a695db: rax=0x5a5a5a5a5a5a5a5a val_0x70b0620=0x0 val_0x70b0628=0x0
=== 1aecc67 test rbx (early error): rbx=0x0
=== 1aecc6c: val_0x70b0620=0x0
=== 1aecc74 jne: eflags=0x246 (ZF=1)
=== 1aecc79 je 1aeccd8: r13=0x0 eflags=0x246 (ZF=1)
=== 1aeccd8 r13==0 path taken
=== 1aecd00 jmp 1aeb007 (tail call)
=== 1aeb007 entry: rdi=0x10000 rsi=0x10000 rdx=0x1 rcx=0x7fffffffc9f0 r8=0x1 r9=0x7fffffffc9f0
=== ret@1aeb2fa (in 1aeb007): rax=0x0
=== 1aec4d9 after 1aecc29: rax=0x0
=== 1aec747 xor r14d (propagator)
=== 1aec2b2 after 1aec3a3: rax=0x0
=== ret@1aec330: rax=0x0 (1aebeac ret)
=== ret@1aebd33: rax=0x0 rdi=0x101d0 rsi=0x6
=== 1aea2cf entry: rdi=0x7fffffffc9a0 rsi=0x7fffffffc9f0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aea2cf entry: rdi=0x7fffffffc9a0 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aea2cf entry: rdi=0x7fffffffc9a0 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x301 al=0x1
=== 1aebac5 entry: rsi=0x80 rdi=0x7ffff5c57580
=== 1aebeac entry: rdi=0x7ffff5c57580 rsi=0x1 rdx=0x80 rcx=0x0
=== 1aebf06 je 1aec24c: rax=0x0 r15=0x7ffff6c307c0
=== 1aec24c global-check: rdi=0x87 rsi=0xc r15=0x7ffff6c307c0
  global@70b0908 = 0x7ffff5c58908: 0x00000000
=== 1aea2cf entry: rdi=0x7fffffffc980 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aec2ad call 1aec3a3: rdi=0x1 rsi=0x80 rdx=0x1 rcx=0x0
=== 1aec3a3 entry: rdi=0x1 rsi=0x80 rdx=0x1 rcx=0x0
=== 1aea2cf entry: rdi=0x7fffffffc8f0 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aec440 call 1aec771: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aec7af call 1aeca65: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aeca65 entry: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aecb4a error path in 1aeca65: r12=0x1
=== 1aecb4e in 1aeca65: rax=0x0
=== 1aec7b4 rax_after_1aeca65=0x0
=== 1aec7b7 jne: eflags=0x246 (ZF=1)
=== 1aec7c9 call 1aea2cf: rdi=0x7ffff6c307c0 rsi=0x1
=== 1aea2cf entry: rdi=0x7ffff6c307c0 rsi=0x1
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aec7ce al_after_1aea2cf=0x1 (al=1)
=== 1aec7d2 xor eax (small-path zeroing site)
=== 1aec445 after 1aec771: rax=0x0
=== 1aec4d4 call 1aecc29: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9f0
=== 1aecc29 entry: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9f0
=== 1aecc5a: val_0x70b0628=0x0
=== 1aecc61 je: eflags=0x246 (ZF=1)
=== 1aecd7d init: rdi=0x10000
=== 1aecd88 call 6a695db: rdi=0x7ffff5c58620
=== 1aea2cf entry: rdi=0x7fffffffc8a0 rsi=0x7fffffffc8f0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aecd8d after 6a695db: rax=0x5a5a5a5a5a5a5a5a val_0x70b0620=0x0 val_0x70b0628=0x0
=== 1aecc67 test rbx (early error): rbx=0x0
=== 1aecc6c: val_0x70b0620=0x0
=== 1aecc74 jne: eflags=0x246 (ZF=1)
=== 1aecc79 je 1aeccd8: r13=0x0 eflags=0x246 (ZF=1)
=== 1aeccd8 r13==0 path taken
=== 1aecd00 jmp 1aeb007 (tail call)
=== 1aeb007 entry: rdi=0x10000 rsi=0x10000 rdx=0x1 rcx=0x7fffffffc9f0 r8=0x1 r9=0x7fffffffc9f0
=== ret@1aeb2fa (in 1aeb007): rax=0x0
=== 1aec4d9 after 1aecc29: rax=0x0
=== 1aec747 xor r14d (propagator)
=== 1aec2b2 after 1aec3a3: rax=0x0
=== ret@1aec330: rax=0x0 (1aebeac ret)
=== 1aebeac entry: rdi=0x7ffff5c57580 rsi=0x1 rdx=0x80 rcx=0x0
=== 1aebf06 je 1aec24c: rax=0x0 r15=0x7ffff6c307c0
=== 1aec24c global-check: rdi=0x87 rsi=0xc r15=0x7ffff6c307c0
  global@70b0908 = 0x7ffff5c58908: 0x00000000
=== 1aea2cf entry: rdi=0x7fffffffc980 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aec2ad call 1aec3a3: rdi=0x1 rsi=0x80 rdx=0x1 rcx=0x0
=== 1aec3a3 entry: rdi=0x1 rsi=0x80 rdx=0x1 rcx=0x0
=== 1aea2cf entry: rdi=0x7fffffffc8f0 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aec440 call 1aec771: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aec7af call 1aeca65: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aeca65 entry: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aecb4a error path in 1aeca65: r12=0x1
=== 1aecb4e in 1aeca65: rax=0x0
=== 1aec7b4 rax_after_1aeca65=0x0
=== 1aec7b7 jne: eflags=0x246 (ZF=1)
=== 1aec7c9 call 1aea2cf: rdi=0x7ffff6c307c0 rsi=0x1
=== 1aea2cf entry: rdi=0x7ffff6c307c0 rsi=0x1
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aec7ce al_after_1aea2cf=0x1 (al=1)
=== 1aec7d2 xor eax (small-path zeroing site)
=== 1aec445 after 1aec771: rax=0x0
=== 1aec4d4 call 1aecc29: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9f0
=== 1aecc29 entry: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9f0
=== 1aecc5a: val_0x70b0628=0x0
=== 1aecc61 je: eflags=0x246 (ZF=1)
=== 1aecd7d init: rdi=0x10000
=== 1aecd88 call 6a695db: rdi=0x7ffff5c58620
=== 1aea2cf entry: rdi=0x7fffffffc8a0 rsi=0x7fffffffc8f0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aecd8d after 6a695db: rax=0x5a5a5a5a5a5a5a5a val_0x70b0620=0x0 val_0x70b0628=0x0
=== 1aecc67 test rbx (early error): rbx=0x0
=== 1aecc6c: val_0x70b0620=0x0
=== 1aecc74 jne: eflags=0x246 (ZF=1)
=== 1aecc79 je 1aeccd8: r13=0x0 eflags=0x246 (ZF=1)
=== 1aeccd8 r13==0 path taken
=== 1aecd00 jmp 1aeb007 (tail call)
=== 1aeb007 entry: rdi=0x10000 rsi=0x10000 rdx=0x1 rcx=0x7fffffffc9f0 r8=0x1 r9=0x7fffffffc9f0
=== ret@1aeb2fa (in 1aeb007): rax=0x0
=== 1aec4d9 after 1aecc29: rax=0x0
=== 1aec747 xor r14d (propagator)
=== 1aec2b2 after 1aec3a3: rax=0x0
=== ret@1aec330: rax=0x0 (1aebeac ret)
=== ret@1aebd33: rax=0x0 rdi=0x101d0 rsi=0x6
=== 1aeba26 failure log: rsi=0x6
=== 1aea2cf entry: rdi=0x7fffffffca20 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 1aea2cf entry: rdi=0x7fffffffca20 rsi=0x0
=== ret@1aea2d7 (in 1aea2cf): rax=0x1 al=0x1
=== 2c70190 ABORT
#0  0x00007ffff1818190 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#1  0x00007ffff17fcca0 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#2  0x00007ffff1816c58 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#3  0x00007ffff069152c in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#4  0x00007ffff06914b4 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#5  0x00007ffff069134e in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#6  0x00007ffff1b3166f in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#7  0x00007ffff069130c in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so

Program received signal SIGABRT, Aborted.
0x00007ffff7a8fcec in __pthread_kill_implementation () from /usr/lib64/libc.so.6
```
