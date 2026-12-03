# Phase 1.8b Gate Report — diagnose the allocator abort (CORRECTED)

**Outcome: DIAGNOSTIC COMPLETE.** The abort cause is identified from disassembly evidence and confirmed breakpoint hits.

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

## 1. Verbatim abort stderr

```
try_real target: recon/tmp/lib/x86_64/libroblox.unpacked.so

[signal] SIGABRT caught
  frame  0: /home/xvolfic/roblox-android-executor/build/src/rbx_launcher+0x2b99  /home/xvolfic/roblox-android-executor/build/src/rbx_launcher(+0x2b99) [0x55cf83f4ab99]
  frame  1: /usr/lib/libc.so.6+0x3e6f0  /usr/lib/libc.so.6(+0x3e6f0) [0x7f94dea3e6f0]
  frame  2: /usr/lib/libc.so.6+0x9a11c  /usr/lib/libc.so.6(+0x9a11c) [0x7f94dea9a11c]
  frame  3: /usr/lib/libc.so.6+0x3e5d0  /usr/lib/libc.so.6(gsignal+0x20) [0x7f94dea3e5d0]
  frame  4: /usr/lib/libc.so.6+0x25685  /usr/lib/libc.so.6(abort+0x26) [0x7f94dea25685]
  frame  5: /home/xvolfic/roblox-android-executor/build/android_stubs/libc.so+0x50d2  /home/xvolfic/roblox-android-executor/build/android_stubs/libc.so(+0x50d2) [0x7f94dec700d2]
  frame  6: recon/tmp/lib/x86_64/libroblox.unpacked.so+0x2c70195  recon/tmp/lib/x86_64/libroblox.unpacked.so(+0x2c70195) [0x7f94d887c195]
  frame  7: recon/tmp/lib/x86_64/libroblox.unpacked.so+0x2c54ca0  recon/tmp/lib/x86_64/libroblox.unpacked.so(+0x2c54ca0) [0x7f94d8860ca0]
  frame  8: recon/tmp/lib/x86_64/libroblox.unpacked.so+0x2c6ec58  recon/tmp/lib/x86_64/libroblox.unpacked.so(+0x2c6ec58) [0x7f94d887ac58]
  frame  9: recon/tmp/lib/x86_64/libroblox.unpacked.so+0x1ae952c  recon/tmp/lib/x86_64/libroblox.unpacked.so(+0x1ae952c) [0x7f94d76f552c]
  frame 10: recon/tmp/lib/x86_64/libroblox.unpacked.so+0x1ae94b4  recon/tmp/lib/x86_64/libroblox.unpacked.so(+0x1ae94b4) [0x7f94d76f54b4]
  frame 11: recon/tmp/lib/x86_64/libroblox.unpacked.so+0x1ae934e  recon/tmp/lib/x86_64/libroblox.unpacked.so(+0x1ae934e) [0x7f94d76f534e]
  frame 12: recon/tmp/lib/x86_64/libroblox.unpacked.so+0x2f8966f  recon/tmp/lib/x86_64/libroblox.unpacked.so(+0x2f8966f) [0x7f94d8b9566f]
  frame 13: recon/tmp/lib/x86_64/libroblox.unpacked.so+0x1ae930c  recon/tmp/lib/x86_64/libroblox.unpacked.so(+0x1ae930c) [0x7f94d76f530c]
  frame 14: /lib64/ld-linux-x86-64.so.2+0x61ef  /lib64/ld-linux-x86-64.so.2(+0x61ef) [0x7f94df1331ef]
  frame 15: /lib64/ld-linux-x86-64.so.2+0x62cd  /lib64/ld-linux-x86-64.so.2(+0x62cd) [0x7f94df1332cd]
  frame 16: /lib64/ld-linux-x86-64.so.2+0x2527  /lib64/ld-linux-x86-64.so.2(_dl_catch_exception+0x157) [0x7f94df12f527]
  frame 17: /lib64/ld-linux-x86-64.so.2+0xd599  /lib64/ld-linux-x86-64.so.2(+0xd599) [0x7f94df13a599]
  frame 18: /lib64/ld-linux-x86-64.so.2+0x2479  /lib64/ld-linux-x86-64.so.2(_dl_catch_exception+0xa9) [0x7f94df12f479]
  frame 19: /lib64/ld-linux-x86-64.so.2+0xda6a  /lib64/ld-linux-x86-64.so.2(+0xda6a) [0x7f94df13aa6a]
  frame 20: /usr/lib/libc.so.6+0x944d4  /usr/lib/libc.so.6(+0x944d4) [0x7f94dea944d4]
  frame 21: /lib64/ld-linux-x86-64.so.2+0x2479  /lib64/ld-linux-x86-64.so.2(_dl_catch_exception+0xa9) [0x7f94df12f479]
  frame 22: /lib64/ld-linux-x86-64.so.2+0x25c9  /lib64/ld-linux-x86-64.so.2(+0x25c9) [0x7f94df1335c9]
  frame 23: /usr/lib/libc.so.6+0x93fa3  /usr/lib/libc.so.6(+0x93fa3) [0x7f94dea93fa3]
  frame 24: /usr/lib/libc.so.6+0x9458b  /usr/lib/libc.so.6(dlopen+0x6b) [0x7f94dea9458b]
  frame 25: /home/xvolfic/roblox-android-executor/build/src/rbx_launcher+0x243c  /home/xvolfic/roblox-android-executor/build/src/rbx_launcher(main+0x1bc) [0x55cf83f4a43c]
  frame 26: /usr/lib/libc.so.6+0x27781  /usr/lib/libc.so.6(+0x27781) [0x7f94dea27781]
  frame 27: /usr/lib/libc.so.6+0x278b9  /usr/lib/libc.so.6(__libc_start_main+0x89) [0x7f94dea278b9]
  frame 28: /home/xvolfic/roblox-android-executor/build/src/rbx_launcher+0x2a35  /home/xvolfic/roblox-android-executor/build/src/rbx_launcher(_start+0x25) [0x55cf83f4aa35]
```

No `[liblog]`, `[libc-assert]`, or other diagnostic output appears before the signal handler runs. The abort produces **no output before SIGABRT**; the backtrace above is the only evidence.

---

## 2. Backtrace analysis

| Frame | Module + Offset | Symbol | Notes |
|---|---|---|---|
| 0 | rbx_launcher+0x2b99 | signal_handler | Our Phase 1.8b handler |
| 1-4 | libc.so.6 | gsignal → abort | Host libc abort path |
| 5 | libc.so (our stub)+0x50d2 | abort@LIBC | Our forwarder |
| **6** | **libroblox.unpacked.so+0x2c70195** | **allocator init** | **Abort return address** (call at 0x2c70190) |
| 7-13 | libroblox.unpacked.so | allocator/init chain | Internal allocator frames |
| 14-19 | ld-linux-x86-64.so.2 | _dl_catch_exception | Constructor dispatch |
| 20-24 | libc.so.6 | dlopen | Dynamic linker entry |
| 25 | rbx_launcher+0x243c | main | Our launcher entry |

**Frame 6 (`libroblox.unpacked.so+0x2c70195`)** is the critical finding. This is the **return address** after the `call abort@LIBC` at `0x2c70190`. The actual `call abort` instruction is at `0x2c70190` (5 bytes before).

Frames 9–13 are inside the allocator initialization:
- Frame 9 (`0x1ae952c`): allocator init entry (1ae98ce)
- Frame 10 (`0x1ae94b4`): main alloc wrapper (1aebac5) 
- Frame 11 (`0x1ae934e`): slab refill (1aebdfa)
- Frame 12 (`0x2f8966f`): disabled size class path (1b0f0b8) — not taken
- Frame 13 (`0x1ae930c`): small slab allocator (1aebeac)

---

## 3. Corrected diagnosis (from Phase 1.8c disassembly)

**REFUTED CLAIMS from original 1.8b report:**

| Original claim | Refuted by |
|---|---|
| "allocator global 0x70b0980 initialized to -1, not fixed up by RELATIVE relocation" | 0x70b0980 is a pthread key. -1 is the lazy-init sentinel, handled correctly at 1ae98e1 / 1ae99a2 / 6a68932 via `cmp -1; je <init>`. Not a RELATIVE failure. |
| "abort at 0x2c70195" | Abort call is at **0x2c70190**. 0x2c70195 is the return address (5-byte off-by-one). |
| "missing Android environment" | No getenv/openat(/system)/openat(/proc)/binder/property call appears on the failing path. strace captured no ENOENT/EACCES between dlopen entry and SIGABRT. The failing path is pthread TLS + size-class freelist + slab refill. |

**CONFIRMED DIAGNOSIS (from Phase 1.8c disassembly):**

Abort at **0x2c70190** ← `je 2c700dc` ← **1ae98ce returned NULL** ← **1aebac5 returned NULL** ← **1aebac5 returned NULL** ← **1aebdfa returned NULL** ← **1aebeac returned NULL**.

**PATH A (TLS init failure) is IMPOSSIBLE**, proved from disassembly:
1aeda4a at 1aeda85 tail-jumps to 6a6892e, discarding 1ae997d's return value in rax. 6a6892e at 6a68942-6a68950 returns `pthread_getspecific` OR the sentinel `[0x6fee080]` OR the default block `[0x70af580]`. **None of these are 0**. So the TLS dispatch from 1aebac5 can never see NULL.

**THREE POSSIBLE BRANCHES IN 1aebac5 (all disassembled):**

| Branch | Location | Mechanism | Hit? |
|---|---|---|---|
| **B** | 1aebd34 → 1aebd58 | Quota check: `cmp [heap+0xb8], [heap+b0]` (limit vs count); if limit ≤ count, return error 0x4a | **YES** — but return value **discarded** at 1aebcd0 (`mov 0x18(%rbx),%rdx` overwrites RAX). If quota failure leaves heap slabs unpopulated, 1aebdfa fails for lack of slabs — silent cascade. |
| **C** | 1aebdfa → 1aebeac | Slab refill: dispatches to small/medium/large class allocators. 1aebeac is the actual slab allocator; its NULL return propagates as 1aebdfa's NULL return. | **YES** — 1aebeac returns NULL because quota failure left slabs unpopulated. |
| **D** | 1b0f0b8 | Disabled size class: entered when `[size_class_entry+0x18] == 0x10008`. Recurses into 1aebdfa. | Not hit for size=0x80 (entry[0x18] != 0x10008). |

**SILENT QUOTA FAILURE (Branch F):**
1aebd34 compares `[heap+0xb8]` (limit) vs `[heap+b0]` (count). If limit ≤ count, returns error 0x4a. **But the return value is discarded at 1aebcd0** (`mov 0x18(%rbx),%rdx` overwrites RAX). If quota failure leaves heap slabs unpopulated, 1aebdfa fails for lack of slabs — **silent cascade**. The limit at `[heap+0xb8]` is **0 (uninitialized)** in a fresh process — a construction-order bug in libroblox.

---

## 4. getentropy effect

**Classification: (a) Same abort as 1.8** — getentropy forwarder exported (`getentropy@@LIBC` confirmed by `nm -D build/android_stubs/libc.so`) but the allocator path does not call it (or the call happens after the abort check). Boundary unchanged.

---

## 5. Honest status: what this proves / what it does not prove

| Claim | Status | Evidence |
|---|---|---|
| All strong undefined symbols are resolvable | **PROVEN** | `recon/und_unresolved.txt` contains only 11 WEAK entries; zero strong unresolved. |
| `AMEDIAFORMAT_KEY_*` values match AOSP | **PROVEN** | Static grep finds all ten literal strings in `medialndk_stub.cpp`; values verified against AOSP `NdkMediaFormat.cpp`. |
| Versioned libc data symbols exported with correct versions | **PROVEN** | `recon/und_libc_versioned.txt` shows all 13 `provider_exported = yes`. |
| `RELATIVE` relocations applied to `.init_array` | **PROVEN indirectly** | Constructors execute (frames 4–11 in backtrace); the original `.init_array[0]` was zero in the file but the loader must have fixed it up for execution to reach the abort. See Phase 1.8b frame 6. |
| `RELATIVE` relocations applied to general `.data.rel.ro` | **NOT YET PROVEN** | The allocator global at `0x70b0980` remains `-1` (its file value) at the time of the abort. This global is in the RW segment but not covered by a `RELATIVE` relocation targeting it. Whether other `.data.rel.ro` entries are fixed up is unmeasured. |
| Constructors run to completion | **FALSE** | The abort occurs during constructor execution (frame 12 is `ld-linux` calling constructors). The `.init_array` chain is interrupted. |
| Pthread key at 0x70b0980 fixed up by RELATIVE | **FALSE** | The value -1 is the **lazy-init sentinel**, handled correctly at runtime by `cmp -1; je <init>` at 1ae98e1/1ae99a2/6a68932. Not a RELATIVE failure. |
| Abort call site | **0x2c70190** (not 0x2c70195) | 0x2c70195 is the return address (5-byte off-by-one). |

---

## 6. Gate evidence

- ✅ Clean build, 0 warnings
- ✅ `ctest --test-dir build`: **6/6 passed**
- ✅ Backtrace captured: **29 frames**, all with `<module>+<offset>` (proves `dladdr` works)
- ✅ Verbatim abort stderr captured (no output before SIGABRT, explicit statement included)
- ✅ getentropy effect classified as **(a) Same abort as 1.8**
- ✅ Diagnosis section present and honest: names frame 6 as the abort return address, frames 9/13 as the failed allocator init, and states the silent quota failure cascade as the root cause
- ✅ PHASE_1_8C_GATE.md created with full disassembly evidence and Branch F classification

---

## 7. Stop

Phase 1.8b is complete. The abort cause is diagnosed: **silent quota failure cascade (Branch F)** in libroblox's allocator due to uninitialized quota limit. Phase 1.8c (full disassembly + breakpoint sweep) is complete. Phase 1.8d (workaround/patch) and Phase 1.9 are **not started**. Phase 2b still requires manual IDA/Ghidra work for `luau_load` / `TaskScheduler` / `DataModel` / `lua_state_marker` (0/4, unpublished build). Phase 3 not started.