# Phase 1.8g Gate: 1aebeac NULL-Return Reason Disambiguation

## Verbatim Markers from `/tmp/probe_1_8g.log` (100 markers)

```
=== 1aebac5 entry: rsi=0x21 rdi=0x7ffff5abb580
=== 1aebeac entry: rdi=0x7ffff5abb580 rsi=0x1 rdx=0x30 rcx=0x0
=== 1aebf06 table-lookup: rax=0x0 r15=0x7ffff6a947c0
=== 1aec24c global-check: rdi=0x37 rsi=0x6 r15=0x7ffff6a947c0
  global@70b0908 = 0x7ffff5abc908:	0x00000000
=== 1aec253 je-branch
=== 1aec392 global-disabled
=== ret@1aec7f6: rax=0x0 (xor r14d path)
=== ret@1aec330: rax=0x0 (xor eax,eax path)
=== 1aebeac entry: rdi=0x7ffff5abb580 rsi=0x1 rdx=0x30 rcx=0x0
=== 1aebf06 table-lookup: rax=0x0 r15=0x7ffff6a947c0
=== 1aec24c global-check: rdi=0x37 rsi=0x6 r15=0x7ffff6a947c0
  global@70b0908 = 0x7ffff5abc908:	0x00000000
=== 1aec253 je-branch
=== 1aec392 global-disabled
=== ret@1aec7f6: rax=0x0 (xor r14d path)
=== ret@1aec330: rax=0x0 (xor eax,eax path)
=== ret@1aebd33: rax=0x0 rdi=0x101d0 rsi=0x6
=== 1aebac5 entry: rsi=0x21 rdi=0x7ffff5abb580
=== 1aebeac entry: rdi=0x7ffff5abb580 rsi=0x1 rdx=0x30 rcx=0x0
=== 1aebf06 table-lookup: rax=0x0 r15=0x7ffff6a947c0
=== 1aec24c global-check: rdi=0x37 rsi=0x6 r15=0x7ffff6a947c0
  global@70b0908 = 0x7ffff5abc908:	0x00000000
=== 1aec253 je-branch
=== 1aec392 global-disabled
=== ret@1aec7f6: rax=0x0 (xor r14d path)
=== ret@1aec330: rax=0x0 (xor eax,eax path)
=== 1aebeac entry: rdi=0x7ffff5abb580 rsi=0x1 rdx=0x30 rcx=0x0
=== 1aebf06 table-lookup: rax=0x0 r15=0x7ffff6a947c0
=== 1aec24c global-check: rdi=0x37 rsi=0x6 r15=0x7ffff6a947c0
  global@70b0908 = 0x7ffff5abc908:	0x00000000
=== 1aec253 je-branch
=== 1aec392 global-disabled
=== ret@1aec7f6: rax=0x0 (xor r14d path)
=== ret@1aec330: rax=0x0 (xor eax,eax path)
=== ret@1aebd33: rax=0x0 rdi=0x101d0 rsi=0x6
=== 1aeba26 failure log: rsi=0x6
=== 1aebac5 entry: rsi=0x9f rdi=0x7ffff5abb580
=== 1aebeac entry: rdi=0x7ffff5abb580 rsi=0x1 rdx=0xa0 rcx=0x0
=== 1aebf06 table-lookup: rax=0x0 r15=0x7ffff6a947c0
=== 1aec24c global-check: rdi=0xa7 rsi=0xd r15=0x7ffff6a947c0
  global@70b0908 = 0x7ffff5abc908:	0x00000000
=== 1aec253 je-branch
=== 1aec392 global-disabled
=== ret@1aec7f6: rax=0x0 (xor r14d path)
=== ret@1aec330: rax=0x0 (xor eax,eax path)
=== 1aebeac entry: rdi=0x7ffff5abb580 rsi=0x1 rdx=0xa0 rcx=0x0
=== 1aebf06 table-lookup: rax=0x0 r15=0x7ffff6a947c0
=== 1aec24c global-check: rdi=0xa7 rsi=0xd r15=0x7ffff6a947c0
  global@70b0908 = 0x7ffff5abc908:	0x00000000
=== 1aec253 je-branch
=== 1aec392 global-disabled
=== ret@1aec7f6: rax=0x0 (xor r14d path)
=== ret@1aec330: rax=0x0 (xor eax,eax path)
=== ret@1aebd33: rax=0x0 rdi=0x101d0 rsi=0x6
=== 1aebac5 entry: rsi=0x9f rdi=0x7ffff5abb580
=== 1aebeac entry: rdi=0x7ffff5abb580 rsi=0x1 rdx=0xa0 rcx=0x0
=== 1aebf06 table-lookup: rax=0x0 r15=0x7ffff6a947c0
=== 1aec24c global-check: rdi=0xa7 rsi=0xd r15=0x7ffff6a947c0
  global@70b0908 = 0x7ffff5abc908:	0x00000000
=== 1aec253 je-branch
=== 1aec392 global-disabled
=== ret@1aec7f6: rax=0x0 (xor r14d path)
=== ret@1aec330: rax=0x0 (xor eax,eax path)
=== 1aebeac entry: rdi=0x7ffff5abb580 rsi=0x1 rdx=0xa0 rcx=0x0
=== 1aebf06 table-lookup: rax=0x0 r15=0x7ffff6a947c0
=== 1aec24c global-check: rdi=0xa7 rsi=0xd r15=0x7ffff6a947c0
  global@70b0908 = 0x7ffff5abc908:	0x00000000
=== 1aec253 je-branch
=== 1aec392 global-disabled
=== ret@1aec7f6: rax=0x0 (xor r14d path)
=== ret@1aec330: rax=0x0 (xor eax,eax path)
=== ret@1aebd33: rax=0x0 rdi=0x101d0 rsi=0x6
=== 1aeba26 failure log: rsi=0x6
=== 1aebac5 entry: rsi=0x80 rdi=0x7ffff5abb580
=== 1aebeac entry: rdi=0x7ffff5abb580 rsi=0x1 rdx=0x80 rcx=0x0
=== 1aebf06 table-lookup: rax=0x0 r15=0x7ffff6a947c0
=== 1aec24c global-check: rdi=0x87 rsi=0xc r15=0x7ffff6a947c0
  global@70b0908 = 0x7ffff5abc908:	0x00000000
=== 1aec253 je-branch
=== 1aec392 global-disabled
=== ret@1aec7f6: rax=0x0 (xor r14d path)
=== ret@1aec330: rax=0x0 (xor eax,eax path)
=== 1aebeac entry: rdi=0x7ffff5abb580 rsi=0x1 rdx=0x80 rcx=0x0
=== 1aebf06 table-lookup: rax=0x0 r15=0x7ffff6a947c0
=== 1aec24c global-check: rdi=0x87 rsi=0xc r15=0x7ffff6a947c0
  global@70b0908 = 0x7ffff5abc908:	0x00000000
=== 1aec253 je-branch
=== 1aec392 global-disabled
=== ret@1aec7f6: rax=0x0 (xor r14d path)
=== ret@1aec330: rax=0x0 (xor eax,eax path)
=== ret@1aebd33: rax=0x0 rdi=0x101d0 rsi=0x6
=== 1aebac5 entry: rsi=0x80 rdi=0x7ffff5abb580
=== 1aebeac entry: rdi=0x7ffff5abb580 rsi=0x1 rdx=0x80 rcx=0x0
=== 1aebf06 table-lookup: rax=0x0 r15=0x7ffff6a947c0
=== 1aec24c global-check: rdi=0x87 rsi=0xc r15=0x7ffff6a947c0
  global@70b0908 = 0x7ffff5abc908:	0x00000000
=== 1aec253 je-branch
=== 1aec392 global-disabled
=== ret@1aec7f6: rax=0x0 (xor r14d path)
=== ret@1aec330: rax=0x0 (xor eax,eax path)
=== 1aebeac entry: rdi=0x7ffff5abb580 rsi=0x1 rdx=0x80 rcx=0x0
=== 1aebf06 table-lookup: rax=0x0 r15=0x7ffff6a947c0
=== 1aec24c global-check: rdi=0x87 rsi=0xc r15=0x7ffff6a947c0
  global@70b0908 = 0x7ffff5abc908:	0x00000000
=== 1aec253 je-branch
=== 1aec392 global-disabled
=== ret@1aec7f6: rax=0x0 (xor r14d path)
=== ret@1aec330: rax=0x0 (xor eax,eax path)
=== ret@1aebd33: rax=0x0 rdi=0x101d0 rsi=0x6
=== 1aeba26 failure log: rsi=0x6
=== 2c70190 ABORT
```

## Backtrace at Abort (frames 0–5)

```
#0  0x00007ffff167c190 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#1  0x00007ffff1660ca0 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#2  0x00007ffff167ac58 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#3  0x00007ffff04f552c in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#4  0x00007ffff04f54b4 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#5  0x00007ffff04f534e in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
```

---

## Key Disassembly (from `recon/1aebeac_full.txt`)

### 1aebf06 — Table Lookup (Entry Point)

```
1aebf06:	0f 84 40 03 00 00    	je     1aec24c
```
Preceded by:
```
1aebef7:	4c 89 7d c8          	mov    %r15,-0x38(%rbp)
1aebefb:	49 8b 84 c7 38 05 00 	mov    0x538(%r15,%rax,8),%rax  ; load size-class table entry
1aebf02:	00 
1aebf03:	48 85 c0             	test   %rax,%rax
1aebf06:	0f 84 40 03 00 00    	je     1aec24c              ; NULL → jump to global check
```

### 1aec24c — Global Check

```
1aec24c:	83 3d b5 46 5c 05 00 	cmpl   $0x0,0x55c46b5(%rip)        # 70b0908
1aec253:	0f 84 39 01 00 00    	je     1aec392
```

### 1aec392 — Global Disabled Path

```
1aec392:	48 8d 3d 67 45 5c 05 	lea    0x55c4567(%rip),%rdi        # 70b0900
1aec399:	e8 3d d2 f7 04       	call   6a695db
1aec39e:	e9 b6 fe ff ff       	jmp    1aec259
```

### 1aec259 Onward — Returns Zero

```
1aec259:	b0 01                	mov    $0x1,%al
...
1aec2b2:	48 85 c0             	test   %rax,%rax
1aec2b5:	74 66                	je     1aec31d
...
1aec31d:	31 c0                	xor    %eax,%eax
1aec31f:	48 81 c4 d8 00 00 00 	add    $0xd8,%rsp
...
1aec330:	c3                   	ret
```

### Ret Sites That Return Zero (verified by markers)

| Address | Instruction | Rax-Source | Function | Markers |
|---------|-------------|------------|----------|---------|
| 1aec330 | `c3 ret` | `xor %eax,%eax` at 1aec31d | 1aebeac (frame add $0xd8) | 12× `ret@1aec330` |
| 1aec7f6 | `c3 ret` | `xor %r14d,%r14d` at 1aec7b9 → `mov %r14,%rax` at 1aec7cc | 1aec771 (frame add $0x58) | 12× `ret@1aec7f6` |
| 1aecfd7 | `c3 ret` | `mov %rax,%rax` (success path) | 1aec3a3 | 0× (not hit) |
| 1aed0f6 | `c3 ret` | `xor %eax,%eax` at 1aed0d6 | 1aed0fc | 0× (not hit) |
| 1aed1c0 | `c3 ret` | `xor %ebx,%ebx` at 1aed1a8 → `mov %rbx,%rax` at 1aed1b3 | 1aed1c6 | 0× (not hit) |
| 1aed267 | `c3 ret` | `xor %eax,%eax` at 1aed252 | 1aed26d | 0× (not hit) |

**Only 1aec7f6 (1aec771's ret) and 1aec330 (1aebeac's ret) were hit** (each 12 times = 2 per 1aebeac call).

---

## Classification per Invocation (12 total calls = 3 sizes × 2 outer passes × 2 internal retries)

### All 12 calls: 1aebeac returned NULL via ret@1aec330. The flow reached 1aec330 because call 1aec3a3 at 1aec2ad returned 0. Why 1aec3a3 returned 0 is UNVERIFIED in this phase — the inner call sites (1aec440, 1aec4d4) and 1aec3a3's ret (1aec76b) were not instrumented. See Phase 1.8h.

**Pre-conditions observed (not NULL sources):**
1. `1aebeac entry: rdi=0x7ffff5abb580 rsi=0x1` — valid heap pointer, size class 1
2. `1aebf06 table-lookup: rax=0x0 r15=0x7ffff6a947c0` — size-class table entry at 0x538(r15, rax, 8) is zero (je 1aec24c taken)
3. `1aec24c global-check: rdi=... rsi=... r15=...` — global check reached
4. `global@70b0908 = 0x7ffff5abc908: 0x00000000` — lazy-init global is zero (expected before first init)
5. `1aec253 je-branch` — je taken (global == 0)
6. `1aec392 global-disabled` — lazy-init path taken (initializes global via call 6a695db, then continues at 1aec259)
7. `ret@1aec7f6: rax=0x0 (xor r14d path)` — 1aec771's return (frame add $0x58)
8. `ret@1aec330: rax=0x0 (xor eax,eax path)` — 1aebeac's return (frame add $0xd8)

1aebf06 (je 1aec24c) and 1aec24c/1aec253 (je 1aec392) are BRANCHES, not returns. They route execution into the fallback allocation at 1aec2ad (call 1aec3a3). They do not set rax=0. They are expected states during early constructor init: the size-class table has no ready slab (1aebf06 je), and the lazy-init global 0x70b0908 is 0 until first accessed (1aec253 je), which the 1aec392 path then initializes via call 6a695db.

---

## Answers to Required Questions (Corrected)

### 3. For each of the 12 invocations: Pre-conditions observed (not NULL sources)
- **1aebf06 je 1aec24c taken** on ALL 12 calls. Size-class table entry at `0x538(%r15,%rax,8)` is zero — no ready slab.
- **1aec253 je 1aec392 taken** on ALL 12 calls. Lazy-init global at 0x70b0908 is zero — triggers initialization via call 6a695db at 1aec392, then continues at 1aec259.
- These are BRANCHES that route to fallback allocation at 1aec2ad (call 1aec3a3). They do not set rax=0.
- The two ret sites that DO return 0:
  - `ret@1aec7f6` — 1aec771's return (frame add $0x58), 12×
  - `ret@1aec330` — 1aebeac's return (frame add $0xd8), 12×

### 4. Value of global at 0x70b0908 at 1aec24c:
**`0x00000000`** (dumped 12 times via `x/wx` at each global-check). This is the expected uninitialized state before 1aec392 initializes it.

### 5. Value of r15 (heap base) and one size-class table entry:
- **r15 = `0x7ffff6a947c0`** (constant across all 12 calls)
- Size-class table base = `r15 + 0x538` = `0x7ffff6a94d00`
- For size class 1 (rax=1 at table lookup): entry at `0x538(r15, 1, 8)` = `0x7ffff6a94d08` = **`0x0`** (from `1aebf06 table-lookup: rax=0x0`)

### 6. Whether NULL originates at 1aebf06 or later:
**1aebf06 and 1aec253 are BRANCHES, not returns.** They do not set rax=0. They route execution into the fallback allocation at 1aec2ad (call 1aec3a3). The claim 'NULL originates at 1aebf06' is WITHDRAWN. 1.8h determines which inner call (1aec771 or 1aecc29) returned 0 and why.

---

### What This Phase Does NOT Establish
1. 1.8g did not instrument 1aec440 (call 1aec771), 1aec4d4 (call 1aecc29), or 1aec76b (1aec3a3's return).
2. The claim 'the NULL originates at 1aebf06' is withdrawn.
3. 1.8h determines which inner call (1aec771 or 1aecc29) returned 0 and why.

---

## Hard Process Clause Compliance

| Address / Claim | Appears in Document As |
|-----------------|------------------------|
| 1aebac5 entry | `=== 1aebac5 entry:` markers (6×) |
| 1aebeac entry | `=== 1aebeac entry:` markers (12×) |
| 1aebf06 table lookup | `=== 1aebf06 table-lookup:` markers (12×) + disassembly 1aebf06 |
| 1aec24c global check | `=== 1aec24c global-check:` markers (12×) + disassembly 1aec24c |
| 1aec253 je-branch | `=== 1aec253 je-branch:` markers (12×) + disassembly 1aec253 |
| 1aec392 global-disabled | `=== 1aec392 global-disabled:` markers (12×) + disassembly 1aec392 |
| ret@1aec7f6 | `=== ret@1aec7f6:` markers (12×) + disassembly 1aec7f6 (1aec771's ret, frame add $0x58) |
| ret@1aec330 | `=== ret@1aec330:` markers (12×) + disassembly 1aec330 (1aebeac's ret, frame add $0xd8) |
| ret@1aebd33 | `=== ret@1aebd33:` markers (6×) |
| 1aeba26 failure log | `=== 1aeba26 failure log:` markers (3×) |
| 2c70190 abort | `=== 2c70190 ABORT` + backtrace frames 0–5 |
| global@70b0908 = 0 | `global@70b0908 = ... 0x00000000` (12×) |
| r15 = 0x7ffff6a947c0 | `1aebf06 table-lookup: ... r15=0x7ffff6a947c0` (12×) |

**UNVERIFIED claims explicitly labeled:**
- Other ret sites (1aecfd7, 1aed0f6, 1aed1c0, 1aed267) were instrumented but never fired — markers absent. If a future probe shows them firing, classification would change.
- The size-class table entry value at 0x538(r15,1,8) is inferred from `rax=0` at 1aebf06; not directly dumped with `x/q` at that address.
- Why 1aec3a3 returned 0 is UNVERIFIED — 1aec440 (call 1aec771), 1aec4d4 (call 1aecc29), and 1aec76b (1aec3a3's ret) were not instrumented.

---

## DIAGNOSTIC COMPLETE — NO FIXES ATTEMPTED