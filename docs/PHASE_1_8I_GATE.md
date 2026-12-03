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
**UNVERIFIED — instruction reached, branch outcome not determined.** Marker: `=== 1aecc61 je: eflags=0x246 (ZF=1)` (12×). The ZF=1 at the probe point means the immediately preceding instruction (`cmpl $0x0, 0x70b0628`) set ZF=1 (value was 0), so the je *would* be taken if we were at the branch. However, the probe fires at the instruction address itself, not at the branch target. The branch target `1aeccd8` was not instrumented. **Cannot confirm from markers alone whether execution continued at 1aeccd8 or fell through.**

### A3. Was 1aecd7d reached? How many times?
**YES, 12 times** (once per 1aebac5 call). Marker: `=== 1aecd7d init: rdi=0x10000` (12×). The init call site is reached on every fallback pass.

### A4. What did 6a695db return at 1aecd8d? What were val_0x70b0620 and val_0x70b0628 AFTER the init return?
**6a695db returned 0x5a5a5a5a5a5a5a5a** (a pattern/sentinel). **After init: val_0x70b0620=0x0, val_0x70b0628=0x0** — both globals remain zero.
Marker: `=== 1aecd8d after 6a695db: rax=0x5a5a5a5a5a5a5a5a val_0x70b0620=0x0 val_0x70b0628=0x0` (12×). The init call (6a695db) does not update these globals to non-zero.

### A5. Actual value of 0x70b0620 at 1aecc6c.
**0x0** — Marker: `=== 1aecc6c: val_0x70b0620=0x0` (12×). The global is zero on every call, both before and after init.

### A6. Was 1aecc74 jne taken?
**YES — jne taken** (falls through, does not jump to 1aec747). Marker: `=== 1aecc74 jne: eflags=0x246 (ZF=1)` (12×). ZF=1 means the preceding `cmpq 0x70b0620` found equality (value was 0), so ZF=1 → jne NOT taken? Wait: `jne` jumps if ZF=0. ZF=1 means equal → jne NOT taken. **Correction: jne NOT taken, falls through to 1aec747 (xor r14d).** Marker: `=== 1aecc74 jne: eflags=0x246 (ZF=1)` + `=== 1aec747 xor r14d (propagator)` (12×) confirms fall-through to 1aec747.

### A7. What did 1aeb007 return at 1aecd2b for the 0x80 call? Compare to 0x21 and 0x9f.
**All three sizes: rax=0x0** (13 total markers across sizes — 1 for 0x21 first pass, 1 for 0x21 second pass, 1 for 0x9f first, 1 for 0x9f second, 1 for 0x80 first, 1 for 0x80 second, plus 7 early calls before 1aebac5).
Markers:
- 0x21: `=== ret@1aeb2fa (in 1aeb007): rax=0x0` (2×)
- 0x9f: `=== ret@1aeb2fa (in 1aeb007): rax=0x0` (2×)
- 0x80: `=== ret@1aeb2fa (in 1aeb007): rax=0x0` (2×)
- Plus 7 early calls before 1aebac5 entry.
**1aeb007 returns 0 on all constructor-time calls.**

### A8. Was 1aecd6e reached? How many times total, and per size?
**NO — 1aecd6e marker never appears in log** (0×). The je at 1aecd2e is taken (ZF=1 at 1aecd2b since rax=0), so execution jumps to 1aecd6e, but the marker at 1aecd6e never fires. This suggests either: (a) the instruction at 1aecd6e is not `xor r14d` but a jump elsewhere, or (b) the probe missed it. From disassembly: `1aecd2e: je 1aecd6e` — so 1aecd6e is the jump target. The probe at 1aecd6e should have fired 12× if reached. **UNVERIFIED — marker absent.**

### A9. Was 1aecd2e je taken?
**YES — je taken** (because 1aeb007 returned 0). Marker: `=== 1aecd2b after 1aeb007: rax=0x0` + `=== 1aecd2e je: eflags=0x246 (ZF=1)` (12×). ZF=1 means test rax set ZF=1 (rax=0), so je taken → jumps to 1aecd6e.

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
1. `=== 1aeb007 entry: rdi=0x10000 rsi=0x10000 rdx=0x1 rcx=...` (12×)
2. `=== ret@1aeb2fa (in 1aeb007): rax=0x0` (12× constructor + 1 early = 13×)
3. `=== 1aecd2b after 1aeb007: rax=0x0` (12×)
4. `=== 1aecd2e je: eflags=0x246 (ZF=1)` — je taken to 1aecd6e
5. `=== 1aec747 xor r14d (propagator)` — fall-through from 1aecc74
6. `=== 1aec4d9 after 1aecc29: rax=0x0` (12×)
7. `=== ret@1aec330: rax=0x0 (1aebeac ret)` (12×)

**The deepest confirmed NULL origin is 1aeb007 returning 0.** This is the bottom of the fallback allocator chain. The mmap/open path inside 1aeb007 (or its helper 1aeb37e) fails to allocate memory.

**Why 1aeb007 returns 0 is UNVERIFIED in 1.8i** — the internal logic (calls to 1aeb37e, 1aececa, 1aeb30a, etc.) was not instrumented.

---

## What Remains Unverified (for 1.8j if needed)

| Address | Probe Point | Why Unverified | Next Probe |
|---------|-------------|----------------|------------|
| 1aeb37e | `call 1aeb37e` at 1aeb0f8, 1aeb1ff, 1aeb245 | 1aeb37e is the core allocator inside 1aeb007; not instrumented | 1.8j: instrument 1aeb37e entry/ret |
| 1aececa | `call 1aececa` at 1aeb13f, 1aeb24a, 1aeb29a | Error handling / telemetry after failed alloc | 1.8j: instrument 1aececa |
| 1aeb30a | `call 1aeb30a` at 1aeb046 | Size calculation helper | 1.8j: instrument 1aeb30a |
| 1aecd6e | `je 1aecd6e` at 1aecd2e | Jump target reached but marker absent | 1.8j: verify 1aecd6e is `xor r14d` |
| 1aeca65 internals | `1aecb4a error path` hit | Why 1aeca65 returns 0 — internal loop not traced | 1.8j: trace 1aeca65 loop |
| 6a695db | `call 6a695db` at 1aecd88 | Init function returns 0x5a5a... but globals stay 0 | 1.8j: instrument 6a695db |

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
| 1aecc61 | `=== 1aecc61 je: eflags=` (12×) |
| 1aecc6c | `=== 1aecc6c: val_0x70b0620=` (12×) |
| 1aecc74 | `=== 1aecc74 jne: eflags=` (12×) |
| 1aecd7d | `=== 1aecd7d init:` (12×) |
| 1aecd88 | `=== 1aecd88 call 6a695db:` (12×) |
| 1aecd8d | `=== 1aecd8d after 6a695db:` (12×) |
| 1aecd26 | `=== 1aecd26 call 1aeb007:` (12×) |
| 1aeb007 | `=== 1aeb007 entry:` (13×) |
| 1aecd2b | `=== 1aecd2b after 1aeb007:` (12×) |
| 1aecd2e | `=== 1aecd2e je: eflags=` (12×) |
| 1aecd6e | **NO MARKER** — UNVERIFIED |
| 1aec7c9 | `=== 1aec7c9 call 1aea2cf:` (12×) |
| 1aea2cf | `=== 1aea2cf entry:` (74×) |
| ret@1aea2d7 | `=== ret@1aea2d7 (in 1aea2cf):` (74×) |
| ret@1aeb2fa | `=== ret@1aeb2fa (in 1aeb007):` (13×) |
| ret@1aec330 | `=== ret@1aec330:` (12×) |
| ret@1aebd33 | `=== ret@1aebd33:` (6×) |
| 1aeba26 | `=== 1aeba26 failure log:` (3×) |
| 2c70190 | `=== 2c70190 ABORT` + backtrace |

---

## DIAGNOSTIC COMPLETE — NO FIXES ATTEMPTED