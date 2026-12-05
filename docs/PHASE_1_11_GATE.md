# Phase 1.11 — Thread-7 `ExceptionCheck` proxy recursion

**Status:** builder observation complete; verifier rerun pending.
**Verdict (builder):** `thread-7-loop-fixed` — observation only, pending verifier rerun.
**Classification:** `thread-7-loop-fixed`; next wall class `main-thread-wall`.

This document is the builder record for Phase 1.11. It is not a PASSED stamp;
§11 is intentionally left for the verifier.

---

## 1. Provenance

Repository: `/var/home/xvolfic/roblox-android-executor`

```text
$ git log --oneline -3
9df1ca2 1.10: Android app-lifecycle driver; NEXT-WALL=startup-crashed
9a62abb 1.9: Android JNI capability surface; class-loader HardAssert cleared, NEXT-WALL=other
e5f7508 1.8rst evidence: Track A ABI audit (7 settled, jmp_buf BLOCKED), Track B=B2, 1.9 kickoff
```

The 1.11 work is layered on top of the 1.10 evidence commit `9df1ca2`. The
protected commits `f5b221e`, `a6ea6ae`, `e5f7508`, `9a62abb`, and `9df1ca2`
were not amended or rewritten.

Target library:

```text
recon/tmp/lib/x86_64/libroblox.unpacked.so
sha256 8711043e42fcd1380d681fecd3719488f9164aaece18b82f78460dc8cdc07a9b
size   132311248 bytes
```

Builder binary and stub hashes:

```text
a31ebe9350b7917a932a6ac996f2823455f937707c204126f8d8564e5d47affc  build/src/rbx_launcher
f05136b0151dcc7e74894dbc78aea552d47e0868a5f93d5128afc0287349a7d9  build/android_stubs/libc.so
```

The launcher hash changed from 1.10 (`5e6781a5…`) because the shim fix in §3
is linked into `rbx_launcher`. The stub libc hash is unchanged.

---

## 2. Discovery (all pasted before any code change)

Full disassembly is stored in `recon/logs/disasm_1_11.txt`. The relevant
addresses are **not** exported symbols; `nm -D` only resolves the nearest
exported `Java_*`/`JNI_OnLoad` anchors. Local labels below are `JNI_OnLoad`
offsets exactly as printed by `objdump`.

```text
=== 1_11 NM-ANCHORS
$ nm -D --defined-only libroblox.unpacked.so | sort | grep -E 'JNI_OnLoad|InputTrace'
0000000001b121f0 T Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX
0000000001fa85ad T JNI_OnLoad@@LIBROBLOX
```

`JNI_OnLoad` is therefore `0x1fa85ad`; `0x1fa9f74` is `JNI_OnLoad+0x19c7`,
`0x1fa90eb` is `JNI_OnLoad+0xb3e`, `0x1fa9e02` is `JNI_OnLoad+0x1855`.

> **Note (1.11b addendum):** the Exception family reads/writes the file-scope
> `thread_local jthrowable g_pending_exception` declared at `jni_shim.cpp:38`.
> A body-local grep for `thread_local` does not see it. Confirmed coherent:
> ThrowNew writes, ExceptionCheck reads, ExceptionOccurred returns, ExceptionClear zeros.

### 2.1 The branch body at `0x1fa9f74`

```text
=== 1_11 LOOP 1fa9f40..1faa070
 1fa9f74: 55                    push   %rbp
 1fa9f75: 48 89 e5              mov    %rsp,%rbp
 1fa9f78: 41 56                 push   %r14
 1fa9f7a: 53                    push   %rbx
 1fa9f7b: 48 81 ec c0 00 00 00  sub    $0xc0,%rsp
 1fa9f82: 4c 8b 35 77 c6 04 05  mov    0x504c677(%rip),%r14
 1fa9f89: 49 8b 06              mov    (%r14),%rax
 1fa9f8c: 48 89 45 e8           mov    %rax,-0x18(%rbp)
 1fa9f90: 48 8d bd 40 ff ff ff  lea    -0xc0(%rbp),%rdi
 1fa9f97: 31 f6                 xor    %esi,%esi
 1fa9f99: 31 d2                 xor    %edx,%edx
 1fa9f9b: e8 90 fe c5 00        call   2c09e30
 1fa9fa0: 84 c0                 test   %al,%al
 1fa9fa2: 74 5c                 je     1faa000
 ...
 1faa000: e8 db a1 b4 ff        call   1af41e0
 1faa005: 48 8b 58 18           mov    0x18(%rax),%rbx
 1faa009: e8 e2 fd ff ff        call   1fa9df0
 1faa00e: 48 8b 00              mov    (%rax),%rax
 1faa011: 48 89 df              mov    %rbx,%rdi
 1faa014: ff 90 20 07 00 00     call   *0x720(%rax)
 1faa01a: 49 8b 0e              mov    (%r14),%rcx
 1faa01d: 48 3b 4d e8           cmp    -0x18(%rbp),%rcx
 1faa021: 75 0c                 jne    1faa02f
 1faa023: 48 81 c4 c0 00 00 00  add    $0xc0,%rsp
 1faa02a: 5b                    pop    %rbx
 1faa02b: 41 5e                 pop    %r14
 1faa02d: 5d                    pop    %rbp
 1faa02e: c3                    ret
 1faa02f: e8 7c 70 b1 04        call   6ac10b0 <__stack_chk_fail@plt>
```

The decisive observation is at `1faa014`–`1faa01a`: the return value of the
slot-228 call is **not tested**. After the call the code goes straight to the
stack-canary check and `ret`. The only branch in the function is
`test %al,%al; je 1faa000` at `1fa9fa0`.

### 2.2 `0x2c09e30` — the predicate

```text
=== 1_11 2c09e30 full
 2c09e30: 55                    push   %rbp
 2c09e31: 48 89 e5              mov    %rsp,%rbp
 2c09e34: 41 56                 push   %r14
 2c09e36: 53                    push   %rbx
 2c09e37: 48 89 d3              mov    %rdx,%rbx
 2c09e3a: 49 89 f6              mov    %rsi,%r14
 2c09e3d: 31 ff                 xor    %edi,%edi
 2c09e3f: e8 ac 94 ff ff        call   2c032f0
 2c09e44: 31 ff                 xor    %edi,%edi
 2c09e46: e8 a5 94 ff ff        call   2c032f0
 2c09e4b: 48 8b 08              mov    (%rax),%rcx
 2c09e4e: 48 8b 41 28           mov    0x28(%rcx),%rax
 2c09e52: 48 85 c0              test   %rax,%rax
 2c09e55: 74 18                 je     2c09e6f
 2c09e57: 4d 85 f6              test   %r14,%r14
 2c09e5a: 74 03                 je     2c09e5f
 2c09e5c: 49 89 06              mov    %rax,(%r14)
 2c09e5f: 48 85 db              test   %rbx,%rbx
 2c09e62: 74 0b                 je     2c09e6f
 2c09e64: 48 8b 51 28           mov    0x28(%rcx),%rdx
 2c09e68: 48 03 51 30           add    0x30(%rcx),%rdx
 2c09e6c: 48 89 13              mov    %rdx,(%rbx)
 2c09e6f: 48 85 c0              test   %rax,%rax
 2c09e72: 0f 95 c0              setne  %al
 2c09e75: 5b                    pop    %rbx
 2c09e76: 41 5e                 pop    %r14
 2c09e78: 5d                    pop    %rbp
 2c09e79: c3                    ret
```

`al = (*(2c032f0(0))->0x28 != 0)`. The two out-parameters are the address and
size of the object at `+0x28`/`+0x30`.

### 2.3 `0x2c032f0` — the thread-local runtime

```text
=== 1_11 2c032f0 full
 2c032fd: 8b 05 c1 0c 4d 04     mov    0x44d0cc1(%rip),%eax        # 70d3fc4
 2c03303: 83 f8 02              cmp    $0x2,%eax
 2c03306: 74 54                 je     2c0335c
 ...
 2c0331d: 48 8d 3d a4 0c 4d 04  lea    0x44d0ca4(%rip),%rdi        # 70d3fc8
 2c03324: 48 8d 35 05 3f 01 00  lea    0x13f05(%rip),%rsi        # 2c17230
 2c0332b: e8 e0 c4 eb 03        call   6abf810 <pthread_key_create@plt>
 ...
 2c0335c: 8b 3d 66 0c 4d 04     mov    0x44d0c66(%rip),%edi        # 70d3fc8
 2c03362: e8 19 c5 eb 03        call   6abf880 <pthread_getspecific@plt>
 2c03367: 48 3d 00 7e 00 00     cmp    $0x7e00,%rax
 ...
 2c033bb: 49 83 c6 20           add    $0x20,%r14
 2c033bf: 4c 89 f0              mov    %r14,%rax
 ...
 2c033cc: c3                    ret
```

One `pthread_key_create` at `0x70d3fc8`, sentinel `0x7e00`, per-thread block at
`+0x20`. This is the library's TLS runtime, not the host's JNIEnv.

### 2.4 The three TLS accessors and the env installer

```text
=== 1_11 1af41e0..1af4260
 1af41e0: 55                    push   %rbp
 1af41e1: 48 89 e5              mov    %rsp,%rbp
 1af41e4: 48 8d 3d bd d4 50 05  lea    0x550d4bd(%rip),%rdi        # 70016a8
 1af41eb: e8 f0 bd 17 01        call   2c6ffe0
 1af41f0: 5d                    pop    %rbp
 1af41f1: c3                    ret

=== 1_11 1fa9df0
 1fa9df0: 55                    push   %rbp
 1fa9df1: 48 89 e5              mov    %rsp,%rbp
 1fa9df4: 48 8d 3d cd 78 05 05  lea    0x50578cd(%rip),%rdi        # 70016c8
 1fa9dfb: e8 e0 61 cc 00        call   2c6ffe0
 1fa9e00: 5d                    pop    %rbp
 1fa9e01: c3                    ret

=== 1_11 1fa9dd0
 1fa9dd0: 55                    push   %rbp
 1fa9dd1: 48 89 e5              mov    %rsp,%rbp
 1fa9dd4: 48 8d 3d 0d 79 05 05  lea    0x505790d(%rip),%rdi        # 70016e8
 1fa9ddb: e8 00 62 cc 00        call   2c6ffe0
 1fa9de0: 5d                    pop    %rbp
 1fa9de1: c3                    ret
```

`0x2c6ffe0` is the TLS block getter (`pthread_getspecific` on the key at
`0x70f0f18`, allocating on miss). So:

| TLS descriptor | meaning |
|---|---|
| `0x70016a8` | object whose `+0x18` is passed as the `rdi` argument to the delegating `ExceptionCheck` |
| `0x70016c8` | the **saved original JNI function table** |
| `0x70016e8` | the per-thread **proxy JNI function table** |

The installer `0x1fa90eb`:

```text
=== 1_11 builder 1fa90eb..1fa9170
 1fa90f5: 48 89 fb              mov    %rdi,%rbx
 1fa90f8: e8 d3 0c 00 00        call   1fa9dd0
 1fa90fd: 48 85 db              test   %rbx,%rbx
 1fa9100: 0f 84 ba 0c 00 00     je     1fa9dc0
 1fa9106: 49 89 c6              mov    %rax,%r14
 1fa9109: 4c 8b 3b              mov    (%rbx),%r15
 1fa910c: 49 39 c7              cmp    %rax,%r15
 1fa910f: 0f 84 ab 0c 00 00     je     1fa9dc0
 1fa9115: e8 d6 0c 00 00        call   1fa9df0
 1fa911a: 4c 89 38              mov    %r15,(%rax)
 1fa911d: e8 ce 0c 00 00        call   1fa9df0
 1fa9122: 48 8b 00              mov    (%rax),%rax
 1fa9125: 48 8b 00              mov    (%rax),%rax
 1fa9128: 49 89 06              mov    %rax,(%r14)
 ...
 1fa9d77: 48 8d 05 f6 01 00 00  lea    0x1f6(%rip),%rax        # 1fa9f74
 1fa9d7e: 49 89 86 20 07 00 00  mov    %rax,0x720(%r14)
 ...
 1fa9dbd: 4c 89 33              mov    %r14,(%rbx)
```

In words:

1. `r14` = this thread's proxy table (TLS `0x70016e8`).
2. `r15` = `*rbx`, the current `env->functions` (or table slot) passed by the caller.
3. If `r15 == r14`, the proxy is already installed; return.
4. Otherwise save `r15` into TLS `0x70016c8` as the “original” table.
5. Copy the first four slots from the original into the proxy, then fill
   `0x20..0x740` with the library's wrappers.
6. Set proxy slot `0x720` (JNI slot 228, `ExceptionCheck`) to `0x1fa9f74`.
7. Publish the proxy with `*rbx = r14`.

The wrapper `0x1fa9f74` delegates to `*(TLS 0x70016c8) + 0x720`. That is only
correct if each thread saved its **own** original table.

### 2.5 How `GetEnv` is reached

```text
=== 1_11 JNI_OnLoad 1fa85ad..1fa8660
 1fa85d7: 48 8d 7d b0           lea    -0x50(%rbp),%rdi
 1fa85db: e8 9a 0a 00 00        call   1fa907a
 ...
=== 1_11 get_env 1fa907a..1fa90df
 1fa908e: 48 8b 3d cb 0e 79 05  mov    0x5790ecb(%rip),%rdi        # 7739f60
 1fa9095: 48 85 ff              test   %rdi,%rdi
 1fa9098: 74 4a                 je     1fa90e4
 1fa909a: 48 8b 07              mov    (%rdi),%rax
 1fa909d: 48 89 de              mov    %rbx,%rsi
 1fa90a0: ba 06 00 01 00        mov    $0x10006,%edx
 1fa90a5: ff 50 30              call   *0x30(%rax)          # vm->GetEnv(out, JNI_VERSION_1_6)
 1fa90a8: 83 f8 fe              cmp    $0xfffffffe,%eax     # JNI_EDETACHED
 1fa90ab: 75 22                 jne    1fa90cf
 ...
 1fa90cf: 48 8d 35 1e ed 28 fe  lea    -0x1d712e2(%rip),%rsi
 1fa90d6: 48 89 df              mov    %rbx,%rdi
 1fa90d9: 48 83 c4 08           add    $0x8,%rsp
 1fa90dd: 5b                    pop    %rbx
 1fa90de: 5d                    pop    %rbp
 1fa90df: e9 1e 0d 00 00        jmp    1fa9e02
```

The library uses `JavaVM::GetEnv` (slot `0x30`) and only takes the attach path
on `JNI_EDETACHED (-2)`. The host returned `JNI_OK` and the same
`&g_host_env` pointer to every thread before this fix.

### 2.6 Pre-fix proof of the cycle

```text
=== 1_11 TABLE-SLOT228
0x7fffaeec07a8:	0x00007ffff0b69f74	0x00007ffff5611808

=== 1_11 EXCCHECK-CALL
=== 1_11 SLOT228 #3 tid=7 table=0x7fffaeec0088 slot228=0x7ffff0b69f74 No symbol matches 0x7ffff0b69f74. rdi=0x40c348

=== 1_11 ENVWRITE tid=2 rip=0x7ffff0b69dc0 rel=0x1fa9dc0 new=0x7fffaeec0088
=== 1_11 ENVWRITE tid=7 rip=0x7ffff0b69dc0 rel=0x1fa9dc0 new=0x7fffafae0088

=== 1_11 LOOP-ENTER #3 tid=7 rsp=0x7fffad80cd58 ret=0x7ffff0b6a01a rel=0x1faa01a
=== 1_11 FAULT-ADDR = 0x7fffad00ef98 RSP = 0x7fffad00efa0 RBP = 0x7fffad00f070
=== 1_11 RIP = 0x7ffff0b69f9b RIP-BASE = 0x1fa9f9b
```

Thread 7's slot 228 was `0x1fa9f74` (the wrapper itself), and the wrapper's
return address on re-entry is `0x1faa01a` — the instruction immediately after
`call *0x720(%rax)`. The fault address is `rsp - 8`, the return-address push
of `call 2c09e30`.

Root cause: the shim's single global `JNIEnv_` (`g_host_env`) was returned by
`GetEnv`/`AttachCurrentThread` to every thread. Thread 2 installed its proxy
into `g_host_env.functions`; thread 7 then read thread 2's proxy as `r15`,
saved **that** into its own TLS `0x70016c8`, and its wrapper delegated to
thread 2's wrapper. The proxy chain never reached the host table.

---

## 3. Exception source and diff

`src/jni_shim/jni_shim.cpp` previously had:

```cpp
JNIEnv_ g_host_env;

jthrowable host_native_ExceptionOccurred(JNIEnv) { return nullptr; }
void host_native_ExceptionDescribe(JNIEnv) {}
void host_native_ExceptionClear(JNIEnv) {}

jboolean host_native_ExceptionCheck(JNIEnv) {
    return JNI_FALSE;
}
```

`host_native_ThrowNew` did not exist at all; JNI slots 13/14 (`Throw`,
`ThrowNew`) fell through to `host_native_Unimplemented`. There was no pending
exception state, so `ExceptionCheck` could never report a thrown exception and
`ExceptionOccurred` could never return one.

The full diff is in `recon/logs/diff_1_11.txt`. The substantive changes:

```cpp
JNIEnv_* host_env() {
    thread_local JNIEnv_ env = [] {
        JNIEnv_ e{};
        e.functions = &g_host_native;
        return e;
    }();
    return &env;
}

thread_local jthrowable g_pending_exception = nullptr;
constexpr uintptr_t kThrowableToken = 0x73000001ull;

jthrowable host_native_ExceptionOccurred(JNIEnv) {
    return g_pending_exception;
}
void host_native_ExceptionDescribe(JNIEnv) {
    // no Java throwable hierarchy yet; pending state is not cleared
}
void host_native_ExceptionClear(JNIEnv) {
    g_pending_exception = nullptr;
}
jint host_native_Throw(JNIEnv, jthrowable obj) {
    if (obj != nullptr) g_pending_exception = obj;
    return JNI_OK;
}
jint host_native_ThrowNew(JNIEnv, jclass, const char*) {
    g_pending_exception = reinterpret_cast<jthrowable>(kThrowableToken);
    return JNI_OK;
}
jboolean host_native_ExceptionCheck(JNIEnv) {
    return (g_pending_exception != nullptr) ? JNI_TRUE : JNI_FALSE;
}
```

and the three invoke hooks now publish `host_env()`:

```cpp
*penv = static_cast<void*>(host_env());
```

`JniState::g_env` is now `thread_local`, and `JniState::hostJavaVM()` ends
with `g_env = host_env();`.

Coherence check:

| Function | Before | After |
|---|---|---|
| `host_native_ThrowNew` | missing (unimplemented slot) | sets per-thread pending token |
| `host_native_Throw` | missing (unimplemented slot) | sets per-thread pending throwable |
| `host_native_ExceptionCheck` | always `JNI_FALSE` | true iff per-thread pending state |
| `host_native_ExceptionOccurred` | always `nullptr` | returns pending throwable |
| `host_native_ExceptionClear` | no-op | clears pending state |
| `host_native_ExceptionDescribe` | no-op | no-op, state preserved (no Java hierarchy yet) |

The pending state was **not exercised** in the 1.11 probe
(`HOST-THROW-CALLS = 0`, `HOST-THROWNEW-CALLS = 0`), so it is not the cause of
the new wall in §12. It is nonetheless the coherent JNI contract.

---

## 4. HttpClient identity

Thread 7 is named `HttpClient` by the library. It is created during
`nativeAppBridgeV2StartAppWithParams`:

```text
=== 1_11 PTHREAD-CREATE #11 tid=6 start=0x7ffff0ca00e5 rel=0x20e00e5 arg=0x7fffaf9d00e0
#0  0x00007fffeeb6c380 in pthread_create () from build/android_stubs/libc.so
#1  0x00007ffff0c78427 in ?? () from libroblox.unpacked.so   # $b+0x1c78427
#2  0x00007ffff0c78286 in ?? () from libroblox.unpacked.so   # $b+0x1c78286
#3  0x00007ffff0c780e2 in ?? () from libroblox.unpacked.so   # $b+0x1c780e2
#4  0x00007ffff0c77f75 in ?? () from libroblox.unpacked.so   # $b+0x1c77f75
```

The start routine at `$b+0x20e00e5` is a generic pthread trampoline, not the
HTTP logic itself:

```text
=== 1_11 thread7 start disasm 20e00c0..20e0160
 20e00e5: 55                    push   %rbp
 20e00e6: 48 89 e5              mov    %rsp,%rbp
 20e00e9: 41 56                 push   %r14
 20e00eb: 53                    push   %rbx
 20e00ec: 48 83 ec 10           sub    $0x10,%rsp
 20e00f0: 48 89 fb              mov    %rdi,%rbx
 ...
 20e0105: e8 36 50 b4 00        call   2c25140
 20e010a: 48 8b 33              mov    (%rbx),%rsi
 20e010d: 48 c7 03 00 00 00 00  movq   $0x0,(%rbx)
 20e0114: 8b 38                 mov    (%rax),%edi
 20e0116: e8 05 f7 9d 04        call   pthread_setspecific@plt
 20e011b: 48 8b 43 08           mov    0x8(%rbx),%rax
 20e011f: 48 8b 7b 18           mov    0x18(%rbx),%rdi
 20e0123: 48 03 7b 10           add    0x10(%rbx),%rdi
 20e0127: a8 01                 test   $0x1,%al
 20e0129: 74 08                 je     20e0133
 20e012b: 48 8b 0f              mov    (%rdi),%rcx
 20e012e: 48 8b 44 01 ff        mov    -0x1(%rcx,%rax,1),%rax
 20e0133: ff d0                 call   *%rax
```

It installs a `pthread_setspecific` key and invokes the callback in the
thread argument. `strings` confirms the `HttpClient` family is present
(`HttpClient::destroyed`, `HttpClientStatsReporter…`, etc.). Thread 7's
`Exception*` traffic before the fix was **zero** (`THREAD7-EXC-COUNT = 0`)
because the wrapper never reached the host table; after the fix it reaches
`host_native_ExceptionCheck` twice (§6).

---

## 5. Window stub

`src/android_stubs/android_stub.cpp` was **not modified**. `ANativeWindow_fromSurface`
still logs and returns `nullptr`:

```text
[stub] libandroid: ANativeWindow_fromSurface called
```

No `0x75000001` fake token or other `ANativeWindow` object was added, because
the post-fix crash is not at `ANativeWindow_fromSurface`. Per the 1.11 scope,
the fake window is deferred to 1.12.

---

## 6. Post-fix probe logs

Probe: `recon/logs/probe_1_11_verify.gdb`
Log: `recon/logs/probe_1_11_verify.log`

Per-thread env identity:

```text
=== 1_11V GETENV tid=1 outslot=0x7fffffffd380 env=0x7ffff79b3768 functions=0x7fffae2e1888
=== 1_11V GETENV tid=7 outslot=0x7fffad80ceb8 env=0x7fffad80e6a8 functions=0x7fffafae0088
```

Thread 7's wrapper entries and the delegating slot:

```text
=== 1_11V T7-LOOP #1 rsp=0x7fffad80ce38 ret=0x7ffff0b69e34 rel=0x1fa9e34 reentry=0
=== 1_11V T7-SLOT228 #1 table=0x40c360 slot=0x405770 rel=0x-7fffee7ba890 self=0
          ls::(anonymous namespace)::host_native_ExceptionCheck(JNIEnv_*)
=== 1_11V T7-LOOP #2 rsp=0x7fffad80ce18 ret=0x7ffff0b69e34 rel=0x1fa9e34 reentry=0
=== 1_11V T7-SLOT228 #2 table=0x40c360 slot=0x405770 rel=0x-7fffee7ba890 self=0
          ls::(anonymous namespace)::host_native_ExceptionCheck(JNIEnv_*)
```

`table=0x40c360` is the host `g_host_native`; `slot=0x405770` is
`host_native_ExceptionCheck`. `self=0` means slot 228 is no longer
`0x1fa9f74`. Thread 7 now reaches the host function:

```text
=== 1_11V HOST-EXCCHECK-CALLS = {1: 88, 2: 33, 7: 2}
=== 1_11V T7-LOOP-ENTRIES = 2 T7-REENTRIES = 0
=== 1_11V T7-SLOT228-CALLS = 2 T7-SLOT228-SELF = 0
```

The old recursion fingerprint is gone: no thread-7 frame at `0x1faa01a`, no
`RIP-BASE = 0x1fa9f9b`, no `FAULT-ADDR = rsp - 8`.

Pre-fix logs retained for comparison:

```text
recon/logs/probe_1_11_discovery.log   RIP-BASE = 0x1fa9f9b, FAULT-ADDR = rsp - 8
recon/logs/probe_1_11_exc.log         tid=7 slot228 = 0x1fa9f74
recon/logs/probe_1_11_table.log       TABLE-SLOT228 = 0x1fa9f74
recon/logs/probe_1_11_envwrite.log    tid=2 and tid=7 both write g_host_env.functions
```

---

## 7. Classification

```text
CLASSIFICATION = thread-7-loop-fixed
NEXT-WALL-CLASS = main-thread-wall
```

The Phase 1.11 loop objective is fixed: thread 7 `HttpClient` no longer
recurses through `ExceptionCheck`, and the host exception function is reached.
The app does not yet complete startup; it advances to a later wall on the
lifecycle thread named `Main` (§12). `thread-7-loop-persists-new-reason` and
`both-fixed` are both refuted.

---

## 8. H1 / H2 / H3 verdicts

The three exit hypotheses for the `1fa9f74` branch were:

- **H1:** the exit depends on `al` from `2c09e30` only.
- **H2:** it depends on the return value of the slot-228 `ExceptionCheck` call.
- **H3:** it depends on both.

| Hypothesis | Verdict | Evidence |
|---|---|---|
| **H1** — `al` from `2c09e30` controls the exit | **CONFIRMED** | `1fa9fa0: test %al,%al; 1fa9fa2: je 1faa000`; `2c09e30` returns `setne` of `*(tls+0x28)` |
| **H2** — the `ExceptionCheck` return controls the exit | **REFUTED** | `1faa014: call *0x720(%rax)` is followed directly by `1faa01a: mov (%r14),%rcx` (canary), then `ret`; the return is never tested |
| **H3** — both control the exit | **REFUTED** | only one branch exists, at `1fa9fa0`, and it tests `%al` from `2c09e30` |

The crash was not caused by `ExceptionCheck` returning the “wrong” boolean.
The wrapper calls slot 228 and unconditionally continues to its canary/`ret`.

### 8.1 Cause of the observed repetition

H1/H2/H3 only answer how the branch exits; they do not name the defect. The
confirmed cause is env/table identity, not exception state:

| Candidate cause | Verdict | Evidence |
|---|---|---|
| legitimate `2c09e30`-gated retry loop; no env defect | **REFUTED** | pre-fix thread-7 entries have return address `0x1faa01a`, i.e. each entry is a recursive call from the same wrapper, not a retry from a caller; `2c09e30` is called once per frame |
| incoherent host exception state keeps the wrapper calling `ExceptionCheck` | **REFUTED** | `HOST-THROW-CALLS = 0`, `HOST-THROWNEW-CALLS = 0`; `ExceptionCheck`'s return is not tested; coherent pending state alone cannot break a self-call |
| the shim's shared `JNIEnv_` makes a thread save another thread's proxy table as its “original”, so slot 228 self-delegates | **CONFIRMED** | pre-fix `slot228 = 0x1fa9f74`; after per-thread envs, `T7-SLOT228-SELF = 0`, `T7-REENTRIES = 0`, and thread 7 reaches `host_native_ExceptionCheck` |

The pending-exception work in §3 is still required for JNI coherence, but it is
not the cause of the loop and is not presented as the fix.

---

## 9. Fix scope

Changed files:

```text
src/jni_shim/jni_shim.cpp   +64 / -15
src/jni_shim/jni_shim.h     +1 / -1
```

What changed:

1. `JNIEnv_` is now per-thread (`host_env()` with `thread_local`), and
   `GetEnv`/`AttachCurrentThread`/`AttachCurrentThreadAsDaemon` publish that
   thread's wrapper. `JniState::g_env` is `thread_local`.
2. Per-thread pending-exception state and the `Throw`/`ThrowNew` slots, so the
   §3 exception contract is coherent.

What did **not** change:

- No EGL/GLES calls.
- No `jmp_buf` work.
- No media (`AMediaCodec`/`AMediaExtractor`) or binder work.
- No `ANativeWindow` fake token.
- No real ART/DEX, no Lua/DataModel signatures, no Phase 2b work.
- `src/android_stubs/android_stub.cpp` is untouched.

The fix is one root-cause change (thread-local env identity) plus the required
exception-state coherence; it is not a retry/timeout workaround.

---

## 10. Build and tests

Build (`cmake --build build -j$(nproc)`):

```text
[ 94%] Linking CXX static library libjni_shim.a
[ 94%] Built target jni_shim
[ 97%] Linking CXX executable rbx_launcher
[100%] Built target rbx_launcher
```

Default launcher path (no `--drive-app*` flag):

```text
$ LD_LIBRARY_PATH=build/android_stubs ./build/src/rbx_launcher --lib recon/tmp/lib/x86_64/libroblox.unpacked.so
[liblog] D JNIMain: TelemetryProtocol::setProcessTimeOverride: 0
exit=0
```

Full suite (`recon/logs/ctest_1_11.log`):

```text
5/6 Test #5: unpack_relocs_test ...............   Passed    6.10 sec
6/6 Test #6: flags_check ......................   Passed    0.25 sec

100% tests passed out of 6
```

The app-lifecycle probes intentionally fault the library and are not CTest
cases; the count remains 6.

---

## 11. Verifier rerun (must be completed by the verifier)

- [ ] `git rev-parse HEAD` is the 1.11 evidence commit (the commit containing
      this document).
- [ ] `sha256sum build/src/rbx_launcher` is
      `a31ebe9350b7917a932a6ac996f2823455f937707c204126f8d8564e5d47affc`.
- [ ] `sha256sum build/android_stubs/libc.so` is
      `f05136b0151dcc7e74894dbc78aea552d47e0868a5f93d5128afc0287349a7d9`.
- [ ] `ctest --test-dir build --output-on-failure` prints
      `100% tests passed out of 6`.
- [ ] `gdb -q -batch -x recon/logs/probe_1_11_verify.gdb build/src/rbx_launcher`
      reproduces:
      - `T7-LOOP-ENTRIES = 2`, `T7-REENTRIES = 0`
      - `T7-SLOT228-SELF = 0`
      - `HOST-EXCCHECK-CALLS` includes `7: 2`
      - `RIP-BASE = 0x242cc9c` with `R14 = 0x0` (the next wall)
- [ ] The verifier confirms the old fingerprint is absent: no
      `RIP-BASE = 0x1fa9f9b` and no `FAULT-ADDR = rsp - 8` on thread 7.
- [ ] The verifier accepts `CLASSIFICATION = thread-7-loop-fixed` and
      `NEXT-WALL-CLASS = main-thread-wall`; 1.12 is not pre-written by the
      builder.

The builder leaves this section unchecked and does **not** stamp PASSED.

---

## 12. Main-thread status

After the fix the lifecycle thread named `Main` reaches the next wall:

```text
Thread 2 "Main" received signal SIGSEGV, Segmentation fault.
=== 1_11V STOP-SIGNAL = 11
=== 1_11V FAULT-ADDR = 0x140 RSP = 0x7fffae00e590 RBP = 0x7fffae00e870 R14 = 0x0
=== 1_11V RIP = 0x7ffff0fecc9c RIP-BASE = 0x242cc9c
```

Disassembly at the fault (gdb `RIP-WINDOW`, exactly as logged):

```text
=== 1_11V RIP-WINDOW
   0x7ffff0fecc90:	adc    $0xfe0e6f5c,%eax
   0x7ffff0fecc95:	xor    %eax,%eax
   0x7ffff0fecc97:	call   0x7ffff0cafbed
=> 0x7ffff0fecc9c:	cmpl   $0x0,0x140(%r14)
   0x7ffff0fecca4:	jne    0x7ffff0fece01
   0x7ffff0feccaa:	lea    -0x188(%rbp),%r12
```

The same bytes from `objdump` (`recon/logs/disasm_1_11.txt`):

```text
=== 1_11 new wall 242cc9c..242cca4
000000000242cc9c <Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2StartAppWithParams@@LIBROBLOX+0x5e5de>:
 242cc9c:	41 83 be 40 01 00 00 	cmpl   $0x0,0x140(%r14)
 242cca3:	00
```

`r14 = 0`, so the `0x140(%r14)` access faults at address `0x140`. The call
chain is:

```text
=== 1_11V BT
#0  0x00007ffff0fecc9c in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#1  0x00007ffff0fecadc in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#2  0x00007ffff183a4c0 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#3  0x00007ffff0ba04ae in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#4  0x00007ffff0ba0327 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#5  0x00007ffff0ba01e8 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
```

Subtracting `$b = 0x7fffeebc0000`, the frames are `0x242cc9c`,
`0x242cadc`, `0x2c7a4c0`, `0x1fe04ae`, `0x1fe0327`, `0x1fe01e8`.

This is the app's lifecycle `Main` thread (gdb id 2, created during the
driver), not the process main thread (gdb id 1, parked in `syscall`). The
`ANativeWindow_fromSurface` stub was called earlier in the same
`V2StartAppWithParams` step but is not the fault site. The fault is a null
object-member access, not stack exhaustion and not a JNI table cycle.

---

## 13. Next wall for 1.12

```text
NEXT-WALL-CLASS = main-thread-wall
NEXT-WALL-SITE  = $b + 0x242cc9c  (cmpl $0x0,0x140(%r14); r14 = 0)
NEXT-WALL-CALLER = $b + 0x242cadc
```

The lifecycle `Main` thread reaches `V2StartAppWithParams`, passes
`ANativeWindow_fromSurface`, and then dereferences a null `r14` at `+0x140`.
1.12 should:

1. Identify the factory/accessor that is supposed to populate `r14` before
   `0x242cc9c` (trace `r14` at the enclosing function entry and at the call
   into `0x242cc9c`).
2. Determine whether the null is a consequence of the still-null
   `ANativeWindow`/missing surface, a JNI mock returning `nullptr`, or a failed
   initialization step. Do not add EGL/GLES yet.
3. If the null is directly the null surface, implement the fake
   `ANativeWindow` token (`0x75000001` family) as the first 1.12 change;
   otherwise leave the window stub alone and fix the actual null producer.

`HOST-THROW-CALLS = 0` and `HOST-THROWNEW-CALLS = 0` show the pending-exception
change did not cause this wall.

---

## 14. What was NOT attempted

| Area | Verdict | Reason |
|---|---|---|
| `ANativeWindow` fake token / real surface | NOT ATTEMPTED | post-fix crash is not at `ANativeWindow_fromSurface`; deferred to 1.12 |
| EGL / GLES context or surface | NOT ATTEMPTED | out of 1.11 scope (hard stop) |
| `jmp_buf` cross-boundary | NOT ATTEMPTED | remains BLOCKED (bionic 88 B vs glibc 200 B) |
| Media (`AMediaCodec_*`, `AMediaExtractor_*`) | NOT ATTEMPTED | out of scope (hard stop) |
| libbinder / `IPCThreadState` | NOT ATTEMPTED | out of scope (hard stop) |
| Real ART / DEX parsing / DEX execution | NOT ATTEMPTED | Phase 2/3 concern |
| Real `/system/lib64` `.so` loading | NOT ATTEMPTED | not needed for this wall |
| Lua/DataModel/TaskScheduler signatures | NOT ATTEMPTED | Phase 2b is not started |
| Fix for the `r14 = 0` Main-thread wall | NOT ATTEMPTED | this is the 1.12 entry point, not 1.11 |
| Changes to `android_stub.cpp` | NOT ATTEMPTED | no window work in 1.11 |

The guarded/default launcher path is unchanged: without `--drive-app*`, the
launcher performs only `JNI_OnLoad` and exits 0.
