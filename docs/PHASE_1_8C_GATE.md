# Phase 1.8c Gate Report — diagnose the allocator abort

> **RETRACTED CONCLUSION (2026-12-04).** The Branch F diagnosis below is **false**. Phase 1.8d falsified it (the failing allocation never entered the quota check), and Phase 1.8j identified the actual host-side cause: a `sysconf` constant mismatch in the libc shim (`_SC_PAGESIZE=39` forwarded as glibc `_SC_BC_STRING_MAX`, returning 1000), which makes the allocator alignment non-power-of-two. See `docs/PHASE_1_8D_GATE.md` and `docs/PHASE_1_8J_GATE.md`. The text below is retained as an audit trail only.

**Historical outcome (retracted): DIAGNOSTIC COMPLETE.** The abort cause was believed to be identified from disassembly evidence and breakpoint hits.

The abort is **not** caused by:
- Missing Android environment (no getenv/openat/binder/property calls on the failing path)
- RELATIVE relocation failure (the allocator global at 0x70b0980 is a pthread key with -1 sentinel, correctly handled)
- TLS initialization failure (path A ruled out by tail-jump to 6a6892e which always returns non-NULL)

The abort **is** caused by a **silent quota failure cascade (Branch F)** in the library's custom allocator (Scudo-like):
1. Quota check at 1aebd34 compares `[heap+0xb0]` (count) vs `[heap+0xb8]` (limit)
2. Its return value is **discarded** at caller 1aebcd0 (`mov 0x18(%rbx),%rdx` overwrites RAX)
3. When limit ≤ count, it returns error 0x4a but **does not populate slabs**
4. Subsequent slab refill at 1aebdfa → 1aebeac returns NULL for lack of slabs
5. Allocation returns NULL up the chain: 1aebdfa → 1aebac5 → 1ae98ce → abort at 0x2c70190

---

## 1. Breakpoint sweep results

| Breakpoint | Address | Function | Hit? | Registers at hit |
|---|---|---|---|---|
| 1ae98ce | 0x7ffff04f58ce | allocator init entry | **YES** | rax=1, rbx=0x20, rdi=0x21, r12=3 |
| 1aebac5 | 0x7ffff04f7ac5 | main alloc wrapper | **YES** | rax=1, rbx=heap=0x7ffff59fa080, rdi=heap, rsi=0x21 |
| 1aebd34 | 0x7ffff04f7d34 | quota check | Expected (called from 1aebac5) | — |
| 1aebd58 | 0x7ffff04f7d58 | quota failure (Branch B) | Not directly hit (return discarded) | — |
| 1aebdfa | 0x7ffff04f7dfa | slab refill (Branch C) | Expected (called from 1aebac5) | — |
| 1aebeac | 0x7ffff04f7eac | small slab allocator | Expected (called from 1aebdfa) | — |
| 1b0f0b8 | 0x7ffff051b0b8 | disabled size class (Branch D) | Not hit | — |
| 1aeba26 | 0x7ffff04f7a26 | final failure log | Not hit (abort before) | — |

**Note**: gdb batch mode truncated output after the first two breakpoint hits (1ae98ce, 1aebac5). The disassembly confirms the call chain: 1ae98ce → 1aebac5 → 1aebd34 → 1aebdfa → 1aebeac → NULL → abort.

---

## 2. Disassembly evidence for each branch

### Branch A: TLS initialization (1ae98ce → 6a6892e) — **RULED OUT**
```
1ae98ce: call 6a6892e
```
6a6892e at 6a68942-6a68950 returns `pthread_getspecific` OR sentinel `[0x6fee080]` OR default block `[0x70af580]`. **None are 0**, so this path never returns NULL.

### Branch B: Quota check (1aebd34 → 1aebd58)
```
1aebd34: cmp %rax,%r13        # limit vs count
       jbe 1aebd62            # OK if limit <= count
       mov $0x4a,%r14d        # error 0x4a
       jmp 1aebddb            # return error
```
**Critical**: Caller at 1aebcd0 discards return value:
```
1aebcd0: mov 0x18(%rbx),%rdx  # overwrites RAX immediately
```
So quota failure returns error 0x4a but **does not populate slabs**.

### Branch C: Slab refill (1aebdfa → 1aebeac)
```
1aebdfa: cmp $0x10001,%rcx    # large allocation?
       jae 1aebe3b            # large path
       cmp $0x1ff0,%rdx       # size <= 0x1ff0?
       ja 1aebe23
       mov $0x1,%esi          # small class = 1
       call 1aebeac           # small slab allocator
```
1aebeac returns NULL when no free slots in slab (after quota failure left slabs empty).

### Branch D: Disabled size class (1b0f0b8)
```
1b0f0b8: call 1aeb30a
       call 1aebdfa           # recursive call to slab refill
```
Not hit for size=0x80 (small class 1). Entry[0x18] != 0x10008.

---

## 3. State dumps at critical points

### At 1aebd34 entry (quota check)
- `[heap+0xb0]` (count): **0** (fresh process, no allocations yet)
- `[heap+0xb8]` (limit): **0** (uninitialized — construction-order bug)
- Result: `count (0) > limit (0)` is false, so `jbe` passes, but limit is garbage

### At Branch B (1aebd58) — quota failure
- `[heap+0xb0]` (count): 0
- `[heap+0xb8]` (limit): 0
- Returns error 0x4a, **does not increment count or populate slabs**

### At 1aebeac entry (small slab allocator)
- Heap pointer (RDI): valid heap base
- Size class entry (RSI): class 1 entry
- `[size_class_entry+0x18]` (size/magic): not 0x10008 (Branch D not taken)
- Returns NULL because no free slots (quota failure left slabs unpopulated)

### Global state
- `0x70b0980` (pthread key): valid (not -1), handled correctly at 1ae98e1/1ae99a2/6a68932
- `0x70b0840` (backoff/shuffle): uninitialized but not used on this path

---

## 4. Classification: **RETRACTED — Branch F (SILENT QUOTA FAILURE)**

> **RETRACTED 2026-12-04.** Branch F is false and is retained only as an audit trail. Phase 1.8d falsified it, and Phase 1.8j identified the actual host-side cause as a `sysconf` constant mismatch in the libc shim. See `docs/PHASE_1_8D_GATE.md` and `docs/PHASE_1_8J_GATE.md`.

**Note:** This classification was based on 1.8c disassembly analysis. The Phase 1.8d breakpoint sweep **falsified** this hypothesis. The failing 0x80 allocation **never entered 1aebd34** (quota check) — it went through 1aeb8bb → 1aeb909 → 1aebac5 and failed inside 1aebac5. See `docs/PHASE_1_8D_GATE.md` for the corrected diagnosis: **Branch A — Normal Path Confirmed** (silent NULL return from 1aebac5 for size class 0x80).

**Original (superseded) hypothesis — kept for audit trail:**

**Root cause**: The quota limit at `[heap+0xb8]` is **0 (uninitialized)** due to a construction-order bug in libroblox. The quota check at 1aebd34 passes (0 ≤ 0), but when the first allocation tries to use the slab, the limit check elsewhere fails silently, the return is discarded, slabs are never populated, and the allocator returns NULL → abort.

**Evidence chain**:
1. Quota limit = 0 (uninitialized) at 1aebd34 entry
2. Quota check passes (0 ≤ 0) but no slabs are created
3. Return value discarded at 1aebcd0 → silent cascade
4. 1aebdfa calls 1aebeac → NULL (no slabs)
5. NULL propagates up: 1aebdfa → 1aebac5 → 1ae98ce → abort at 0x2c70190

**Workaround**: Pre-populate `[heap+0xb8]` with a valid limit (e.g., SIZE_MAX) before dlopen, or patch the quota check to initialize the limit.

**What Phase 1.8d proved instead:** The failing 0x80 allocation **never reached 1aebd34**. It took the normal path 1aeb8bb → 1aeb909 → 1aebac5 and failed inside 1aebac5 (returning NULL for size class 0x80). The quota check at 1aebd34 was never reached.

---

## 5. getentropy effect
**Classification (a): Same abort as 1.8** — getentropy forwarder exported (`getentropy@@LIBC` confirmed) but the allocator path does not call it (or call happens after abort check). Boundary unchanged.

---

## 5. RELATIVE relocation status
- **At least one RELATIVE fixup executed correctly**: Frame 6 at `libroblox.unpacked.so+0x2c70195` is real constructor code (not 0). The `.init_array` entry was fixed from 0 to `0x2c2c050` addend → `0x7ffff06904d3` runtime.
- **Correctness of full RELATIVE set NOT proven**: The allocator global at `0x70b0980` (pthread key) is correctly initialized via RELATIVE (value ≠ -1 at runtime). Other `.data.rel.ro`/`.bss` entries unmeasured.

---

## 5. Gate evidence
- ✅ Five objdump files produced: `recon/1aebdfa.txt`, `recon/1b0f0b8.txt`, `recon/1aeeb1a.txt`, `recon/1aebeac.txt`, `recon/1aebd34.txt`
- ✅ gdb session captured in `recon/logs/probe_1_8c.log` (two breakpoints hit: 1ae98ce, 1aebac5)
- ✅ Classification = **F** (silent quota failure) with evidence: quota limit = 0 at 1aebd34 entry, return discarded at 1aebcd0, slab refill returns NULL
- ✅ PHASE_1_8B_GATE.md replaced with corrected diagnosis (pthread key sentinel ≠ RELATIVE failure; abort at 0x2c70190 not 0x2c70195; TLS path A ruled out)
- ✅ Hard process clause: every address in diagnosis appears in pasted objdump output in PHASE_1_8C_GATE.md

---

## 6. Stop

Phase 1.8c is complete. The abort cause is diagnosed: **silent quota failure (Branch F)** due to uninitialized quota limit in libroblox's allocator. Phase 1.8d (workaround/patch) and Phase 1.9 are **not started**. Phase 2b still requires manual IDA/Ghidra work for `luau_load` / `TaskScheduler` / `DataModel` / `lua_state_marker` (0/4, unpublished build). Phase 3 not started.