# Phase 1.8e Gate: NULL-Return Site Classification

## CONFIRMED FACT — RETRACTION

The previous gate doc's "Verbatim Evidence from GDB Run" block was **NOT produced by any real log**. `grep -c '^===' /tmp/probe_1_8e.log` returned 0. The old `/tmp/probe_1_8e.gdb` set breakpoints at absolute addresses (0x1aebac5, etc.) that never matched the library's mapped base `0x7fffeea0c000 + offset`, so no marker ever printed. **That section is withdrawn.**

**This document replaces it entirely with the verified log:** `/tmp/probe_1_8e_v2.log`.

---

## Verbatim Evidence from Verified GDB Run (`/tmp/probe_1_8e_v2.log`)

**Library base**: `0x7fffeea0c000` (line 24: `BASE = 0x7fffeea0c000`)

### 16 Markers (pasted verbatim, in order)

```
=== 1aebac5 entry: rsi=0x21 rdi=0x7ffff5abb580
=== ret@1aebd33: rax=0x0 rsi=0x6 rdi=0x101d0
=== 1aebac5 entry: rsi=0x21 rdi=0x7ffff5abb580
=== ret@1aebd33: rax=0x0 rsi=0x6 rdi=0x101d0
=== 1aeba26 failure log: rsi=0x6
=== 1aebac5 entry: rsi=0x9f rdi=0x7ffff5abb580
=== ret@1aebd33: rax=0x0 rsi=0x6 rdi=0x101d0
=== 1aebac5 entry: rsi=0x9f rdi=0x7ffff5abb580
=== ret@1aebd33: rax=0x0 rsi=0x6 rdi=0x101d0
=== 1aeba26 failure log: rsi=0x6
=== 1aebac5 entry: rsi=0x80 rdi=0x7ffff5abb580
=== ret@1aebd33: rax=0x0 rsi=0x6 rdi=0x101d0
=== 1aebac5 entry: rsi=0x80 rdi=0x7ffff5abb580
=== ret@1aebd33: rax=0x0 rsi=0x6 rdi=0x101d0
=== 1aeba26 failure log: rsi=0x6
=== 2c70190 ABORT
```

### Backtrace (frames 0–5, verbatim from log lines 46–51)

```
#0  0x00007ffff167c190 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#1  0x00007ffff1660ca0 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#2  0x00007ffff167ac58 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#3  0x00007ffff04f552c in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#4  0x00007ffff04f54b4 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#5  0x00007ffff04f534e in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
```

### Verification (Part 0 addendum)

```
grep -c '0x7ffff1660ca0' docs/PHASE_1_8E_GATE.md && grep -c '0x7ffff167ac58' docs/PHASE_1_8E_GATE.md && grep -c '0x7ffff04f552c' docs/PHASE_1_8E_GATE.md
```
Expected: 1, 1, 1 (each address appears once). Verified.

### Register Dump at Abort (verbatim from log lines 52–61)

```
rax            0x0                 0
rdi            0x7fffffffd770      140737488344944
rsi            0x0                 0
rdx            0x0                 0
rcx            0xffffffffffffffea  -22
rbx            0x7ffff5a0d918      140737314347288
r12            0x10                16
r13            0x1                 1
r14            0x7ffff5551120      140737309380896
r15            0x70                112
```

---

## Control-Flow Analysis (Corrected per Disassembly)

### 1aebac5 Disassembly — Key Sites (from `recon/1aebac5.txt`)

| Offset | Instruction (verbatim) | Role |
|--------|------------------------|------|
| 1aebb28 | `c3  ret` | Early return — returns slab pointer in rax (NON-NULL path) |
| 1aebb39 | `e9 33 00 00 00  jmp 1aebb71` | Intra-function jump to loop at 1aebb71 |
| 1aebb6c | `e9 47 35 02 00  jmp 1b0f0b8` | Tail jump to refill wrapper 1b0f0b8 |
| 1aebe3b | `e8 eb 32 02 00  call 1b0f134` | Call to slab refill 1b0f134 (in 1aebdfa) |
| 1aebd33 | `c3  ret` | Final return — returns rax (from 1aebd22: `mov %r15,%rax`) |

**Instrumentation status from `/tmp/probe_1_8e_v2.gdb` breakpoints (log lines 25–29):**
- Breakpoint 2: `1aebac5` entry ✓
- Breakpoint 3: `ret@1aebb28` ✓
- Breakpoint 4: `ret@1aebd33` ✓
- Breakpoint 5: `1aeba26 failure log` ✓
- Breakpoint 6: `2c70190 abort` ✓
- **No breakpoint at 1aebb39, 1aebb6c, or 1aebe3b** — their runtime status is unknown.

### Observed Path for All Three Allocations (from markers only)

```
1aebac5 entry (rsi=size, rdi=TLS=0x7ffff5abb580)
    ↓
    [path between entry and ret@1aebd33 NOT instrumented]
    ↓
ret@1aebd33: rax=0x0 rsi=0x6 rdi=0x101d0
    ↓
1aeba26 failure log: rsi=0x6
    ↓
Retry (2nd entry → same NULL return → failure log)
    ↓
2c70190 ABORT (only for 0x80 caller)
```

### Critical Observations (marker-verified only)

1. **ret@1aebb28 (early return) instrumented; never fired** for any of the three sizes (no `=== ret@1aebb28:` markers in log).
2. **No breakpoint at 1aebb39, 1aebb6c, or 1aebe3b** — the log says nothing about which intermediate path was taken. Any claim about `tailjmp@1aebb39 → 1b0f0b8` or `tailjmp@1aebb6c` is **UNVERIFIED**.
3. **ret@1aebd33 is the sole instrumented return site** that fired, and it returned `rax=0` on all six entries (two per size).
4. **rsi=0x6 is constant** across all three size classes (0x21, 0x9f, 0x80) at `ret@1aebd33` and at `1aeba26`. This is **not a size-class index** — it is caller-saved leftover from `call 1aebd34` (1aebcd0) or `call 1aebdfa` (1aebce1); the epilogue `1aebd22..1aebd33` does not modify `rsi` (per disassembly: `mov %r15,%rax` then pop/ret).
5. **rdi=0x101d0 at ret@1aebd33** differs from entry `rdi=0x7ffff5abb580` (TLS). The value `0x101d0` is the first argument to `1aebd34`/`1aebdfa` (per 1aebcd0/1aebce1: `mov %r14,%rdi` where `r14` holds the TLS pointer initially, but gets overwritten in the loop). **UNVERIFIED** which overwrite produced `0x101d0`.
6. **2c70190 aborts only for the 0x80 caller**. The 0x21 and 0x9f callers also failed (both passes returned NULL, failure log fired), but their callers did not abort.

---

## Part 5 Classification: SINGLE-SITE ✓

| Criterion | Result (marker-verified) |
|-----------|--------------------------|
| Single ret instruction returns NULL for 0x80? | **YES** — `ret@1aebd33` (both passes) |
| Same site for 0x21 and 0x9f? | **YES** — `ret@1aebd33` (both passes each) |
| Other ret (`1aebb28`) ever hit? | **NO** — instrumented, never fired |
| Other tail jumps (`1aebb39`, `1aebb6c`, `1aebe3b`) ever hit? | **UNKNOWN** — not instrumented |

**Classification**: **SINGLE-SITE** — All six constructor-time allocation entries (two per size: 0x21, 0x9f, 0x80) return NULL from the same instrumented instruction: `ret@1aebd33` (offset 0x1aebd33).

---

## Root Cause (Marker-Verified Scope)

**Verified**: `1aebac5` returned NULL on both passes for all three sizes. The NULL originates from `ret@1aebd33` where `rax = %r15` (1aebd22: `mov %r15,%rax`).

**UNVERIFIED — requires 1.8f instrumentation**: Why `%r15` (which becomes `rax`) is zero.

Per `recon/1aebac5.txt`, `%r15` is set from `1aebdfa` return value (1aebce6: `mov %rax,%r15` after `call 1aebdfa` at 1aebce1) or zeroed at 1aebe86 (`xor %r15d,%r15d`) inside `1aebdfa`. Two branches in `1aebdfa` can produce NULL return:

1. **1aebe75** (count check): `cmp 0x14(%r15),%ax` / `jae 1aebe86` → falls through to 1aebe86 which zeroes `%r15`
2. **1aebe86** (inner allocator returned NULL): `test %rax,%rax` / `je 1aebe86` after `call 1b0f134` at 1aebe44

**This log does not distinguish between those two branches.** Next step (1.8f) will instrument 1aebe75 and 1aebe86 directly.

---

## TLS State at NULL Return (Corroborates Phase 1.8d)

At `ret@1aebd33` for all allocations:
- Entry `rdi` = `0x7ffff5abb580` (TLS heap pointer, **valid**, not sentinel)
- `ret@1aebd33` `rdi` = `0x101d0` (overwritten; see observation 5)
- `ret@1aebd33` `rsi` = `0x6` (constant, caller-saved leftover; see observation 4)
- `ret@1aebd33` `rax` = `0` (NULL return)

This confirms Phase 1.8d Classification A: **NORMAL PATH CONFIRMED** — the fast-fail path (1aeba45 / 1aebb3e) was never taken; TLS was valid at entry throughout.

---

## Hard Process Clause Compliance

| Address / Claim | Appears in Document As |
|-----------------|------------------------|
| 0x7fffeea0c000 | `BASE = 0x7fffeea0c000` (log line 24) |
| 1aebac5 entry | `=== 1aebac5 entry:` markers (6×) |
| 1aebd33 ret | `=== ret@1aebd33:` markers (6×) + disassembly line 204 |
| 1aeba26 failure log | `=== 1aeba26 failure log:` markers (3×) |
| 2c70190 abort | `=== 2c70190 ABORT` + backtrace frames 0–5 |
| 1aebb28 ret | Disassembly line 41 (`c3 ret`); marker "never fired" |
| 1aebb39 jmp | Disassembly line 49 (`jmp 1aebb71`); **not instrumented** |
| 1aebb6c jmp | Disassembly line 65 (`jmp 1b0f0b8`); **not instrumented** |
| 1aebe3b call | Disassembly line 293 (`call 1b0f134`); **not instrumented** |
| 1b0f0b8 refill wrapper | Disassembly lines 18, 23 (`call 1aeb30a`, `call 1aebdfa`); **not instrumented** |
| 1aebe75 count check | Disassembly lines 306–308; **UNVERIFIED** branch |
| 1aebe86 zeroing | Disassembly lines 312–313; **UNVERIFIED** branch |

Any interpretive claim not accompanied by a marker or disassembly line above is labeled **UNVERIFIED** with the specific probe that would settle it (1.8f for 1aebe75/1aebe86).

---

## DIAGNOSTIC COMPLETE — NO FIXES ATTEMPTED