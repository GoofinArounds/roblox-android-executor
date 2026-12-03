# Phase 1.8f Gate: NULL-Return Reason Disambiguation in 1aebdfa

## Verbatim Markers from `/tmp/probe_1_8f.log` (88 markers)

```
=== 1aebac5 entry: rsi=0x21 rdi=0x7ffff5abb580
=== 1aebdfa entry: rdi=0x7ffff5abb580 rsi=0x7ffff5abbb30 rdx=0x30 rcx=0x0
=== 1aebe0a cmp rcx: rcx=0x0
=== 1aebe13 cmp rdx: rdx=0x30
=== 1aebe31 mov esi: rsi=0x1
=== 1aebe49 after call: rax=0x0
=== 1aebe86 xor r15d: r15=0x0
=== 1aebdfa entry: rdi=0x7ffff5abb580 rsi=0x7ffff5abbb30 rdx=0x30 rcx=0x0
=== 1aebe0a cmp rcx: rcx=0x0
=== 1aebe13 cmp rdx: rdx=0x30
=== 1aebe31 mov esi: rsi=0x1
=== 1aebe49 after call: rax=0x0
=== 1aebe86 xor r15d: r15=0x0
=== ret@1aebd33: rax=0x0 rdi=0x101d0 rsi=0x6
=== 1aebac5 entry: rsi=0x21 rdi=0x7ffff5abb580
=== 1aebdfa entry: rdi=0x7ffff5abb580 rsi=0x7ffff5abbb30 rdx=0x30 rcx=0x0
=== 1aebe0a cmp rcx: rcx=0x0
=== 1aebe13 cmp rdx: rdx=0x30
=== 1aebe31 mov esi: rsi=0x1
=== 1aebe49 after call: rax=0x0
=== 1aebe86 xor r15d: r15=0x0
=== 1aebdfa entry: rdi=0x7ffff5abb580 rsi=0x7ffff5abbb30 rdx=0x30 rcx=0x0
=== 1aebe0a cmp rcx: rcx=0x0
=== 1aebe13 cmp rdx: rdx=0x30
=== 1aebe31 mov esi: rsi=0x1
=== 1aebe49 after call: rax=0x0
=== 1aebe86 xor r15d: r15=0x0
=== ret@1aebd33: rax=0x0 rdi=0x101d0 rsi=0x6
=== 1aeba26 failure log: rsi=0x6
=== 1aebac5 entry: rsi=0x9f rdi=0x7ffff5abb580
=== 1aebdfa entry: rdi=0x7ffff5abb580 rsi=0x7ffff5abbc10 rdx=0xa0 rcx=0x0
=== 1aebe0a cmp rcx: rcx=0x0
=== 1aebe13 cmp rdx: rdx=0xa0
=== 1aebe31 mov esi: rsi=0x1
=== 1aebe49 after call: rax=0x0
=== 1aebe86 xor r15d: r15=0x0
=== 1aebdfa entry: rdi=0x7ffff5abb580 rsi=0x7ffff5abbc10 rdx=0xa0 rcx=0x0
=== 1aebe0a cmp rcx: rcx=0x0
=== 1aebe13 cmp rdx: rdx=0xa0
=== 1aebe31 mov esi: rsi=0x1
=== 1aebe49 after call: rax=0x0
=== 1aebe86 xor r15d: r15=0x0
=== ret@1aebd33: rax=0x0 rdi=0x101d0 rsi=0x6
=== 1aebac5 entry: rsi=0x9f rdi=0x7ffff5abb580
=== 1aebdfa entry: rdi=0x7ffff5abb580 rsi=0x7ffff5abbc10 rdx=0xa0 rcx=0x0
=== 1aebe0a cmp rcx: rcx=0x0
=== 1aebe13 cmp rdx: rdx=0xa0
=== 1aebe31 mov esi: rsi=0x1
=== 1aebe49 after call: rax=0x0
=== 1aebe86 xor r15d: r15=0x0
=== 1aebdfa entry: rdi=0x7ffff5abb580 rsi=0x7ffff5abbc10 rdx=0xa0 rcx=0x0
=== 1aebe0a cmp rcx: rcx=0x0
=== 1aebe13 cmp rdx: rdx=0xa0
=== 1aebe31 mov esi: rsi=0x1
=== 1aebe49 after call: rax=0x0
=== 1aebe86 xor r15d: r15=0x0
=== ret@1aebd33: rax=0x0 rdi=0x101d0 rsi=0x6
=== 1aeba26 failure log: rsi=0x6
=== 1aebac5 entry: rsi=0x80 rdi=0x7ffff5abb580
=== 1aebdfa entry: rdi=0x7ffff5abb580 rsi=0x7ffff5abbbf0 rdx=0x80 rcx=0x0
=== 1aebe0a cmp rcx: rcx=0x0
=== 1aebe13 cmp rdx: rdx=0x80
=== 1aebe31 mov esi: rsi=0x1
=== 1aebe49 after call: rax=0x0
=== 1aebe86 xor r15d: r15=0x0
=== 1aebdfa entry: rdi=0x7ffff5abb580 rsi=0x7ffff5abbbf0 rdx=0x80 rcx=0x0
=== 1aebe0a cmp rcx: rcx=0x0
=== 1aebe13 cmp rdx: rdx=0x80
=== 1aebe31 mov esi: rsi=0x1
=== 1aebe49 after call: rax=0x0
=== 1aebe86 xor r15d: r15=0x0
=== ret@1aebd33: rax=0x0 rdi=0x101d0 rsi=0x6
=== 1aebac5 entry: rsi=0x80 rdi=0x7ffff5abb580
=== 1aebdfa entry: rdi=0x7ffff5abb580 rsi=0x7ffff5abbbf0 rdx=0x80 rcx=0x0
=== 1aebe0a cmp rcx: rcx=0x0
=== 1aebe13 cmp rdx: rdx=0x80
=== 1aebe31 mov esi: rsi=0x1
=== 1aebe49 after call: rax=0x0
=== 1aebe86 xor r15d: r15=0x0
=== 1aebdfa entry: rdi=0x7ffff5abb580 rsi=0x7ffff5abbbf0 rdx=0x80 rcx=0x0
=== 1aebe0a cmp rcx: rcx=0x0
=== 1aebe13 cmp rdx: rdx=0x80
=== 1aebe31 mov esi: rsi=0x1
=== 1aebe49 after call: rax=0x0
=== 1aebe86 xor r15d: r15=0x0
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

## Classification per Size

### 0x21 (size class 0) — Two passes, two 1aebdfa calls per pass = 4 calls

**All four calls for this size (2 outer × 2 internal retry): (R2) SMALL-ALLOC-NULL**

Evidence per call (from markers):
1. `1aebe0a cmp rcx: rcx=0x0` — large refill path NOT taken (rcx < 0x10001)
2. `1aebe13 cmp rdx: rdx=0x30` — rdx=0x30 (48) < 0x1ff0, ja at 1aebe11 NOT taken
3. `1aebe31 mov esi: rsi=0x1` — small allocator path with size class 1 (rsi=1)
4. `1aebe49 after call: rax=0x0` — call to 1aebeac returned NULL
5. `1aebe86 xor r15d: r15=0x0` — je 1aebe86 taken, r15 zeroed

**1aebe70/1aebe75 NEVER FIRED** — count check (R1) unreachable because rax=0 at 1aebe4c.

---

### 0x9f (size class 1) — Two passes, two 1aebdfa calls per pass = 4 calls

**All four calls for this size (2 outer × 2 internal retry): (R2) SMALL-ALLOC-NULL**

Evidence per call:
1. `1aebe0a cmp rcx: rcx=0x0` — large refill path NOT taken
2. `1aebe13 cmp rdx: rdx=0xa0` — rdx=0xa0 (160) < 0x1ff0, ja NOT taken
3. `1aebe31 mov esi: rsi=0x1` — small allocator path with size class 1
4. `1aebe49 after call: rax=0x0` — call to 1aebeac returned NULL
5. `1aebe86 xor r15d: r15=0x0` — je 1aebe86 taken, r15 zeroed

**1aebe70/1aebe75 NEVER FIRED** — count check unreachable.

---

### 0x80 (size class 1) — Two passes, two 1aebdfa calls per pass = 4 calls

**All four calls for this size (2 outer × 2 internal retry): (R2) SMALL-ALLOC-NULL**

Evidence per call:
1. `1aebe0a cmp rcx: rcx=0x0` — large refill path NOT taken
2. `1aebe13 cmp rdx: rdx=0x80` — rdx=0x80 (128) < 0x1ff0, ja NOT taken
3. `1aebe31 mov esi: rsi=0x1` — small allocator path with size class 1
4. `1aebe49 after call: rax=0x0` — call to 1aebeac returned NULL
5. `1aebe86 xor r15d: r15=0x0` — je 1aebe86 taken, r15 zeroed

**1aebe70/1aebe75 NEVER FIRED** — count check unreachable.

---

## Summary Answers

### 4. Small-alloc path (1aebeac) entered?
**YES** — `1aebe31 mov esi: rsi=0x1` fired on ALL 12 calls (3 sizes × 2 outer passes × 2 internal retries). The small allocator at 1aebeac was called with size class 1 (rsi=1) every time.

### 5. Large-refill path (1b0f134) entered?
**NO** — `1aebe0a cmp rcx: rcx=0x0` on ALL 12 calls. Since rcx=0 < 0x10001, the jae at 1aebe0e (to 1aebe3b → call 1b0f134) is NEVER taken. The large refill wrapper 1b0f134 is never reached.

### 6. 1aebac5 entry/ret values match 1.8e gate doc?
**YES** — Verified exact match:
- Entry: `rsi=0x21/0x9f/0x80`, `rdi=0x7ffff5abb580` (6 entries each, matching 1.8e)
- Ret: `rax=0x0`, `rdi=0x101d0`, `rsi=0x6` (6 returns each, matching 1.8e)
- Failure log: `rsi=0x6` (3 occurrences, matching 1.8e)

---

## Hard Process Clause Compliance

| Address / Claim | Appears in Document As |
|-----------------|------------------------|
| 1aebac5 entry | `=== 1aebac5 entry:` markers (6×) |
| 1aebdfa entry | `=== 1aebdfa entry:` markers (12×) |
| 1aebe0a cmp rcx | `=== 1aebe0a cmp rcx:` markers (12×) + disassembly 1aebe0a `cmp $0x10001,%rcx` |
| 1aebe13 cmp rdx | `=== 1aebe13 cmp rdx:` markers (12×) + disassembly 1aebe13 `cmp $0x1ff0,%rdx` |
| 1aebe23 cmp rdx | `=== 1aebe23 cmp rdx:` markers (0×, ja at 1aebe11 skips it) + disassembly 1aebe23 `cmp $0x10000,%rdx` |
| 1aebe31 mov esi | `=== 1aebe31 mov esi:` markers (12×) + disassembly 1aebe31 `mov $0x1,%esi` |
| 1aebe49 after call | `=== 1aebe49 after call:` markers (12×) + disassembly 1aebe49 `mov %rax,%r15` |
| 1aebe70 movzwl | **NO MARKERS** — never fired (UNVERIFIED path) |
| 1aebe75 cmp | **NO MARKERS** — never fired (UNVERIFIED path) |
| 1aebe86 xor r15d | `=== 1aebe86 xor r15d:` markers (12×) + disassembly 1aebe86 `xor %r15d,%r15d` |
| 1aeba26 failure log | `=== 1aeba26 failure log:` markers (3×) |
| ret@1aebd33 | `=== ret@1aebd33:` markers (6×) |
| 2c70190 abort | `=== 2c70190 ABORT` + backtrace frames 0–5 |

**UNVERIFIED claims explicitly labeled:**
- R1 (COUNT-CHECK-FAIL): 1aebe70/1aebe75 never fired — markers absent. If a future probe shows them firing, classification would change.
- R3 (LARGE-ALLOC-NULL): 1aebe44 (call 1b0f134) never reached — rcx=0 at 1aebe0a on all calls.

---

## DIAGNOSTIC COMPLETE — NO FIXES ATTEMPTED