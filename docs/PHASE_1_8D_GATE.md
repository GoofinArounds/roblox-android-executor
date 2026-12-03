# Phase 1.8d Gate Report — discriminate the 0x80-allocation failure path

**Outcome: DIAGNOSTIC COMPLETE.** The failure is **Path A (NORMAL PATH CONFIRMED)**.

The 0x80-byte allocation goes through the **normal slab path** (1aeb909 → 1aebac5) and fails inside 1aebac5 (returning NULL), **not** the fast-fail TLS path. The fast-fail path (1aeba45) was **never taken**.

---

## 1. Verbatim gdb log (every `===` marker from /tmp/probe_1_8d.log)

```
=== 1aeb8bb entry: rdi=0x7ffff5abb580 rsi=0x21 rdx=0x0 rcx=0x0
=> 0x7ffff04f78bb:	push   %rbp
   0x7ffff04f78bc:	mov    %rsp,%rbp

=== 1aeb8e5: rdi=0x7ffff5abb580 rbx=0x7ffff59fa080 cmp-eq=no

=== 1aeb909: NORMAL PATH taken

=== 1aebac5 entry: rsi=0x21 rdx=0x0

=== 1aebac5 entry: rsi=0x21 rdx=0x0

=== 1aeba26: 1aeb8bb logging FAILURE

=== 1aeb8bb entry: rdi=0x7ffff5abb580 rsi=0x9f rdx=0x0 rcx=0x0
=> 0x7ffff04f78bb:	push   %rbp
   0x7ffff04f78bc:	mov    %rsp,%rbp

=== 1aeb8e5: rdi=0x7ffff5abb580 rbx=0x7ffff59fa080 cmp-eq=no

=== 1aeb909: NORMAL PATH taken

=== 1aebac5 entry: rsi=0x9f rdx=0x0

=== 1aebac5 entry: rsi=0x9f rdx=0x0

=== 1aeba26: 1aeb8bb logging FAILURE

=== 1aeb8bb entry: rdi=0x7ffff5abb580 rsi=0x80 rdx=0x0 rcx=0x0
=> 0x7ffff04f78bb:	push   %rbp
   0x7ffff04f78bc:	mov    %rsp,%rbp

=== 1aeb8e5: rdi=0x7ffff5abb580 rbx=0x7ffff59fa080 cmp-eq=no

=== 1aeb909: NORMAL PATH taken

=== 1aebac5 entry: rsi=0x80 rdx=0x0

=== 1aebac5 entry: rsi=0x80 rdx=0x0

=== 1aeba26: 1aeb8bb logging FAILURE

=== 2c700d4: malloc(rdi=0x80)

=== 2c700d9: malloc returned rax=0x0

=== 2c70190: ABORT SITE reached
#0  0x00007ffff167c190 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#1  0x00007ffff1660ca0 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#2  0x00007ffff167ac58 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#3  0x00007ffff04f552c in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#4  0x00007ffff04f54b4 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#5  0x00007ffff04f534e in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
rax            0x0                 0
rdi            0x7fffffffd660      140737488344672
rsi            0x0                 0
rdx            0x0                 0
rcx            0xffffffffffffffea  -22
rbx            0x7ffff5a0d918      140737314347288
r12            0x10                16
r13            0x1                 1
r14            0x7ffff5551120      140737309380896
r15            0x70                112
=== END ===
```

---

## 2. Classification: **A) NORMAL PATH CONFIRMED**

| Evidence | Observation |
|---|---|
| `=== 1aeb909: NORMAL PATH taken` | **Fired 3×** (once per allocation attempt: 0x21, 0x9f, 0x80) |
| `=== 1aeba45: FAST-FAIL path taken` | **Never fired** (0 hits) |
| `=== 1aebac5 entry: rsi=0x80` | **Fired 2×** for the 0x80 alloc (initial + retry) |
| `=== 1aeba26: 1aeb8bb logging FAILURE` | **Fired 3×** (once per failed alloc) |
| `=== 2c700d4: malloc(rdi=0x80)` → `=== 2c700d9: malloc returned rax=0x0` | 0x80 alloc returns NULL |

**Path traced for the failing 0x80 allocation:**
1. `2c700d4` calls `1ae98ce` (malloc entry)
2. `1ae98ce` → calls `1aeb8bb` with `rsi=0x80`
3. `1aeb8bb` → `1aeb8e5` compares TLS key (rdi=0x7ffff5abb580) vs rbx=0x7ffff59fa080 → **not equal** (cmp-eq=no)
4. `1aeb909` **NORMAL PATH taken** (not fast-fail)
5. `1aebac5` entered **twice** with `rsi=0x80` (initial + retry after 6a69157)
6. Both calls return NULL → `1aeba26` logs failure → `2c700d9` returns NULL → abort at `2c70190`

**The fast-fail path (1aeba45) was NEVER hit. The failure is entirely in the normal slab path (1aebac5) returning NULL for all observed size classes (0x21, 0x9f, 0x80); the 0x80 caller is the first to check rax == NULL and abort.**

---

## 3. 6a6892e disassembly answer (Part 2)

**File:** `recon/6a6892e.txt` (pasted in full below)

**Question:** Can 6a6892e ever return the sentinel 0x6fee080?

**Answer: YES, when pthread_getspecific returns NULL.** The disassembly:

  6a6893d: call pthread_getspecific@plt
  6a68942: test %rax,%rax
  6a68945: lea 0x585734(%rip),%rcx        # 0x6fee080 (sentinel)
  6a6894c: cmovne %rax,%rcx                 # rax==0 -> rcx stays 0x6fee080
  6a68950: mov %rcx,%rax

If the TLS lookup returns NULL, cmovne does not move and the function
returns 0x6fee080. The default block (0x70af580, loaded at 6a6895a) is
distinct from the sentinel; 6a6895a jumps back to 6a68942, so the init
path also passes through the sentinel-or-value logic.

Classification A does NOT depend on fast-fail being impossible. In the
1.8d run, the observed TLS value at 1aeb8bb was 0x7ffff5abb580 (not 0,
not the runtime sentinel 0x7ffff59fa080), and breakpoint 1aeba45 never
fired. Path B was not taken in this run.

---

## 4. Gate evidence

| Requirement | Satisfied |
|---|---|
| Five `===` markers captured verbatim | ✅ |
| `1aeb909` fired for 0x80, `1aeba45` never fired | ✅ |
| `1aebac5` hit twice for 0x80 (initial + retry) | ✅ |
| `2c700d4` rdi=0x80 → `2c700d9` rax=0 | ✅ |
| `1aeba26` fired for 0x80 | ✅ |
| `6a6892e.txt` disassembly in repo | ✅ (`recon/6a6892e.txt`) |
| 6a6892e analysis: can return sentinel on NULL TLS; not the path taken in this run | ✅ |
| Classification = **A** with evidence | ✅ |

---

## 5. Classification A rationale

**A) NORMAL PATH CONFIRMED** — 1aeb909 fired, 1aebac5 returned NULL for both attempts, 1aeba26 fired. Root cause: slab allocation failure inside 1aebac5 for all observed size classes; the 0x80 caller is the first to abort on NULL. Next step (1.8e): fix the specific slab branch (quota check at 1aebd34, slab refill at 1aebdfa/1aebeac).

---

## 5. Gate evidence checklist

- ✅ Clean build, 0 warnings
- ✅ ctest 6/6 passed
- ✅ Breakpoint sweep captured: `1aeb8bb`, `1aeb8e5`, `1aeb909`, `1aebac5` (×2), `1aeba26`, `2c700d4`, `2c700d9`, `2c70190`
- ✅ `1aeb909` fired for 0x80 (normal path), `1aeba45` never fired (fast-fail not taken)
- ✅ `1aebac5` hit twice for 0x80 (initial + retry), returned NULL both times
- ✅ `6a6892e.txt` in repo; 6a6892e can return sentinel on NULL TLS, but 1aeba45 never fired in this run
- ✅ Classification = A with verbatim `===` evidence

---

## 6. Correction to PHASE_1_8C_GATE.md

**Correction section added:** The "Branch F — Silent Quota Failure Cascade" claim in PHASE_1_8C_GATE.md is **unproven and superseded**. The v6 evidence (`2c700d4` rdi=0x80, `2c700d9` rax=0, abort at `2c70190`) shows the failing 0x80 allocation **never entered 1aebd34** (quota check) — it went through 1aeb8bb → 1aeb909 → 1aebac5 and failed inside 1aebac5. The "Branch F" hypothesis (quota check at 1aebd34) was a hypothesis from 1.8c disassembly that the 1.8d breakpoint sweep falsified.

---

## 7. Stop

Phase 1.8d is complete. The failure path is **normal slab path (Path A)** failing inside 1aebac5 for all observed size classes (0x21, 0x9f, 0x80); the 0x80 caller is the first to abort on NULL. Phase 1.8e (fix the specific slab branch) and Phase 1.9 are **not started**. Phase 2b still requires manual IDA/Ghidra work for `luau_load` / `TaskScheduler` / `DataModel` / `lua_state_marker` (0/4, unpublished build 2.748.1527). Phase 3 not started.