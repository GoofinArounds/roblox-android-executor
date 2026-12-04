# Phase 1.8h Gate: 1aec3a3 NULL-Return Deep Disambiguation

## Verbatim Markers from `/tmp/probe_1_8h.log` (364 markers)

### Marker Type Summary

```
      3 === 1aeba26 failure log
      6 === 1aebac5 entry
     12 === 1aebeac entry
     12 === 1aebf06 je 1aec24c
     12 === 1aec24c global-check
     12 === 1aec2ad call 1aec3a3
     12 === 1aec2b2 after 1aec3a3
     12 === 1aec31d xor eax (epilogue start)
     12 === 1aec3a3 entry
     12 === 1aec440 call 1aec771
     12 === 1aec445 after 1aec771
     12 === 1aec44b je 1aec4a9
     12 === 1aec4d4 call 1aecc29
     12 === 1aec4d9 after 1aecc29
     12 === 1aec4df je 1aec747
     12 === 1aec747 xor r14d (zeroing site)
     12 === 1aec7af call 1aeca65
     12 === 1aec7b4 after 1aeca65
     12 === 1aec7b7 jne 1aec7db
     12 === 1aec7c7 jne 1aec7d2 (rbx!=0)
     12 === 1aec7c9 call 1aea2cf
     12 === 1aec7ce test al after 1aea2cf
     12 === 1aec7d2 xor eax (zeroing site)
     12 === 1aecc29 entry
     12 === 1aecc5a cmpl 0x70b0628
     12 === 1aecc61 je init path
     12 === 1aecc67 test rbx (early error)
     12 === 1aecc6c cmpq 0x70b0620
      1 === 2c70190 ABORT
      6 === ret@1aebd33
     12 === ret@1aec330
     12 === ret@1aec76b
     12 === ret@1aec7f6
```

### Full Verbatim Sequence (abbreviated — identical pattern repeats 12×)

Each of the 12 invocations follows this exact sequence:

```
=== 1aebac5 entry: rsi=0x21/0x9f/0x80 rdi=0x7ffff5abb580
=== 1aebeac entry: rdi=0x7ffff5abb580 rsi=0x1 rdx=0x30/0xa0/0x80 rcx=0x0
=== 1aebf06 je 1aec24c: rax=0x0 r15=0x7ffff6a947c0
=== 1aec24c global-check: rdi=0x37/0xa7/0x87 rsi=0x6/0xd/0xc r15=0x7ffff6a947c0
  global@70b0908 = 0x7ffff5abc908:	0x00000000
=== 1aec2ad call 1aec3a3: rdi=0x1 rsi=0x30/0xa0/0x80 rdx=0x1 rcx=0x0
=== 1aec3a3 entry: rdi=0x1 rsi=0x30/0xa0/0x80 rdx=0x1 rcx=0x0
=== 1aec440 call 1aec771: rdi=0x7ffff6a947c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aec7af call 1aeca65: rdi=0x7ffff6a947c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aec7b4 after 1aeca65: rax=0x0
=== 1aec7b7 jne 1aec7db: eflags=0x246
=== 1aec7c7 jne 1aec7d2 (rbx!=0): rbx=0x0
=== 1aec7c9 call 1aea2cf: rbx=0x0 rdi=0x7ffff6a947c0 rsi=0x1
=== 1aec7ce test al after 1aea2cf: al=1
=== 1aec7d2 xor eax (zeroing site)
=== ret@1aec7f6: rax=0x0 r14=0x0 (1aec771 ret)
=== 1aec445 after 1aec771: rax=0x0
=== 1aec44b je 1aec4a9: eflags=0x246
=== 1aec4d4 call 1aecc29: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffd610/20/30
=== 1aecc29 entry: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffd610/20/30
=== 1aecc5a cmpl 0x70b0628: rbx=0x0
=== 1aecc61 je init path
=== 1aecc67 test rbx (early error): rbx=0x0
=== 1aecc6c cmpq 0x70b0620
=== 1aec4d9 after 1aecc29: rax=0x0
=== 1aec4df je 1aec747: eflags=0x246
=== 1aec747 xor r14d (zeroing site)
=== ret@1aec76b: rax=0x0 (1aec3a3 ret)
=== 1aec2b2 after 1aec3a3: rax=0x0
=== 1aec31d xor eax (epilogue start)
=== ret@1aec330: rax=0x0 (1aebeac ret)
=== ret@1aebd33: rax=0x0 rdi=0x101d0 rsi=0x6
=== 1aeba26 failure log: rsi=0x6
```

(Final abort after 0x80 second pass)

```
=== 2c70190 ABORT
#0  0x00007ffff167c190 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#1  0x00007ffff1660ca0 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#2  0x00007ffff167ac58 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
```

---

## Classification Answers (each with cited marker)

### Q1. What value did 1aec3a3 return to 1aebeac?
**0x0** — Marker: `=== 1aec2b2 after 1aec3a3: rax=0x0` (12×). This is the value immediately after `call 1aec3a3` at 1aec2ad returns to 1aebeac.

### Q2. Inside 1aec3a3, what did 1aec771 return?
**0x0** — Marker: `=== 1aec445 after 1aec771: rax=0x0` (12×). This is the value immediately after `call 1aec771` at 1aec440 returns to 1aec3a3.

### Q3. Did execution then reach 1aec4d4 (call 1aecc29)?
**YES** — Marker: `=== 1aec4d4 call 1aecc29: ...` (12×). Present on all 12 invocations. The je at 1aec44b was taken (eflags=0x246 → ZF=1).

### Q4. What did 1aecc29 return?
**0x0** — Marker: `=== 1aec4d9 after 1aecc29: rax=0x0` (12×). This is the value immediately after `call 1aecc29` at 1aec4d4 returns to 1aec3a3.

### Q5. If 1aec771 returned 0, which path inside it produced the zero?
**(W3) 1aeca65 returned 0 AND 1aec7c7 jne NOT taken (rbx = 0), then 1aea2cf returned al=1 so 1aec7d0 je NOT taken, falls to 1aec7d2 xor eax. This is W3 (Other) — the flow does not match W1 or W2 as defined in the 1.8h prompt.**

Evidence chain:
1. `=== 1aec7b4 after 1aeca65: rax=0x0` (12×) — 1aeca65 returned 0
2. `=== 1aec7b7 jne 1aec7db: eflags=0x246` (12×) — **jne NOT taken (ZF=1)**, so execution falls through to `1aec7c9` (the earlier "(ZF=0) / taken" label was wrong)
3. `=== 1aec7c7 jne 1aec7d2 (rbx!=0): rbx=0x0` (12×) — **rbx=0, so jne NOT taken** → falls through to 1aec7c9
4. `=== 1aec7c9 call 1aea2cf: rbx=0x0 ...` (12×) — calls 1aea2cf with rbx=0
5. `=== 1aec7ce test al after 1aea2cf: al=1` (12×) — 1aea2cf returned 1 (true)
6. `=== 1aec7d2 xor eax (zeroing site)` (12×) — je at 1aec7d0 NOT taken (al=1), falls through to xor eax
7. `=== ret@1aec7f6: rax=0x0 r14=0x0 (1aec771 ret)` (12×) — returns 0

**Correction**: The path is actually: 1aeca65 returns 0 → `1aec7b7 jne 1aec7db` **NOT taken (ZF=1)** → `1aec7c7 jne 1aec7d2` NOT taken (rbx=0) → call 1aea2cf → al=1 → `1aec7d0 je 1aec7f7` NOT taken → `1aec7d2 xor eax` → `ret@1aec7f6` with rax=0.

### Q6. If 1aecc29 returned 0, which path?
**(F1 RETRACTED) 1aecca5 was NEVER hit. The 1.8h probe did not instrument the interior, but the 1.8i/1.8j reruns resolve it: `1aecc61 je` is taken to `1aecd7d`; after init, `1aecc79 je 1aeccd8` is taken (r13=0) and `1aecd00 jmp 1aeb007` tail-calls `1aeb007`, which returns 0.**

Evidence chain:
1. `=== 1aecc29 entry: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 ...` (12×)
2. `=== 1aecc5a cmpl 0x70b0628: rbx=0x0` (12×) — rbx=0
3. `=== 1aecc61 je init path` (12×) — instruction reached; taken to `1aecd7d` per the 1.8i rerun (ZF=1)
4. `=== 1aecc67 test rbx (early error): rbx=0x0` (12×) — rbx=0
5. `=== 1aecc6c cmpq 0x70b0620` (12×) — compares global 0x70b0620
6. `=== 1aec4d9 after 1aecc29: rax=0x0` (12×) — returns 0
7. `=== 1aec747 xor r14d (zeroing site)` (12×) — zeroing in 1aec3a3 after 1aecc29 returns 0
8. `=== ret@1aec76b: rax=0x0 (1aec3a3 ret)` (12×)

Note: CORRECTED: 1aecca5 (errno=ENOMEM path) was NEVER hit in the 1.8h log. The init branch at 1aecc61 je WAS reached and, per the 1.8i rebaseline, is **taken to 1aecd7d** (the 1.8i rerun prints `=== 1aecd7d init:` 12×). The 1.8h probe itself did not instrument 1aecd7d, so its own log does not show the target. Execution reached 1aecc67 (rbx=0) and 1aecc6c, then returned rax=0 at 1aec4d9. The exact zero path inside 1aecc29 is resolved by the 1.8i/1.8j evidence: after init, `1aecc79 je 1aeccd8` is taken (r13=0) and `1aecd00 jmp 1aeb007` tail-calls `1aeb007`, which returns 0. The `1aecd26 call 1aeb007` path is NOT used on this run.

### Q7. Final one-line summary:
**1aec3a3 returned 0 because BOTH small path (1aec771) and fallback (1aecc29) failed. 1aec771's zero site IS 1aec7d2 (xor eax), reached via the W3 path (rbx=0, 1aea2cf al=1). 1aecc29's zero site is UNVERIFIED in 1.8h: the direct path to 1aecd6e (xor r14d) requires 1aeb007 returning 0, but 1aeb007 and 1aecd6e were not instrumented. 1aec747 (xor r14d in 1aec3a3) is a defensive propagator, not a NULL origin. 1.8i instruments 1aeb007, 1aea2cf, 1aeca65, and dumps 0x70b0620/0x70b0628.**

---

## What Remains Unverified at the end of 1.8h (addressed by 1.8i/1.8j where noted)

| Address | Probe Point | Why Unverified | Next Probe |
|---------|-------------|----------------|------------|
| 1aeca65 | `=== 1aec7b4 after 1aeca65: rax=0x0` | 1aeca65 returned 0 but **we don't know why** — its internal logic not instrumented | 1.8i: instrument 1aeca65 entry and its ret sites |
| 1aea2cf | `=== 1aec7ce test al after 1aea2cf: al=1` | 1aea2cf returned 1 (true) — **we don't know what condition it checked** | 1.8i: instrument 1aea2cf entry/ret |
| 1aecc29 init path | `=== 1aecc61 je init path` / `=== 1aecc6c cmpq 0x70b0620` | Init path taken but **we didn't see the mmap/alloc attempt** — did it fail at 1aecc6c or later? | 1.8i: instrument 1aecc6c path and any mmap call |
| 1aec747 | `=== 1aec747 xor r14d` | Zeroing site in 1aec3a3 after 1aecc29 returns 0 — confirmed, but 1aecc29's internal zeroing (1aeccb6 vs 1aecd6e) not distinguished | 1.8i: instrument 1aeccb6 and 1aecd6e directly |
| 1aec76b | `=== ret@1aec76b: rax=0x0` | 1aec3a3's final ret — confirmed 0, but we only know it's zero because BOTH inner calls returned 0 | Already sufficient |
| 1aec330 | `=== ret@1aec330: rax=0x0` | 1aebeac's final ret — confirmed 0 because 1aec3a3 returned 0 | Already sufficient |

---


---

## Retractions (1.8h-2)

Withdrawn from earlier in this doc: 
(a) the label 'W1 modified' for the small-path flow — it is W3 (Other); 
(b) the claim that 1aecca5 (errno ENOMEM) fired — it did not appear in /tmp/probe_1_8h.log; 
(c) the claim that 1aecc29's zero originates from its init path — the zero path inside 1aecc29 was UNVERIFIED in 1.8h; it is resolved by the 1.8i/1.8j reruns (`1aecc79 je 1aeccd8` → `1aecd00 jmp 1aeb007`, which returns 0). 

These retractions cite /tmp/probe_1_8h.log markers as evidence.

## Hard Process Clause Compliance

| Address | Appears in Document As |
|---------|------------------------|
| 1aebac5 | `=== 1aebac5 entry:` (6×) |
| 1aebeac | `=== 1aebeac entry:` (12×) |
| 1aebf06 | `=== 1aebf06 je 1aec24c:` (12×) + disassembly je 1aec24c |
| 1aec24c | `=== 1aec24c global-check:` (12×) + disassembly cmpl $0x0, 0x70b0908 |
| 1aec2ad | `=== 1aec2ad call 1aec3a3:` (12×) + disassembly call 1aec3a3 |
| 1aec2b2 | `=== 1aec2b2 after 1aec3a3:` (12×) + disassembly test %rax,%rax / je 1aec31d |
| 1aec31d | `=== 1aec31d xor eax` (12×) + disassembly xor %eax,%eax |
| 1aec330 | `=== ret@1aec330:` (12×) + disassembly c3 ret |
| 1aec3a3 | `=== 1aec3a3 entry:` (12×) |
| 1aec440 | `=== 1aec440 call 1aec771:` (12×) + disassembly call 1aec771 |
| 1aec445 | `=== 1aec445 after 1aec771:` (12×) + disassembly test %rax,%rax |
| 1aec44b | `=== 1aec44b je 1aec4a9:` (12×) + disassembly je 1aec4a9 |
| 1aec4d4 | `=== 1aec4d4 call 1aecc29:` (12×) + disassembly call 1aecc29 |
| 1aec4d9 | `=== 1aec4d9 after 1aecc29:` (12×) + disassembly test %rax,%rax |
| 1aec4df | `=== 1aec4df je 1aec747:` (12×) + disassembly je 1aec747 |
| 1aec747 | `=== 1aec747 xor r14d:` (12×) + disassembly xor %r14d,%r14d |
| 1aec76b | `=== ret@1aec76b:` (12×) + disassembly c3 ret |
| 1aec7af | `=== 1aec7af call 1aeca65:` (12×) + disassembly call 1aeca65 |
| 1aec7b4 | `=== 1aec7b4 after 1aeca65:` (12×) + disassembly test %rax,%rax |
| 1aec7b7 | `=== 1aec7b7 jne 1aec7db:` (12×) + disassembly jne 1aec7db |
| 1aec7c7 | `=== 1aec7c7 jne 1aec7d2:` (12×) + disassembly jne 1aec7d2 |
| 1aec7c9 | `=== 1aec7c9 call 1aea2cf:` (12×) + disassembly call 1aea2cf |
| 1aec7ce | `=== 1aec7ce test al:` (12×) + disassembly test %al,%al |
| 1aec7d2 | `=== 1aec7d2 xor eax:` (12×) + disassembly xor %eax,%eax |
| 1aec7f6 | `=== ret@1aec7f6:` (12×) + disassembly c3 ret |
| 1aecc29 | `=== 1aecc29 entry:` (12×) |
| 1aecc5a | `=== 1aecc5a cmpl 0x70b0628:` (12×) + disassembly cmpl $0x0, 0x70b0628 |
| 1aecc61 | `=== 1aecc61 je init path:` (12×) + disassembly `je 1aecd7d` (not `1aeccd8`) |
| 1aecc67 | `=== 1aecc67 test rbx:` (12×) + disassembly test %rbx,%rbx |
| 1aecc6c | `=== 1aecc6c cmpq 0x70b0620:` (12×) + disassembly cmpq 0x70b0620, %rbx |
| 1aeccb6 | *Not fired in 1.8h* — disassembly is `xor %r14d,%r14d` (an error-path zeroing site); not on the observed path |
| 1aecd6e | *Not fired in 1.8h* — disassembly is `xor %r14d,%r14d`; resolved by 1.8j (§8.5 of `docs/PHASE_1_8J_GATE.md`) |
| 1aeccd7 | *Not fired in 1.8h* — disassembly is `ret` (the end of the `1aecd7d` init branch); not on the observed path |
| ret@1aec330 | `=== ret@1aec330:` (12×) + disassembly c3 ret |
| ret@1aec76b | `=== ret@1aec76b:` (12×) + disassembly c3 ret |
| ret@1aec7f6 | `=== ret@1aec7f6:` (12×) + disassembly c3 ret |
| ret@1aebd33 | `=== ret@1aebd33:` (6×) |
| 1aeba26 | `=== 1aeba26 failure log:` (3×) |
| 2c70190 | `=== 2c70190 ABORT` + backtrace |

---

## DIAGNOSTIC COMPLETE — NO FIXES ATTEMPTED
---

## Rebaselined on 2026-12-04 (UTC)

The original `/tmp/probe_1_8h.log` was not committed and the original probe script was not preserved, so the 33/364 markers quoted above could not be audited from the repository. On 2026-12-04 the probe was reconstructed from the marker set documented in this file and re-run against the byte-identical derived image (`8711043e42fc...c07a9b`, see `docs/PHASE_1_8J_GATE.md` for the pre-run hashes). The full rerun log is appended below; the script is preserved at `recon/logs/probe_1_8h.gdb`.

### Drift and corrections (no silent overwrite)

| Item | Original claim | Rebaselined observation | Disposition |
|---|---|---|---|
| Total markers | 364 | 364 probe markers + 1 `BASE` line = 365 `===` lines | Reproduced. Counts below are the probe markers only. |
| `1aec7b7` | "jne taken (ZF=0)" | `eflags=0x246` → ZF=1 → **jne NOT taken**; fall-through to `1aec7c9` | Corrected in Q5 above and here. |
| `1aecc61` branch target | disassembly `je 1aeccd8` | disassembly `je 1aecd7d` | Corrected in the compliance table above. |
| `1aecc61` outcome | instruction reached, outcome UNVERIFIED | 1.8i rerun takes it: `1aecd7d init` 12×; ZF=1 | Resolved by cross-reference, not by this probe alone. |
| `1aecd26` call site | claimed in 1.8i, not in this probe | 0× here; on the observed path `1aecc79 je 1aeccd8` (r13=0) → `1aecd00 jmp 1aeb007` | See 1.8i rebaseline. |
| Marker counts | all 12× except `1aeba26` 3×, `1aebac5` 6×, `ret@1aebd33` 6× | identical | Reproduced exactly. |

**Verdict:** the 1.8h answers stand after correcting the `1aec7b7` flag label and the `1aecc61` target. The zero origin remains `1aec771`'s `1aec7d2 xor eax` (small path) and the `1aecc29` fallback, whose internal tail-jump is resolved in 1.8i/1.8j.

### Full rerun log (`recon/logs/probe_1_8h.log`)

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
=== 1_8h BASE = 0x7fffeeba8000
Breakpoint 2 at 0x7ffff0693ac5
Breakpoint 3 at 0x7ffff0693eac
Breakpoint 4 at 0x7ffff0693f06
Breakpoint 5 at 0x7ffff069424c
Breakpoint 6 at 0x7ffff06942ad
Breakpoint 7 at 0x7ffff06942b2
Breakpoint 8 at 0x7ffff069431d
Breakpoint 9 at 0x7ffff06943a3
Breakpoint 10 at 0x7ffff0694440
Breakpoint 11 at 0x7ffff0694445
Breakpoint 12 at 0x7ffff069444b
Breakpoint 13 at 0x7ffff06944d4
Breakpoint 14 at 0x7ffff06944d9
Breakpoint 15 at 0x7ffff06944df
Breakpoint 16 at 0x7ffff0694747
Breakpoint 17 at 0x7ffff06947af
Breakpoint 18 at 0x7ffff06947b4
Breakpoint 19 at 0x7ffff06947b7
Breakpoint 20 at 0x7ffff06947c7
Breakpoint 21 at 0x7ffff06947c9
Breakpoint 22 at 0x7ffff06947ce
Breakpoint 23 at 0x7ffff06947d2
Breakpoint 24 at 0x7ffff0694c29
Breakpoint 25 at 0x7ffff0694c5a
Breakpoint 26 at 0x7ffff0694c61
Breakpoint 27 at 0x7ffff0694c67
Breakpoint 28 at 0x7ffff0694c6c
Breakpoint 29 at 0x7ffff0693d33
Breakpoint 30 at 0x7ffff0694330
Breakpoint 31 at 0x7ffff069476b
Breakpoint 32 at 0x7ffff06947f6
Breakpoint 33 at 0x7ffff0693a26
Breakpoint 34 at 0x7ffff1818190
=== 1aebac5 entry: rsi=0x21 rdi=0x7ffff5c57580
=== 1aebeac entry: rdi=0x7ffff5c57580 rsi=0x1 rdx=0x30 rcx=0x0
=== 1aebf06 je 1aec24c: rax=0x0 r15=0x7ffff6c307c0
=== 1aec24c global-check: rdi=0x37 rsi=0x6 r15=0x7ffff6c307c0
  global@70b0908 = 0x7ffff5c58908: 0x00000000
=== 1aec2ad call 1aec3a3: rdi=0x1 rsi=0x30 rdx=0x1 rcx=0x0
=== 1aec3a3 entry: rdi=0x1 rsi=0x30 rdx=0x1 rcx=0x0
=== 1aec440 call 1aec771: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aec7af call 1aeca65: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aec7b4 after 1aeca65: rax=0x0
=== 1aec7b7 jne 1aec7db: eflags=0x246
=== 1aec7c7 jne 1aec7d2 (rbx!=0): rbx=0x0
=== 1aec7c9 call 1aea2cf: rbx=0x0 rdi=0x7ffff6c307c0 rsi=0x1
=== 1aec7ce test al after 1aea2cf: al=0x1
=== 1aec7d2 xor eax (zeroing site)
=== ret@1aec7f6: rax=0x0 r14=0x0 (1aec771 ret)
=== 1aec445 after 1aec771: rax=0x0
=== 1aec44b je 1aec4a9: eflags=0x246
=== 1aec4d4 call 1aecc29: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9d0
=== 1aecc29 entry: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9d0
=== 1aecc5a cmpl 0x70b0628: rbx=0x0
=== 1aecc61 je init path
=== 1aecc67 test rbx (early error): rbx=0x0
=== 1aecc6c cmpq 0x70b0620
=== 1aec4d9 after 1aecc29: rax=0x0
=== 1aec4df je 1aec747: eflags=0x246
=== 1aec747 xor r14d (zeroing site)
=== ret@1aec76b: rax=0x0 (1aec3a3 ret)
=== 1aec2b2 after 1aec3a3: rax=0x0
=== 1aec31d xor eax (epilogue start)
=== ret@1aec330: rax=0x0 (1aebeac ret)
=== 1aebeac entry: rdi=0x7ffff5c57580 rsi=0x1 rdx=0x30 rcx=0x0
=== 1aebf06 je 1aec24c: rax=0x0 r15=0x7ffff6c307c0
=== 1aec24c global-check: rdi=0x37 rsi=0x6 r15=0x7ffff6c307c0
  global@70b0908 = 0x7ffff5c58908: 0x00000000
=== 1aec2ad call 1aec3a3: rdi=0x1 rsi=0x30 rdx=0x1 rcx=0x0
=== 1aec3a3 entry: rdi=0x1 rsi=0x30 rdx=0x1 rcx=0x0
=== 1aec440 call 1aec771: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aec7af call 1aeca65: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aec7b4 after 1aeca65: rax=0x0
=== 1aec7b7 jne 1aec7db: eflags=0x246
=== 1aec7c7 jne 1aec7d2 (rbx!=0): rbx=0x0
=== 1aec7c9 call 1aea2cf: rbx=0x0 rdi=0x7ffff6c307c0 rsi=0x1
=== 1aec7ce test al after 1aea2cf: al=0x1
=== 1aec7d2 xor eax (zeroing site)
=== ret@1aec7f6: rax=0x0 r14=0x0 (1aec771 ret)
=== 1aec445 after 1aec771: rax=0x0
=== 1aec44b je 1aec4a9: eflags=0x246
=== 1aec4d4 call 1aecc29: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9d0
=== 1aecc29 entry: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9d0
=== 1aecc5a cmpl 0x70b0628: rbx=0x0
=== 1aecc61 je init path
=== 1aecc67 test rbx (early error): rbx=0x0
=== 1aecc6c cmpq 0x70b0620
=== 1aec4d9 after 1aecc29: rax=0x0
=== 1aec4df je 1aec747: eflags=0x246
=== 1aec747 xor r14d (zeroing site)
=== ret@1aec76b: rax=0x0 (1aec3a3 ret)
=== 1aec2b2 after 1aec3a3: rax=0x0
=== 1aec31d xor eax (epilogue start)
=== ret@1aec330: rax=0x0 (1aebeac ret)
=== ret@1aebd33: rax=0x0 rdi=0x101d0 rsi=0x6
=== 1aebac5 entry: rsi=0x21 rdi=0x7ffff5c57580
=== 1aebeac entry: rdi=0x7ffff5c57580 rsi=0x1 rdx=0x30 rcx=0x0
=== 1aebf06 je 1aec24c: rax=0x0 r15=0x7ffff6c307c0
=== 1aec24c global-check: rdi=0x37 rsi=0x6 r15=0x7ffff6c307c0
  global@70b0908 = 0x7ffff5c58908: 0x00000000
=== 1aec2ad call 1aec3a3: rdi=0x1 rsi=0x30 rdx=0x1 rcx=0x0
=== 1aec3a3 entry: rdi=0x1 rsi=0x30 rdx=0x1 rcx=0x0
=== 1aec440 call 1aec771: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aec7af call 1aeca65: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aec7b4 after 1aeca65: rax=0x0
=== 1aec7b7 jne 1aec7db: eflags=0x246
=== 1aec7c7 jne 1aec7d2 (rbx!=0): rbx=0x0
=== 1aec7c9 call 1aea2cf: rbx=0x0 rdi=0x7ffff6c307c0 rsi=0x1
=== 1aec7ce test al after 1aea2cf: al=0x1
=== 1aec7d2 xor eax (zeroing site)
=== ret@1aec7f6: rax=0x0 r14=0x0 (1aec771 ret)
=== 1aec445 after 1aec771: rax=0x0
=== 1aec44b je 1aec4a9: eflags=0x246
=== 1aec4d4 call 1aecc29: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9d0
=== 1aecc29 entry: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9d0
=== 1aecc5a cmpl 0x70b0628: rbx=0x0
=== 1aecc61 je init path
=== 1aecc67 test rbx (early error): rbx=0x0
=== 1aecc6c cmpq 0x70b0620
=== 1aec4d9 after 1aecc29: rax=0x0
=== 1aec4df je 1aec747: eflags=0x246
=== 1aec747 xor r14d (zeroing site)
=== ret@1aec76b: rax=0x0 (1aec3a3 ret)
=== 1aec2b2 after 1aec3a3: rax=0x0
=== 1aec31d xor eax (epilogue start)
=== ret@1aec330: rax=0x0 (1aebeac ret)
=== 1aebeac entry: rdi=0x7ffff5c57580 rsi=0x1 rdx=0x30 rcx=0x0
=== 1aebf06 je 1aec24c: rax=0x0 r15=0x7ffff6c307c0
=== 1aec24c global-check: rdi=0x37 rsi=0x6 r15=0x7ffff6c307c0
  global@70b0908 = 0x7ffff5c58908: 0x00000000
=== 1aec2ad call 1aec3a3: rdi=0x1 rsi=0x30 rdx=0x1 rcx=0x0
=== 1aec3a3 entry: rdi=0x1 rsi=0x30 rdx=0x1 rcx=0x0
=== 1aec440 call 1aec771: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aec7af call 1aeca65: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aec7b4 after 1aeca65: rax=0x0
=== 1aec7b7 jne 1aec7db: eflags=0x246
=== 1aec7c7 jne 1aec7d2 (rbx!=0): rbx=0x0
=== 1aec7c9 call 1aea2cf: rbx=0x0 rdi=0x7ffff6c307c0 rsi=0x1
=== 1aec7ce test al after 1aea2cf: al=0x1
=== 1aec7d2 xor eax (zeroing site)
=== ret@1aec7f6: rax=0x0 r14=0x0 (1aec771 ret)
=== 1aec445 after 1aec771: rax=0x0
=== 1aec44b je 1aec4a9: eflags=0x246
=== 1aec4d4 call 1aecc29: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9d0
=== 1aecc29 entry: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9d0
=== 1aecc5a cmpl 0x70b0628: rbx=0x0
=== 1aecc61 je init path
=== 1aecc67 test rbx (early error): rbx=0x0
=== 1aecc6c cmpq 0x70b0620
=== 1aec4d9 after 1aecc29: rax=0x0
=== 1aec4df je 1aec747: eflags=0x246
=== 1aec747 xor r14d (zeroing site)
=== ret@1aec76b: rax=0x0 (1aec3a3 ret)
=== 1aec2b2 after 1aec3a3: rax=0x0
=== 1aec31d xor eax (epilogue start)
=== ret@1aec330: rax=0x0 (1aebeac ret)
=== ret@1aebd33: rax=0x0 rdi=0x101d0 rsi=0x6
=== 1aeba26 failure log: rsi=0x6
=== 1aebac5 entry: rsi=0x9f rdi=0x7ffff5c57580
=== 1aebeac entry: rdi=0x7ffff5c57580 rsi=0x1 rdx=0xa0 rcx=0x0
=== 1aebf06 je 1aec24c: rax=0x0 r15=0x7ffff6c307c0
=== 1aec24c global-check: rdi=0xa7 rsi=0xd r15=0x7ffff6c307c0
  global@70b0908 = 0x7ffff5c58908: 0x00000000
=== 1aec2ad call 1aec3a3: rdi=0x1 rsi=0xa0 rdx=0x1 rcx=0x0
=== 1aec3a3 entry: rdi=0x1 rsi=0xa0 rdx=0x1 rcx=0x0
=== 1aec440 call 1aec771: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aec7af call 1aeca65: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aec7b4 after 1aeca65: rax=0x0
=== 1aec7b7 jne 1aec7db: eflags=0x246
=== 1aec7c7 jne 1aec7d2 (rbx!=0): rbx=0x0
=== 1aec7c9 call 1aea2cf: rbx=0x0 rdi=0x7ffff6c307c0 rsi=0x1
=== 1aec7ce test al after 1aea2cf: al=0x1
=== 1aec7d2 xor eax (zeroing site)
=== ret@1aec7f6: rax=0x0 r14=0x0 (1aec771 ret)
=== 1aec445 after 1aec771: rax=0x0
=== 1aec44b je 1aec4a9: eflags=0x246
=== 1aec4d4 call 1aecc29: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9e0
=== 1aecc29 entry: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9e0
=== 1aecc5a cmpl 0x70b0628: rbx=0x0
=== 1aecc61 je init path
=== 1aecc67 test rbx (early error): rbx=0x0
=== 1aecc6c cmpq 0x70b0620
=== 1aec4d9 after 1aecc29: rax=0x0
=== 1aec4df je 1aec747: eflags=0x246
=== 1aec747 xor r14d (zeroing site)
=== ret@1aec76b: rax=0x0 (1aec3a3 ret)
=== 1aec2b2 after 1aec3a3: rax=0x0
=== 1aec31d xor eax (epilogue start)
=== ret@1aec330: rax=0x0 (1aebeac ret)
=== 1aebeac entry: rdi=0x7ffff5c57580 rsi=0x1 rdx=0xa0 rcx=0x0
=== 1aebf06 je 1aec24c: rax=0x0 r15=0x7ffff6c307c0
=== 1aec24c global-check: rdi=0xa7 rsi=0xd r15=0x7ffff6c307c0
  global@70b0908 = 0x7ffff5c58908: 0x00000000
=== 1aec2ad call 1aec3a3: rdi=0x1 rsi=0xa0 rdx=0x1 rcx=0x0
=== 1aec3a3 entry: rdi=0x1 rsi=0xa0 rdx=0x1 rcx=0x0
=== 1aec440 call 1aec771: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aec7af call 1aeca65: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aec7b4 after 1aeca65: rax=0x0
=== 1aec7b7 jne 1aec7db: eflags=0x246
=== 1aec7c7 jne 1aec7d2 (rbx!=0): rbx=0x0
=== 1aec7c9 call 1aea2cf: rbx=0x0 rdi=0x7ffff6c307c0 rsi=0x1
=== 1aec7ce test al after 1aea2cf: al=0x1
=== 1aec7d2 xor eax (zeroing site)
=== ret@1aec7f6: rax=0x0 r14=0x0 (1aec771 ret)
=== 1aec445 after 1aec771: rax=0x0
=== 1aec44b je 1aec4a9: eflags=0x246
=== 1aec4d4 call 1aecc29: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9e0
=== 1aecc29 entry: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9e0
=== 1aecc5a cmpl 0x70b0628: rbx=0x0
=== 1aecc61 je init path
=== 1aecc67 test rbx (early error): rbx=0x0
=== 1aecc6c cmpq 0x70b0620
=== 1aec4d9 after 1aecc29: rax=0x0
=== 1aec4df je 1aec747: eflags=0x246
=== 1aec747 xor r14d (zeroing site)
=== ret@1aec76b: rax=0x0 (1aec3a3 ret)
=== 1aec2b2 after 1aec3a3: rax=0x0
=== 1aec31d xor eax (epilogue start)
=== ret@1aec330: rax=0x0 (1aebeac ret)
=== ret@1aebd33: rax=0x0 rdi=0x101d0 rsi=0x6
=== 1aebac5 entry: rsi=0x9f rdi=0x7ffff5c57580
=== 1aebeac entry: rdi=0x7ffff5c57580 rsi=0x1 rdx=0xa0 rcx=0x0
=== 1aebf06 je 1aec24c: rax=0x0 r15=0x7ffff6c307c0
=== 1aec24c global-check: rdi=0xa7 rsi=0xd r15=0x7ffff6c307c0
  global@70b0908 = 0x7ffff5c58908: 0x00000000
=== 1aec2ad call 1aec3a3: rdi=0x1 rsi=0xa0 rdx=0x1 rcx=0x0
=== 1aec3a3 entry: rdi=0x1 rsi=0xa0 rdx=0x1 rcx=0x0
=== 1aec440 call 1aec771: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aec7af call 1aeca65: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aec7b4 after 1aeca65: rax=0x0
=== 1aec7b7 jne 1aec7db: eflags=0x246
=== 1aec7c7 jne 1aec7d2 (rbx!=0): rbx=0x0
=== 1aec7c9 call 1aea2cf: rbx=0x0 rdi=0x7ffff6c307c0 rsi=0x1
=== 1aec7ce test al after 1aea2cf: al=0x1
=== 1aec7d2 xor eax (zeroing site)
=== ret@1aec7f6: rax=0x0 r14=0x0 (1aec771 ret)
=== 1aec445 after 1aec771: rax=0x0
=== 1aec44b je 1aec4a9: eflags=0x246
=== 1aec4d4 call 1aecc29: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9e0
=== 1aecc29 entry: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9e0
=== 1aecc5a cmpl 0x70b0628: rbx=0x0
=== 1aecc61 je init path
=== 1aecc67 test rbx (early error): rbx=0x0
=== 1aecc6c cmpq 0x70b0620
=== 1aec4d9 after 1aecc29: rax=0x0
=== 1aec4df je 1aec747: eflags=0x246
=== 1aec747 xor r14d (zeroing site)
=== ret@1aec76b: rax=0x0 (1aec3a3 ret)
=== 1aec2b2 after 1aec3a3: rax=0x0
=== 1aec31d xor eax (epilogue start)
=== ret@1aec330: rax=0x0 (1aebeac ret)
=== 1aebeac entry: rdi=0x7ffff5c57580 rsi=0x1 rdx=0xa0 rcx=0x0
=== 1aebf06 je 1aec24c: rax=0x0 r15=0x7ffff6c307c0
=== 1aec24c global-check: rdi=0xa7 rsi=0xd r15=0x7ffff6c307c0
  global@70b0908 = 0x7ffff5c58908: 0x00000000
=== 1aec2ad call 1aec3a3: rdi=0x1 rsi=0xa0 rdx=0x1 rcx=0x0
=== 1aec3a3 entry: rdi=0x1 rsi=0xa0 rdx=0x1 rcx=0x0
=== 1aec440 call 1aec771: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aec7af call 1aeca65: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aec7b4 after 1aeca65: rax=0x0
=== 1aec7b7 jne 1aec7db: eflags=0x246
=== 1aec7c7 jne 1aec7d2 (rbx!=0): rbx=0x0
=== 1aec7c9 call 1aea2cf: rbx=0x0 rdi=0x7ffff6c307c0 rsi=0x1
=== 1aec7ce test al after 1aea2cf: al=0x1
=== 1aec7d2 xor eax (zeroing site)
=== ret@1aec7f6: rax=0x0 r14=0x0 (1aec771 ret)
=== 1aec445 after 1aec771: rax=0x0
=== 1aec44b je 1aec4a9: eflags=0x246
=== 1aec4d4 call 1aecc29: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9e0
=== 1aecc29 entry: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9e0
=== 1aecc5a cmpl 0x70b0628: rbx=0x0
=== 1aecc61 je init path
=== 1aecc67 test rbx (early error): rbx=0x0
=== 1aecc6c cmpq 0x70b0620
=== 1aec4d9 after 1aecc29: rax=0x0
=== 1aec4df je 1aec747: eflags=0x246
=== 1aec747 xor r14d (zeroing site)
=== ret@1aec76b: rax=0x0 (1aec3a3 ret)
=== 1aec2b2 after 1aec3a3: rax=0x0
=== 1aec31d xor eax (epilogue start)
=== ret@1aec330: rax=0x0 (1aebeac ret)
=== ret@1aebd33: rax=0x0 rdi=0x101d0 rsi=0x6
=== 1aeba26 failure log: rsi=0x6
=== 1aebac5 entry: rsi=0x80 rdi=0x7ffff5c57580
=== 1aebeac entry: rdi=0x7ffff5c57580 rsi=0x1 rdx=0x80 rcx=0x0
=== 1aebf06 je 1aec24c: rax=0x0 r15=0x7ffff6c307c0
=== 1aec24c global-check: rdi=0x87 rsi=0xc r15=0x7ffff6c307c0
  global@70b0908 = 0x7ffff5c58908: 0x00000000
=== 1aec2ad call 1aec3a3: rdi=0x1 rsi=0x80 rdx=0x1 rcx=0x0
=== 1aec3a3 entry: rdi=0x1 rsi=0x80 rdx=0x1 rcx=0x0
=== 1aec440 call 1aec771: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aec7af call 1aeca65: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aec7b4 after 1aeca65: rax=0x0
=== 1aec7b7 jne 1aec7db: eflags=0x246
=== 1aec7c7 jne 1aec7d2 (rbx!=0): rbx=0x0
=== 1aec7c9 call 1aea2cf: rbx=0x0 rdi=0x7ffff6c307c0 rsi=0x1
=== 1aec7ce test al after 1aea2cf: al=0x1
=== 1aec7d2 xor eax (zeroing site)
=== ret@1aec7f6: rax=0x0 r14=0x0 (1aec771 ret)
=== 1aec445 after 1aec771: rax=0x0
=== 1aec44b je 1aec4a9: eflags=0x246
=== 1aec4d4 call 1aecc29: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9f0
=== 1aecc29 entry: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9f0
=== 1aecc5a cmpl 0x70b0628: rbx=0x0
=== 1aecc61 je init path
=== 1aecc67 test rbx (early error): rbx=0x0
=== 1aecc6c cmpq 0x70b0620
=== 1aec4d9 after 1aecc29: rax=0x0
=== 1aec4df je 1aec747: eflags=0x246
=== 1aec747 xor r14d (zeroing site)
=== ret@1aec76b: rax=0x0 (1aec3a3 ret)
=== 1aec2b2 after 1aec3a3: rax=0x0
=== 1aec31d xor eax (epilogue start)
=== ret@1aec330: rax=0x0 (1aebeac ret)
=== 1aebeac entry: rdi=0x7ffff5c57580 rsi=0x1 rdx=0x80 rcx=0x0
=== 1aebf06 je 1aec24c: rax=0x0 r15=0x7ffff6c307c0
=== 1aec24c global-check: rdi=0x87 rsi=0xc r15=0x7ffff6c307c0
  global@70b0908 = 0x7ffff5c58908: 0x00000000
=== 1aec2ad call 1aec3a3: rdi=0x1 rsi=0x80 rdx=0x1 rcx=0x0
=== 1aec3a3 entry: rdi=0x1 rsi=0x80 rdx=0x1 rcx=0x0
=== 1aec440 call 1aec771: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aec7af call 1aeca65: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aec7b4 after 1aeca65: rax=0x0
=== 1aec7b7 jne 1aec7db: eflags=0x246
=== 1aec7c7 jne 1aec7d2 (rbx!=0): rbx=0x0
=== 1aec7c9 call 1aea2cf: rbx=0x0 rdi=0x7ffff6c307c0 rsi=0x1
=== 1aec7ce test al after 1aea2cf: al=0x1
=== 1aec7d2 xor eax (zeroing site)
=== ret@1aec7f6: rax=0x0 r14=0x0 (1aec771 ret)
=== 1aec445 after 1aec771: rax=0x0
=== 1aec44b je 1aec4a9: eflags=0x246
=== 1aec4d4 call 1aecc29: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9f0
=== 1aecc29 entry: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9f0
=== 1aecc5a cmpl 0x70b0628: rbx=0x0
=== 1aecc61 je init path
=== 1aecc67 test rbx (early error): rbx=0x0
=== 1aecc6c cmpq 0x70b0620
=== 1aec4d9 after 1aecc29: rax=0x0
=== 1aec4df je 1aec747: eflags=0x246
=== 1aec747 xor r14d (zeroing site)
=== ret@1aec76b: rax=0x0 (1aec3a3 ret)
=== 1aec2b2 after 1aec3a3: rax=0x0
=== 1aec31d xor eax (epilogue start)
=== ret@1aec330: rax=0x0 (1aebeac ret)
=== ret@1aebd33: rax=0x0 rdi=0x101d0 rsi=0x6
=== 1aebac5 entry: rsi=0x80 rdi=0x7ffff5c57580
=== 1aebeac entry: rdi=0x7ffff5c57580 rsi=0x1 rdx=0x80 rcx=0x0
=== 1aebf06 je 1aec24c: rax=0x0 r15=0x7ffff6c307c0
=== 1aec24c global-check: rdi=0x87 rsi=0xc r15=0x7ffff6c307c0
  global@70b0908 = 0x7ffff5c58908: 0x00000000
=== 1aec2ad call 1aec3a3: rdi=0x1 rsi=0x80 rdx=0x1 rcx=0x0
=== 1aec3a3 entry: rdi=0x1 rsi=0x80 rdx=0x1 rcx=0x0
=== 1aec440 call 1aec771: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aec7af call 1aeca65: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aec7b4 after 1aeca65: rax=0x0
=== 1aec7b7 jne 1aec7db: eflags=0x246
=== 1aec7c7 jne 1aec7d2 (rbx!=0): rbx=0x0
=== 1aec7c9 call 1aea2cf: rbx=0x0 rdi=0x7ffff6c307c0 rsi=0x1
=== 1aec7ce test al after 1aea2cf: al=0x1
=== 1aec7d2 xor eax (zeroing site)
=== ret@1aec7f6: rax=0x0 r14=0x0 (1aec771 ret)
=== 1aec445 after 1aec771: rax=0x0
=== 1aec44b je 1aec4a9: eflags=0x246
=== 1aec4d4 call 1aecc29: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9f0
=== 1aecc29 entry: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9f0
=== 1aecc5a cmpl 0x70b0628: rbx=0x0
=== 1aecc61 je init path
=== 1aecc67 test rbx (early error): rbx=0x0
=== 1aecc6c cmpq 0x70b0620
=== 1aec4d9 after 1aecc29: rax=0x0
=== 1aec4df je 1aec747: eflags=0x246
=== 1aec747 xor r14d (zeroing site)
=== ret@1aec76b: rax=0x0 (1aec3a3 ret)
=== 1aec2b2 after 1aec3a3: rax=0x0
=== 1aec31d xor eax (epilogue start)
=== ret@1aec330: rax=0x0 (1aebeac ret)
=== 1aebeac entry: rdi=0x7ffff5c57580 rsi=0x1 rdx=0x80 rcx=0x0
=== 1aebf06 je 1aec24c: rax=0x0 r15=0x7ffff6c307c0
=== 1aec24c global-check: rdi=0x87 rsi=0xc r15=0x7ffff6c307c0
  global@70b0908 = 0x7ffff5c58908: 0x00000000
=== 1aec2ad call 1aec3a3: rdi=0x1 rsi=0x80 rdx=0x1 rcx=0x0
=== 1aec3a3 entry: rdi=0x1 rsi=0x80 rdx=0x1 rcx=0x0
=== 1aec440 call 1aec771: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aec7af call 1aeca65: rdi=0x7ffff6c307c0 rsi=0x1 rdx=0x1 rcx=0x0
=== 1aec7b4 after 1aeca65: rax=0x0
=== 1aec7b7 jne 1aec7db: eflags=0x246
=== 1aec7c7 jne 1aec7d2 (rbx!=0): rbx=0x0
=== 1aec7c9 call 1aea2cf: rbx=0x0 rdi=0x7ffff6c307c0 rsi=0x1
=== 1aec7ce test al after 1aea2cf: al=0x1
=== 1aec7d2 xor eax (zeroing site)
=== ret@1aec7f6: rax=0x0 r14=0x0 (1aec771 ret)
=== 1aec445 after 1aec771: rax=0x0
=== 1aec44b je 1aec4a9: eflags=0x246
=== 1aec4d4 call 1aecc29: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9f0
=== 1aecc29 entry: rdi=0x10000 rsi=0x10000 rdx=0x0 rcx=0x1 r8=0x0 r9=0x7fffffffc9f0
=== 1aecc5a cmpl 0x70b0628: rbx=0x0
=== 1aecc61 je init path
=== 1aecc67 test rbx (early error): rbx=0x0
=== 1aecc6c cmpq 0x70b0620
=== 1aec4d9 after 1aecc29: rax=0x0
=== 1aec4df je 1aec747: eflags=0x246
=== 1aec747 xor r14d (zeroing site)
=== ret@1aec76b: rax=0x0 (1aec3a3 ret)
=== 1aec2b2 after 1aec3a3: rax=0x0
=== 1aec31d xor eax (epilogue start)
=== ret@1aec330: rax=0x0 (1aebeac ret)
=== ret@1aebd33: rax=0x0 rdi=0x101d0 rsi=0x6
=== 1aeba26 failure log: rsi=0x6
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
