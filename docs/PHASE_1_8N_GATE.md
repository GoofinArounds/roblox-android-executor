# Phase 1.8n Gate: NULL indirect call at `rip=0x0` from `JNI_OnLoad`

**Outcome: FIXED — classification `H1-CONFIRMED`.** The builder does not stamp
PASSED; the verifier reprobe is pasted in §8 and the verifier's sign-off is the
gate decision.

One-line result: `JNI_OnLoad` reached `1faa014: call *0x720(%rax)` with
`rax = BASE + 0x7739f08` (libroblox's own `JNIInvokeInterface_`) and slot 228
(`ExceptionCheck`, offset `0x720`) equal to `0`. The slot was NULL because the
host `GetEnv` dispatched to `host_invoke_GetJavaVM` (the vendored
`JNIInvokeInterface_` used three `jint` reserved fields plus an extra
`GetJavaVM`, moving the real `GetEnv` from `0x30` to `0x28`), so the library
received the `JavaVM*` as its `JNIEnv`. The fix makes the shim ABI-correct: real
`JNIInvokeInterface_` layout, a C++ `_JNIEnv` wrapper, and a 233-slot
`JNINativeInterface_` with slot 228 populated.

---

## 0. Scope, hypotheses, and stop condition

- **Scope:** Phase 1.8n only. Phase 1.9 and Phase 2b are **not** started. Phase 2b
  remains blocked on the manual IDA/Ghidra signatures for `luau_load`,
  `TaskScheduler`, `DataModel`, and `lua_state_marker` on build `2.748.1527`
  (0/4 identified).
- **H1:** a NULL JNI function-pointer slot was left by `src/jni_shim/**`.
- **H2:** the launcher failed to populate a pre-`dlopen` global.
- **H3:** a weak relocation resolved to NULL.
- **OTHER:** none of H1–H3.
- **Stop condition:** the gate stops after the fix, `100% tests passed out of 6`
  inside `rbx-dev`, and the verifier reprobe.

Every static address cited below appears in the pasted `objdump`/`readelf`/`nm`
evidence in the same section. Runtime addresses printed by gdb are `BASE + file
vaddr`; `BASE` is the value printed by `=== 1_8n BASE`, and the arithmetic is
shown in §3. Launcher addresses (`0x40xxxx`) are absolute because the launcher is
a non-PIE `EXEC` (see §3).

---

## 1. Pre-run provenance and build provenance

The packed library is the published APK member, and the derived image matches the
manifest.

```text
$ sha256sum recon/tmp/lib/x86_64/libroblox.so
ca6822c705888047e066bb9cfbb883cf316cc75a324680aff0cbd2b554771ab4  recon/tmp/lib/x86_64/libroblox.so

$ sha256sum recon/tmp/lib/x86_64/libroblox.unpacked.so
8711043e42fcd1380d681fecd3719488f9164aaece18b82f78460dc8cdc07a9b  recon/tmp/lib/x86_64/libroblox.unpacked.so
```

Manifest values (`versions/ca6822c7...71ab4.json`):

```text
hash                          = com.roblox.client 2.748.1527/22294
libroblox_sha256              = ca6822c705888047e066bb9cfbb883cf316cc75a324680aff0cbd2b554771ab4
reloc_repack.format           = APS2
reloc_repack.source_tag       = DT_ANDROID_RELA
reloc_repack.relocation_count = 584638
reloc_repack.repack_byte_identical = true
reloc_repack.repack_sha256    = 0f1aae2ce10cc053eb4504e6ae697488341eebd9e7b16790f5d068800b698a42
reloc_repack.derived.path     = recon/tmp/lib/x86_64/libroblox.unpacked.so
reloc_repack.derived.sha256   = 8711043e42fcd1380d681fecd3719488f9164aaece18b82f78460dc8cdc07a9b
```

Clean build inside `rbx-dev` (the fix compiled without errors):

```text
$ cmake --build build --clean-first
[  2%] Building CXX object src/binder_shim/CMakeFiles/binder_shim.dir/binder_shim.cpp.o
[  5%] Linking CXX static library libbinder_shim.a
[  5%] Built target binder_shim
[  7%] Building CXX object src/linker_shim/CMakeFiles/linker_shim.dir/linker_shim.cpp.o
[ 10%] Linking CXX static library liblinker_shim.a
[ 10%] Built target linker_shim
...
[ 12%] Building CXX object src/jni_shim/CMakeFiles/jni_shim.dir/jni_shim.cpp.o
[ 15%] Linking CXX static library libjni_shim.a
[ 15%] Built target jni_shim
[ 17%] Building CXX object src/CMakeFiles/rbx_launcher.dir/loader/main.cpp.o
[ 20%] Linking CXX executable rbx_launcher
[ 20%] Built target rbx_launcher
...
[ 92%] Building CXX object src/offsets/CMakeFiles/rbx_offsets_core.dir/rbxoffsets_client.cpp.o
[ 94%] Linking CXX static library librbx_offsets_core.a
[ 94%] Built target rbx_offsets_core
[ 97%] Building CXX object src/offsets/CMakeFiles/dump_offsets.dir/dump_offsets.cpp.o
[100%] Linking CXX executable dump_offsets
[100%] Built target dump_offsets
```

Full log: `recon/logs/build_1_8n.log`.

Tests inside `rbx-dev`:

```text
Test project /var/home/xvolfic/roblox-android-executor/build
    Start 1: extract_recon_selftest
1/6 Test #1: extract_recon_selftest ...........   Passed    0.21 sec
    Start 2: launcher_smoke_test
2/6 Test #2: launcher_smoke_test ..............   Passed    1.09 sec
    Start 3: offset_dumper_smoke_test
3/6 Test #3: offset_dumper_smoke_test .........   Passed    0.34 sec
    Start 4: gles_stub_test
4/6 Test #4: gles_stub_test ...................   Passed    0.20 sec
    Start 5: unpack_relocs_test
5/6 Test #5: unpack_relocs_test ...............   Passed    6.77 sec
    Start 6: flags_check
6/6 Test #6: flags_check ......................   Passed    0.47 sec

100% tests passed out of 6

Total Test time (real) =   9.08 sec
```

Full log: `recon/logs/ctest_1_8n.log`. The evidence logs are not excluded by
`.gitignore` (the `!recon/logs/*.log` allow-rule landed in Phase 1.8j) and are
committed with this gate:

```text
$ git check-ignore -q <file>  # 0 = ignored, 1 = not ignored
recon/logs/probe_1_8n.gdb: NOT IGNORED
recon/logs/probe_1_8n.log: NOT IGNORED
recon/logs/probe_1_8n_after.gdb: NOT IGNORED
recon/logs/probe_1_8n_after.log: NOT IGNORED
recon/logs/build_1_8n.log: NOT IGNORED
recon/logs/ctest_1_8n.log: NOT IGNORED
```

---

## 2. Probe design: full script and pre-fix log

The primary probe is `recon/logs/probe_1_8n.gdb`. It catches the load of
`libroblox.unpacked.so`, computes the runtime base from the exported anchor
`Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent`
(file vaddr `0x1b121f0`), and prints `=== 1_8n BASE` **before** `continue` (the
1.8m defect). It then marks:

| Offset | Purpose |
|---|---|
| `1fa904d` | after the library installs its `JNIInvokeInterface_` into the JavaVM |
| `6a3dddb` | the library's `GetEnv` wrapper dispatches through the saved host table at offset `0x30` |
| `0x402e40` | the wrong target, `host_invoke_GetJavaVM` (pre-fix launcher) |
| `1fa9e2e` | slot-228 call site A |
| `1faa014` | slot-228 call site B, the crashing `call *0x720(%rax)` |

Full script:

```gdb
set pagination off
set confirm off
set width 0
set debuginfod enabled off
set breakpoint pending on
set env LD_LIBRARY_PATH=build/android_stubs
handle SIGSEGV stop print nopass
handle SIGABRT stop print nopass

catch load libroblox.unpacked
run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so

# $b is the runtime load base. The exported anchor is at file vaddr 0x1b121f0.
# Printed BEFORE continue so runtime_rip - $b is always computable (1.8m defect).
set $b = (unsigned long)&Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent - 0x1b121f0
printf "=== 1_8n BASE = 0x%lx\n", $b

# (1) The library installs its own JNIInvokeInterface_ into the JavaVM. The
#     original host invoke table is saved at file vaddr 0x7739f48.
break *($b+0x1fa904d)
commands
  silent
  printf "=== 1_8n WRAPPER-INSTALL vm=0x%lx installed_functions=0x%lx file=0x%lx\n", $rbx, *(unsigned long*)$rbx, *(unsigned long*)$rbx - $b
  printf "=== 1_8n WRAPPER-INSTALL saved_host_invoke[0x7739f48]=0x%lx\n", *(unsigned long*)($b+0x7739f48)
  continue
end

# (2) The library's GetEnv wrapper dispatches through the saved host invoke
#     table at byte offset 0x30.
break *($b+0x6a3dddb)
commands
  silent
  printf "=== 1_8n LIB-GETENV-DISPATCH host_invoke=0x%lx slot30=0x%lx vm=0x%lx penv=0x%lx\n", $rax, *(unsigned long*)($rax+0x30), $r15, $rbx
  continue
end

# (3) Wrong dispatch target: host_invoke_GetJavaVM, not host_invoke_GetEnv.
break *0x402e40
commands
  silent
  printf "=== 1_8n WRONG-DISPATCH host_invoke_GetJavaVM rdi(vm)=0x%lx rsi(penv)=0x%lx\n", $rdi, $rsi
  bt 4
  continue
end

# (4) The JNIEnv slot-228 call site that crashes when the slot is NULL.
break *($b+0x1fa9e2e)
commands
  silent
  printf "=== 1_8n SLOT228-SITE-A rax(table)=0x%lx rax-BASE=0x%lx slot720=0x%lx rdi(env)=0x%lx\n", $rax, $rax - $b, *(unsigned long*)($rax+0x720), $rdi
  continue
end
break *($b+0x1faa014)
commands
  silent
  printf "=== 1_8n SLOT228-SITE-B rax(table)=0x%lx rax-BASE=0x%lx slot720=0x%lx rdi(env)=0x%lx\n", $rax, $rax - $b, *(unsigned long*)($rax+0x720), $rdi
  continue
end

continue

printf "=== 1_8n AT-STOP ===\n"
bt 20
printf "=== 1_8n RIP = 0x%lx\n", $rip
printf "=== 1_8n REGS ===\n"
info registers
printf "=== 1_8n RET-ADDR = 0x%lx file=0x%lx\n", *(unsigned long*)$rsp, *(unsigned long*)$rsp - $b
printf "=== 1_8n rax=0x%lx rax-BASE=0x%lx\n", $rax, $rax - $b
printf "=== 1_8n rdi=0x%lx *(rdi)=0x%lx\n", $rdi, *(unsigned long*)$rdi
printf "=== 1_8n slot228(rax+0x720)=0x%lx\n", *(unsigned long*)($rax+0x720)
printf "=== 1_8n rax 10 slots ===\n"
x/10gx $rax
printf "=== 1_8n table-slot map ===\n"
printf "slot0 reserved0                   = 0x%lx\n", *(unsigned long*)($rax+0x00)
printf "slot1 reserved1                   = 0x%lx\n", *(unsigned long*)($rax+0x08)
printf "slot2 reserved2                   = 0x%lx\n", *(unsigned long*)($rax+0x10)
printf "slot3 DestroyJavaVM               = 0x%lx file=0x%lx\n", *(unsigned long*)($rax+0x18), *(unsigned long*)($rax+0x18) - $b
printf "slot4 AttachCurrentThread         = 0x%lx file=0x%lx\n", *(unsigned long*)($rax+0x20), *(unsigned long*)($rax+0x20) - $b
printf "slot5 DetachCurrentThread         = 0x%lx file=0x%lx\n", *(unsigned long*)($rax+0x28), *(unsigned long*)($rax+0x28) - $b
printf "slot6 GetEnv                      = 0x%lx file=0x%lx\n", *(unsigned long*)($rax+0x30), *(unsigned long*)($rax+0x30) - $b
printf "slot7 AttachCurrentThreadAsDaemon = 0x%lx file=0x%lx\n", *(unsigned long*)($rax+0x38), *(unsigned long*)($rax+0x38) - $b
printf "slot8 (adjacent 0x7739f48)        = 0x%lx\n", *(unsigned long*)($rax+0x40)
printf "=== 1_8n g_host_vm.functions @0x404180 = 0x%lx\n", *(unsigned long*)0x404180
printf "=== 1_8n saved_host_invoke @(BASE+0x7739f48) = 0x%lx\n", *(unsigned long*)($b+0x7739f48)
printf "=== 1_8n host_invoke table slot30 @0x404140+0x30 = 0x%lx\n", *(unsigned long*)(0x404140+0x30)
printf "=== 1_8n host_invoke_GetEnv=0x%lx host_invoke_GetJavaVM=0x%lx\n", (unsigned long)&'ls::(anonymous namespace)::host_invoke_GetEnv', (unsigned long)&'ls::(anonymous namespace)::host_invoke_GetJavaVM'
```

Full pre-fix log (`recon/logs/probe_1_8n.log`):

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
dl_open_worker_begin (a=0x7fffffffd120) at dl-open.c:733
warning: 733	dl-open.c: No such file or directory
=== 1_8n BASE = 0x7fffeeba8000
Breakpoint 2 at 0x7ffff0b5104d
Breakpoint 3 at 0x7ffff55e5ddb
Breakpoint 4 at 0x402e40
Breakpoint 5 at 0x7ffff0b51e2e
Breakpoint 6 at 0x7ffff0b52014
=== 1_8n WRAPPER-INSTALL vm=0x404180 installed_functions=0x7ffff62e1f08 file=0x7739f08
=== 1_8n WRAPPER-INSTALL saved_host_invoke[0x7739f48]=0x404140
=== 1_8n LIB-GETENV-DISPATCH host_invoke=0x404140 slot30=0x402e40 vm=0x404180 penv=0x7fffffffd420
=== 1_8n WRONG-DISPATCH host_invoke_GetJavaVM rdi(vm)=0x404180 rsi(penv)=0x7fffffffd420
#0  0x0000000000402e40 in ls::(anonymous namespace)::host_invoke_GetJavaVM(JavaVM_*, JavaVM_**) ()
#1  0x00007ffff55e5dde in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#2  0x00007ffff0b510a8 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#3  0x00007ffff0b505e0 in JNI_OnLoad () from recon/tmp/lib/x86_64/libroblox.unpacked.so
=== 1_8n SLOT228-SITE-A rax(table)=0x7fffae2e1888 rax-BASE=0xffffffffbf739888 slot720=0x7ffff0b51f74 rdi(env)=0x404180
=== 1_8n SLOT228-SITE-B rax(table)=0x7ffff62e1f08 rax-BASE=0x7739f08 slot720=0x0 rdi(env)=0x404180

Program received signal SIGSEGV, Segmentation fault.
0x0000000000000000 in ?? ()
=== 1_8n AT-STOP ===
#0  0x0000000000000000 in ?? ()
#1  0x00007ffff0b5201a in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#2  0x00007ffff0b51e34 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#3  0x00007ffff0b505e0 in JNI_OnLoad () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#4  0x000000000040244a in main ()
=== 1_8n RIP = 0x0
=== 1_8n REGS ===
rax            0x7ffff62e1f08      140737323605768
rbx            0x404180            4211072
rcx            0x7ffff7b967c0      140737349511104
rdx            0x7fffae344a00      140736116050432
rsi            0x1                 1
rdi            0x404180            4211072
rbp            0x7fffffffd390      0x7fffffffd390
rsp            0x7fffffffd2b8      0x7fffffffd2b8
r8             0x0                 0
r9             0x0                 0
r10            0x0                 0
r11            0x0                 0
r12            0x7fffffffd4b0      140737488344240
r13            0x7fffffffd6f8      140737488344824
r14            0x7fffeeb79050      140737198395472
r15            0x7fffeeb79050      140737198395472
rip            0x0                 0x0
eflags         0x10202             [ IF RF ]
cs             0x33                51
ss             0x2b                43
ds             0x0                 0
es             0x0                 0
fs             0x0                 0
gs             0x0                 0
fs_base        0x7ffff799b780      140737347434368
gs_base        0x0                 0
=== 1_8n RET-ADDR = 0x7ffff0b5201a file=0x1faa01a
=== 1_8n rax=0x7ffff62e1f08 rax-BASE=0x7739f08
=== 1_8n rdi=0x404180 *(rdi)=0x7fffae2e1888
=== 1_8n slot228(rax+0x720)=0x0
=== 1_8n rax 10 slots ===
0x7ffff62e1f08:	0x0000000000000000	0x0000000000000000
0x7ffff62e1f18:	0x0000000000000000	0x00007ffff55e5ba6
0x7ffff62e1f28:	0x00007ffff55e5e48	0x00007ffff55e6064
0x7ffff62e1f38:	0x00007ffff55e5ce8	0x00007ffff55e6202
0x7ffff62e1f48:	0x0000000000404140	0x0000000000000101
=== 1_8n table-slot map ===
slot0 reserved0                   = 0x0
slot1 reserved1                   = 0x0
slot2 reserved2                   = 0x0
slot3 DestroyJavaVM               = 0x7ffff55e5ba6 file=0x6a3dba6
slot4 AttachCurrentThread         = 0x7ffff55e5e48 file=0x6a3de48
slot5 DetachCurrentThread         = 0x7ffff55e6064 file=0x6a3e064
slot6 GetEnv                      = 0x7ffff55e5ce8 file=0x6a3dce8
slot7 AttachCurrentThreadAsDaemon = 0x7ffff55e6202 file=0x6a3e202
slot8 (adjacent 0x7739f48)        = 0x404140
=== 1_8n g_host_vm.functions @0x404180 = 0x7fffae2e1888
=== 1_8n saved_host_invoke @(BASE+0x7739f48) = 0x404140
=== 1_8n host_invoke table slot30 @0x404140+0x30 = 0x402e40
=== 1_8n host_invoke_GetEnv=0x402e20 host_invoke_GetJavaVM=0x402e40
```

---

## 3. BASE and runtime-to-file-vaddr reconciliation

The highlighted base line from the log:

```text
=== 1_8n BASE = 0x7fffeeba8000
```

The launcher is a non-PIE `EXEC`, so its own addresses are absolute and are not
offset by `BASE`:

```text
  Type:                              EXEC (Executable file)
  Entry point address:               0x4029d0
```

Reconciliation table (all arithmetic is `runtime - BASE`):

| Runtime address | File vaddr | Where it appears |
|---|---|---|
| `0x7ffff0b5201a` | `0x1faa01a` | `#1` return address, after `1faa014` |
| `0x7ffff0b51e34` | `0x1fa9e34` | `#2` return address, after `1fa9e2e` |
| `0x7ffff0b505e0` | `0x1fa85e0` | `#3` `JNI_OnLoad`, after `1fa85db: call 1fa907a` |
| `0x7ffff62e1f08` | `0x7739f08` | `rax` at the crash; libroblox `JNIInvokeInterface_` |
| `0x7ffff62e1f48` | `0x7739f48` | saved host invoke table (adjacent slot 8) |
| `0x7ffff55e5ba6` | `0x6a3dba6` | invoke slot 3, `DestroyJavaVM` |
| `0x7ffff55e5e48` | `0x6a3de48` | invoke slot 4, `AttachCurrentThread` |
| `0x7ffff55e6064` | `0x6a3e064` | invoke slot 5, `DetachCurrentThread` |
| `0x7ffff55e5ce8` | `0x6a3dce8` | invoke slot 6, `GetEnv` |
| `0x7ffff55e6202` | `0x6a3e202` | invoke slot 7, `AttachCurrentThreadAsDaemon` |

The remaining runtime addresses in the log are launcher addresses, not libroblox
vaddrs: `0x404180` (`g_host_vm`), `0x404140` (`g_host_invoke`), `0x402e40`
(`host_invoke_GetJavaVM` pre-fix), and `0x402e20` (`host_invoke_GetEnv`). They
are absolute because the launcher is `EXEC`.

`0x7fffae2e1888` is **not** a file vaddr. It is a heap/TLS allocation produced by
libroblox's `1fa9dd0` helper (which calls `2c6ffe0`, the pthread_once/getspecific
singleton allocator); the log shows it as `rax` at site A and as
`g_host_vm.functions @0x404180`. It is the library's own per-thread
`JNINativeInterface_` table `X`, built at `1fa90eb`.

Post-fix launcher symbols from `nm` (absolute because the launcher is `EXEC`):

```text
$ nm -n build/src/rbx_launcher | grep -E 'host_invoke_GetEnv|host_native_ExceptionCheck|g_host_env|g_host_native|g_host_invoke|g_host_vm'
0000000000402e20 t _ZN2ls12_GLOBAL__N_1L18host_invoke_GetEnvEP7JavaVM_PPvi
0000000000402ef0 t _ZN2ls12_GLOBAL__N_1L26host_native_ExceptionCheckEP7JNIEnv_
0000000000405110 b _ZN2ls12_GLOBAL__N_1L10g_host_envE
0000000000405120 b _ZN2ls12_GLOBAL__N_1L13g_host_nativeE
0000000000405880 b _ZN2ls12_GLOBAL__N_1L13g_host_invokeE
00000000004058c0 b _ZN2ls12_GLOBAL__N_1L9g_host_vmE
```

So `g_host_env = 0x405110`, `g_host_native = 0x405120`,
`g_host_invoke = 0x405880`, `g_host_vm = 0x4058c0`,
`host_invoke_GetEnv = 0x402e20`, and `host_native_ExceptionCheck = 0x402ef0`.

---

## 4. Crash-site objdump

The crashing call is in the function at file vaddr `0x1fa9f74`. The `0x1faa000`
branch is taken because `2c09e30` returns 0; it loads the library's TLS env
(`1af41e0()->0x18`) into `rdi`, loads the library's saved function table from
`1fa9df0()` into `rax`, and calls slot 228:

```text
### site B / crash 0x1fa9f74..0x1faa034
Disassembly of section .text:

0000000001fa9f74 <JNI_OnLoad@@LIBROBLOX+0x19c7>:
 1fa9f74:	55                   	push   %rbp
 1fa9f75:	48 89 e5             	mov    %rsp,%rbp
 1fa9f78:	41 56                	push   %r14
 1fa9f7a:	53                   	push   %rbx
 1fa9f7b:	48 81 ec c0 00 00 00 	sub    $0xc0,%rsp
 1fa9f82:	4c 8b 35 77 c6 04 05 	mov    0x504c677(%rip),%r14        # 6ff6600 <strncat@plt+0x534ea0>
 1fa9f89:	49 8b 06             	mov    (%r14),%rax
 1fa9f8c:	48 89 45 e8          	mov    %rax,-0x18(%rbp)
 1fa9f90:	48 8d bd 40 ff ff ff 	lea    -0xc0(%rbp),%rdi
 1fa9f97:	31 f6                	xor    %esi,%esi
 1fa9f99:	31 d2                	xor    %edx,%edx
 1fa9f9b:	e8 90 fe c5 00       	call   2c09e30 <Java_com_google_androidgamesdk_GameActivity_initializeNativeCode@@LIBROBLOX+0xc0e0>
 1fa9fa0:	84 c0                	test   %al,%al
 1fa9fa2:	74 5c                	je     1faa000 <JNI_OnLoad@@LIBROBLOX+0x1a53>
 1fa9fa4:	e8 53 96 b4 ff       	call   1af35fc <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x1ebf4>
 1fa9fa9:	48 8d 05 84 1c 1f 00 	lea    0x1f1c84(%rip),%rax        # 219bc34 <Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeStartLuaAppDM@@LIBROBLOX+0x331c7>
 1fa9fb0:	48 8d 8d 50 ff ff ff 	lea    -0xb0(%rbp),%rcx
 1fa9fb7:	48 89 41 f0          	mov    %rax,-0x10(%rcx)
 1fa9fbb:	48 8d 85 3f ff ff ff 	lea    -0xc1(%rbp),%rax
 1fa9fc2:	48 89 01             	mov    %rax,(%rcx)
 1fa9fc5:	48 89 49 f8          	mov    %rcx,-0x8(%rcx)
 1fa9fc9:	48 c7 81 80 00 00 00 	movq   $0x0,0x80(%rcx)
 1fa9fd0:	00 00 00 00 
 1fa9fd4:	48 8d bd 40 ff ff ff 	lea    -0xc0(%rbp),%rdi
 1fa9fdb:	e8 10 00 c6 00       	call   2c09ff0 <Java_com_google_androidgamesdk_GameActivity_initializeNativeCode@@LIBROBLOX+0xc2a0>
 1fa9fe0:	48 8b 85 40 ff ff ff 	mov    -0xc0(%rbp),%rax
 1fa9fe7:	48 85 c0             	test   %rax,%rax
 1fa9fea:	74 0c                	je     1fa9ff8 <JNI_OnLoad@@LIBROBLOX+0x1a4b>
 1fa9fec:	48 8b bd 48 ff ff ff 	mov    -0xb8(%rbp),%rdi
 1fa9ff3:	48 89 fe             	mov    %rdi,%rsi
 1fa9ff6:	ff d0                	call   *%rax
 1fa9ff8:	8a 85 3f ff ff ff    	mov    -0xc1(%rbp),%al
 1fa9ffe:	eb 1a                	jmp    1faa01a <JNI_OnLoad@@LIBROBLOX+0x1a6d>
 1faa000:	e8 db a1 b4 ff       	call   1af41e0 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x1e010>
 1faa005:	48 8b 58 18          	mov    0x18(%rax),%rbx
 1faa009:	e8 e2 fd ff ff       	call   1fa9df0 <JNI_OnLoad@@LIBROBLOX+0x1843>
 1faa00e:	48 8b 00             	mov    (%rax),%rax
 1faa011:	48 89 df             	mov    %rbx,%rdi
 1faa014:	ff 90 20 07 00 00    	call   *0x720(%rax)
 1faa01a:	49 8b 0e             	mov    (%r14),%rcx
 1faa01d:	48 3b 4d e8          	cmp    -0x18(%rbp),%rcx
 1faa021:	75 0c                	jne    1faa02f <JNI_OnLoad@@LIBROBLOX+0x1a82>
 1faa023:	48 81 c4 c0 00 00 00 	add    $0xc0,%rsp
 1faa02a:	5b                   	pop    %rbx
 1faa02b:	41 5e                	pop    %r14
 1faa02d:	5d                   	pop    %rbp
 1faa02e:	c3                   	ret
 1faa02f:	e8 7c 70 b1 04       	call   6ac10b0 <__stack_chk_fail@plt>
```

- `1faa009: call 1fa9df0` returns the singleton whose first field is the table
  pointer; `1faa00e: mov (%rax),%rax` loads that table.
- `1faa011: mov %rbx,%rdi` makes the first argument the env pointer.
- `1faa014: call *0x720(%rax)` is `table[0x720 / 8] = table[228]`.
- `1faa01a` is the return address recorded in the log (`BASE + 0x1faa01a`).

The same slot-228 pattern appears at site A, `1fa9e2e`, where the env is first
dereferenced (`mov (%rdi),%rdi; mov (%rdi),%rax`):

```text
### site A 0x1fa9e02..0x1fa9e38
Disassembly of section .text:

0000000001fa9e02 <JNI_OnLoad@@LIBROBLOX+0x1855>:
 1fa9e02:	55                   	push   %rbp
 1fa9e03:	48 89 e5             	mov    %rsp,%rbp
 1fa9e06:	41 57                	push   %r15
 1fa9e08:	41 56                	push   %r14
 1fa9e0a:	53                   	push   %rbx
 1fa9e0b:	48 83 ec 48          	sub    $0x48,%rsp
 1fa9e0f:	49 89 fe             	mov    %rdi,%r14
 1fa9e12:	4c 8b 3d e7 c7 04 05 	mov    0x504c7e7(%rip),%r15        # 6ff6600 <strncat@plt+0x534ea0>
 1fa9e19:	49 8b 07             	mov    (%r15),%rax
 1fa9e1c:	48 89 45 e0          	mov    %rax,-0x20(%rbp)
 1fa9e20:	48 8b 3f             	mov    (%rdi),%rdi
 1fa9e23:	48 85 ff             	test   %rdi,%rdi
 1fa9e26:	74 10                	je     1fa9e38 <JNI_OnLoad@@LIBROBLOX+0x188b>
 1fa9e28:	48 89 f3             	mov    %rsi,%rbx
 1fa9e2b:	48 8b 07             	mov    (%rdi),%rax
 1fa9e2e:	ff 90 20 07 00 00    	call   *0x720(%rax)
 1fa9e34:	84 c0                	test   %al,%al
 1fa9e36:	75 19                	jne    1fa9e51 <JNI_OnLoad@@LIBROBLOX+0x18a4>

```

In the real `JNINativeInterface_`, index 228 is `ExceptionCheck` (index 4 is
`GetVersion`, index 229 is `NewDirectByteBuffer`). The crash is therefore a call
through a NULL `ExceptionCheck` slot, not a relocation or a JNI invoke slot.

---

## 5. `JNI_OnLoad` and intermediate-frame objdump

### 5.1 `JNI_OnLoad` entry and early init

```text
### JNI_OnLoad entry 0x1fa85ad..0x1fa8620
Disassembly of section .text:

0000000001fa85ad <JNI_OnLoad@@LIBROBLOX>:
 1fa85ad:	55                   	push   %rbp
 1fa85ae:	48 89 e5             	mov    %rsp,%rbp
 1fa85b1:	41 57                	push   %r15
 1fa85b3:	41 56                	push   %r14
 1fa85b5:	41 55                	push   %r13
 1fa85b7:	41 54                	push   %r12
 1fa85b9:	53                   	push   %rbx
 1fa85ba:	48 83 ec 38          	sub    $0x38,%rsp
 1fa85be:	49 89 f7             	mov    %rsi,%r15
 1fa85c1:	48 89 fb             	mov    %rdi,%rbx
 1fa85c4:	48 8b 05 35 e0 04 05 	mov    0x504e035(%rip),%rax        # 6ff6600 <strncat@plt+0x534ea0>
 1fa85cb:	48 8b 00             	mov    (%rax),%rax
 1fa85ce:	48 89 45 d0          	mov    %rax,-0x30(%rbp)
 1fa85d2:	e8 bd 09 00 00       	call   1fa8f94 <JNI_OnLoad@@LIBROBLOX+0x9e7>
 1fa85d7:	48 8d 7d b0          	lea    -0x50(%rbp),%rdi
 1fa85db:	e8 9a 0a 00 00       	call   1fa907a <JNI_OnLoad@@LIBROBLOX+0xacd>
 1fa85e0:	e8 73 91 c0 ff       	call   1bb1758 <Java_com_roblox_client_LocalStorageManager_initStorageManagerNative@@LIBROBLOX+0x883b8>
 1fa85e5:	f2 0f 11 45 a0       	movsd  %xmm0,-0x60(%rbp)
 1fa85ea:	e8 79 1a 00 00       	call   1faa068 <JNI_OnLoad@@LIBROBLOX+0x1abb>
 1fa85ef:	e8 2c 1f 00 00       	call   1faa520 <JNI_OnLoad@@LIBROBLOX+0x1f73>
 1fa85f4:	48 8b 7d b0          	mov    -0x50(%rbp),%rdi
 1fa85f8:	48 8b 07             	mov    (%rdi),%rax
 1fa85fb:	48 8d 35 94 fd 5a fe 	lea    -0x1a5026c(%rip),%rsi        # 558396 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x15b9e5a>
 1fa8602:	ff 50 30             	call   *0x30(%rax)
 1fa8605:	49 89 c6             	mov    %rax,%r14
 1fa8608:	48 8b 7d b0          	mov    -0x50(%rbp),%rdi
 1fa860c:	48 85 c0             	test   %rax,%rax
 1fa860f:	0f 84 b4 00 00 00    	je     1fa86c9 <JNI_OnLoad@@LIBROBLOX+0x11c>
 1fa8615:	48 8b 07             	mov    (%rdi),%rax
 1fa8618:	4c 89 f6             	mov    %r14,%rsi
 1fa861b:	ff                   	.byte 0xff
 1fa861c:	90                   	nop
 1fa861d:	a8 00                	test   $0x0,%al
	...

```

`JNI_OnLoad` calls `1fa8f94` (early init), then `1fa907a` (the `GetEnv` helper).
The early init at `1fa8f94` passes the incoming `JavaVM*` in `rdi` to `1fa8fdf`
and caches it at `0x7739f60`:

```text
### early init 0x1fa8f94..0x1fa8fdf
Disassembly of section .text:

0000000001fa8f94 <JNI_OnLoad@@LIBROBLOX+0x9e7>:
 1fa8f94:	55                   	push   %rbp
 1fa8f95:	48 89 e5             	mov    %rsp,%rbp
 1fa8f98:	53                   	push   %rbx
 1fa8f99:	50                   	push   %rax
 1fa8f9a:	8a 05 b8 0f 79 05    	mov    0x5790fb8(%rip),%al        # 7739f58 <__stop_ls_rbx_dyninit5@@Base+0x668ba0>
 1fa8fa0:	84 c0                	test   %al,%al
 1fa8fa2:	74 07                	je     1fa8fab <JNI_OnLoad@@LIBROBLOX+0x9fe>
 1fa8fa4:	48 83 c4 08          	add    $0x8,%rsp
 1fa8fa8:	5b                   	pop    %rbx
 1fa8fa9:	5d                   	pop    %rbp
 1fa8faa:	c3                   	ret
 1fa8fab:	48 89 fb             	mov    %rdi,%rbx
 1fa8fae:	48 8d 3d a3 0f 79 05 	lea    0x5790fa3(%rip),%rdi        # 7739f58 <__stop_ls_rbx_dyninit5@@Base+0x668ba0>
 1fa8fb5:	e8 c6 9b c5 00       	call   2c02b80 <Java_com_google_androidgamesdk_GameActivity_initializeNativeCode@@LIBROBLOX+0x4e30>
 1fa8fba:	85 c0                	test   %eax,%eax
 1fa8fbc:	74 e6                	je     1fa8fa4 <JNI_OnLoad@@LIBROBLOX+0x9f7>
 1fa8fbe:	48 89 df             	mov    %rbx,%rdi
 1fa8fc1:	e8 19 00 00 00       	call   1fa8fdf <JNI_OnLoad@@LIBROBLOX+0xa32>
 1fa8fc6:	48 89 1d 93 0f 79 05 	mov    %rbx,0x5790f93(%rip)        # 7739f60 <__stop_ls_rbx_dyninit5@@Base+0x668ba8>
 1fa8fcd:	48 8d 3d 84 0f 79 05 	lea    0x5790f84(%rip),%rdi        # 7739f58 <__stop_ls_rbx_dyninit5@@Base+0x668ba0>
 1fa8fd4:	48 83 c4 08          	add    $0x8,%rsp
 1fa8fd8:	5b                   	pop    %rbx
 1fa8fd9:	5d                   	pop    %rbp
 1fa8fda:	e9 b1 9c c5 00       	jmp    2c02c90 <Java_com_google_androidgamesdk_GameActivity_initializeNativeCode@@LIBROBLOX+0x4f40>

```

### 5.2 The library installs its own `JNIInvokeInterface_`

```text
### wrapper install 0x1fa8fdf..0x1fa907a
Disassembly of section .text:

0000000001fa8fdf <JNI_OnLoad@@LIBROBLOX+0xa32>:
 1fa8fdf:	48 85 ff             	test   %rdi,%rdi
 1fa8fe2:	74 6d                	je     1fa9051 <JNI_OnLoad@@LIBROBLOX+0xaa4>
 1fa8fe4:	55                   	push   %rbp
 1fa8fe5:	48 89 e5             	mov    %rsp,%rbp
 1fa8fe8:	41 56                	push   %r14
 1fa8fea:	53                   	push   %rbx
 1fa8feb:	48 89 fb             	mov    %rdi,%rbx
 1fa8fee:	4c 8d 35 13 0f 79 05 	lea    0x5790f13(%rip),%r14        # 7739f08 <__stop_ls_rbx_dyninit5@@Base+0x668b50>
 1fa8ff5:	4c 39 37             	cmp    %r14,(%rdi)
 1fa8ff8:	74 53                	je     1fa904d <JNI_OnLoad@@LIBROBLOX+0xaa0>
 1fa8ffa:	8a 05 50 0f 79 05    	mov    0x5790f50(%rip),%al        # 7739f50 <__stop_ls_rbx_dyninit5@@Base+0x668b98>
 1fa9000:	84 c0                	test   %al,%al
 1fa9002:	74 4e                	je     1fa9052 <JNI_OnLoad@@LIBROBLOX+0xaa5>
 1fa9004:	48 8d 05 9b 4b a9 04 	lea    0x4a94b9b(%rip),%rax        # 6a3dba6 <Java_com_roblox_protocols_telemetrybindingsplatforminterface_generated_TelemetryBridge_telemetryData@@LIBROBLOX+0x593f04>
 1fa900b:	48 89 05 0e 0f 79 05 	mov    %rax,0x5790f0e(%rip)        # 7739f20 <__stop_ls_rbx_dyninit5@@Base+0x668b68>
 1fa9012:	48 8d 05 cf 4c a9 04 	lea    0x4a94ccf(%rip),%rax        # 6a3dce8 <Java_com_roblox_protocols_telemetrybindingsplatforminterface_generated_TelemetryBridge_telemetryData@@LIBROBLOX+0x594046>
 1fa9019:	48 89 05 18 0f 79 05 	mov    %rax,0x5790f18(%rip)        # 7739f38 <__stop_ls_rbx_dyninit5@@Base+0x668b80>
 1fa9020:	48 8d 05 21 4e a9 04 	lea    0x4a94e21(%rip),%rax        # 6a3de48 <Java_com_roblox_protocols_telemetrybindingsplatforminterface_generated_TelemetryBridge_telemetryData@@LIBROBLOX+0x5941a6>
 1fa9027:	48 89 05 fa 0e 79 05 	mov    %rax,0x5790efa(%rip)        # 7739f28 <__stop_ls_rbx_dyninit5@@Base+0x668b70>
 1fa902e:	48 8d 05 2f 50 a9 04 	lea    0x4a9502f(%rip),%rax        # 6a3e064 <Java_com_roblox_protocols_telemetrybindingsplatforminterface_generated_TelemetryBridge_telemetryData@@LIBROBLOX+0x5943c2>
 1fa9035:	48 89 05 f4 0e 79 05 	mov    %rax,0x5790ef4(%rip)        # 7739f30 <__stop_ls_rbx_dyninit5@@Base+0x668b78>
 1fa903c:	48 8d 05 bf 51 a9 04 	lea    0x4a951bf(%rip),%rax        # 6a3e202 <Java_com_roblox_protocols_telemetrybindingsplatforminterface_generated_TelemetryBridge_telemetryData@@LIBROBLOX+0x594560>
 1fa9043:	48 89 05 f6 0e 79 05 	mov    %rax,0x5790ef6(%rip)        # 7739f40 <__stop_ls_rbx_dyninit5@@Base+0x668b88>
 1fa904a:	4c 89 33             	mov    %r14,(%rbx)
 1fa904d:	5b                   	pop    %rbx
 1fa904e:	41 5e                	pop    %r14
 1fa9050:	5d                   	pop    %rbp
 1fa9051:	c3                   	ret
 1fa9052:	48 8d 3d f7 0e 79 05 	lea    0x5790ef7(%rip),%rdi        # 7739f50 <__stop_ls_rbx_dyninit5@@Base+0x668b98>
 1fa9059:	e8 22 9b c5 00       	call   2c02b80 <Java_com_google_androidgamesdk_GameActivity_initializeNativeCode@@LIBROBLOX+0x4e30>
 1fa905e:	85 c0                	test   %eax,%eax
 1fa9060:	74 a2                	je     1fa9004 <JNI_OnLoad@@LIBROBLOX+0xa57>
 1fa9062:	48 8b 03             	mov    (%rbx),%rax
 1fa9065:	48 89 05 dc 0e 79 05 	mov    %rax,0x5790edc(%rip)        # 7739f48 <__stop_ls_rbx_dyninit5@@Base+0x668b90>
 1fa906c:	48 8d 3d dd 0e 79 05 	lea    0x5790edd(%rip),%rdi        # 7739f50 <__stop_ls_rbx_dyninit5@@Base+0x668b98>
 1fa9073:	e8 18 9c c5 00       	call   2c02c90 <Java_com_google_androidgamesdk_GameActivity_initializeNativeCode@@LIBROBLOX+0x4f40>
 1fa9078:	eb 8a                	jmp    1fa9004 <JNI_OnLoad@@LIBROBLOX+0xa57>
```

At `1fa8feb` `rbx` is the `JavaVM*`. `1fa8fee` loads `r14 = 0x7739f08` (the
library's invoke table). `1fa9004`..`1fa9043` fill slots `0x18`..`0x38`:
`DestroyJavaVM = 6a3dba6`, `AttachCurrentThread = 6a3de48`,
`DetachCurrentThread = 6a3e064`, `GetEnv = 6a3dce8`,
`AttachCurrentThreadAsDaemon = 6a3e202`. `1fa9062`..`1fa9065` save the old
`JavaVM->functions` (the host table) at `0x7739f48`; `1fa904a: mov %r14,(%rbx)`
installs the library table.

The gdb markers confirm this at runtime:

```text
=== 1_8n WRAPPER-INSTALL vm=0x404180 installed_functions=0x7ffff62e1f08 file=0x7739f08
=== 1_8n WRAPPER-INSTALL saved_host_invoke[0x7739f48]=0x404140
```

### 5.3 `GetEnv` helper and the library's `GetEnv` wrapper

```text
### GetEnv helper + table builder start 0x1fa907a..0x1fa91c0
Disassembly of section .text:

0000000001fa907a <JNI_OnLoad@@LIBROBLOX+0xacd>:
 1fa907a:	55                   	push   %rbp
 1fa907b:	48 89 e5             	mov    %rsp,%rbp
 1fa907e:	53                   	push   %rbx
 1fa907f:	50                   	push   %rax
 1fa9080:	48 89 fb             	mov    %rdi,%rbx
 1fa9083:	48 c7 07 00 00 00 00 	movq   $0x0,(%rdi)
 1fa908a:	c6 47 08 00          	movb   $0x0,0x8(%rdi)
 1fa908e:	48 8b 3d cb 0e 79 05 	mov    0x5790ecb(%rip),%rdi        # 7739f60 <__stop_ls_rbx_dyninit5@@Base+0x668ba8>
 1fa9095:	48 85 ff             	test   %rdi,%rdi
 1fa9098:	74 4a                	je     1fa90e4 <JNI_OnLoad@@LIBROBLOX+0xb37>
 1fa909a:	48 8b 07             	mov    (%rdi),%rax
 1fa909d:	48 89 de             	mov    %rbx,%rsi
 1fa90a0:	ba 06 00 01 00       	mov    $0x10006,%edx
 1fa90a5:	ff 50 30             	call   *0x30(%rax)
 1fa90a8:	83 f8 fe             	cmp    $0xfffffffe,%eax
 1fa90ab:	75 22                	jne    1fa90cf <JNI_OnLoad@@LIBROBLOX+0xb22>
 1fa90ad:	48 8d 3d ac 3e 10 05 	lea    0x5103eac(%rip),%rdi        # 70acf60 <strncat@plt+0x5eb800>
 1fa90b4:	e8 27 6f cc 00       	call   2c6ffe0 <Java_com_google_androidgamesdk_GameActivity_initializeNativeCode@@LIBROBLOX+0x72290>
 1fa90b9:	48 89 c7             	mov    %rax,%rdi
 1fa90bc:	31 f6                	xor    %esi,%esi
 1fa90be:	e8 41 b0 b4 ff       	call   1af4104 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x1e0ec>
 1fa90c3:	48 89 03             	mov    %rax,(%rbx)
 1fa90c6:	48 85 c0             	test   %rax,%rax
 1fa90c9:	74 04                	je     1fa90cf <JNI_OnLoad@@LIBROBLOX+0xb22>
 1fa90cb:	c6 43 08 01          	movb   $0x1,0x8(%rbx)
 1fa90cf:	48 8d 35 1e ed 28 fe 	lea    -0x1d712e2(%rip),%rsi        # 237df4 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x18da3fc>
 1fa90d6:	48 89 df             	mov    %rbx,%rdi
 1fa90d9:	48 83 c4 08          	add    $0x8,%rsp
 1fa90dd:	5b                   	pop    %rbx
 1fa90de:	5d                   	pop    %rbp
 1fa90df:	e9 1e 0d 00 00       	jmp    1fa9e02 <JNI_OnLoad@@LIBROBLOX+0x1855>
 1fa90e4:	48 83 c4 08          	add    $0x8,%rsp
 1fa90e8:	5b                   	pop    %rbx
 1fa90e9:	5d                   	pop    %rbp
 1fa90ea:	c3                   	ret
 1fa90eb:	55                   	push   %rbp
 1fa90ec:	48 89 e5             	mov    %rsp,%rbp
 1fa90ef:	41 57                	push   %r15
 1fa90f1:	41 56                	push   %r14
 1fa90f3:	53                   	push   %rbx
 1fa90f4:	50                   	push   %rax
 1fa90f5:	48 89 fb             	mov    %rdi,%rbx
 1fa90f8:	e8 d3 0c 00 00       	call   1fa9dd0 <JNI_OnLoad@@LIBROBLOX+0x1823>
 1fa90fd:	48 85 db             	test   %rbx,%rbx
 1fa9100:	0f 84 ba 0c 00 00    	je     1fa9dc0 <JNI_OnLoad@@LIBROBLOX+0x1813>
 1fa9106:	49 89 c6             	mov    %rax,%r14
 1fa9109:	4c 8b 3b             	mov    (%rbx),%r15
 1fa910c:	49 39 c7             	cmp    %rax,%r15
 1fa910f:	0f 84 ab 0c 00 00    	je     1fa9dc0 <JNI_OnLoad@@LIBROBLOX+0x1813>
 1fa9115:	e8 d6 0c 00 00       	call   1fa9df0 <JNI_OnLoad@@LIBROBLOX+0x1843>
 1fa911a:	4c 89 38             	mov    %r15,(%rax)
 1fa911d:	e8 ce 0c 00 00       	call   1fa9df0 <JNI_OnLoad@@LIBROBLOX+0x1843>
 1fa9122:	48 8b 00             	mov    (%rax),%rax
 1fa9125:	48 8b 00             	mov    (%rax),%rax
 1fa9128:	49 89 06             	mov    %rax,(%r14)
 1fa912b:	e8 c0 0c 00 00       	call   1fa9df0 <JNI_OnLoad@@LIBROBLOX+0x1843>
 1fa9130:	48 8b 00             	mov    (%rax),%rax
 1fa9133:	48 8b 40 08          	mov    0x8(%rax),%rax
 1fa9137:	49 89 46 08          	mov    %rax,0x8(%r14)
 1fa913b:	e8 b0 0c 00 00       	call   1fa9df0 <JNI_OnLoad@@LIBROBLOX+0x1843>
 1fa9140:	48 8b 00             	mov    (%rax),%rax
 1fa9143:	48 8b 40 10          	mov    0x10(%rax),%rax
 1fa9147:	49 89 46 10          	mov    %rax,0x10(%r14)
 1fa914b:	e8 a0 0c 00 00       	call   1fa9df0 <JNI_OnLoad@@LIBROBLOX+0x1843>
 1fa9150:	48 8b 00             	mov    (%rax),%rax
 1fa9153:	48 8b 40 18          	mov    0x18(%rax),%rax
 1fa9157:	49 89 46 18          	mov    %rax,0x18(%r14)
 1fa915b:	48 8d 05 bc 52 a9 04 	lea    0x4a952bc(%rip),%rax        # 6a3e41e <Java_com_roblox_protocols_telemetrybindingsplatforminterface_generated_TelemetryBridge_telemetryData@@LIBROBLOX+0x59477c>
 1fa9162:	49 89 46 20          	mov    %rax,0x20(%r14)
 1fa9166:	48 8d 05 e3 53 a9 04 	lea    0x4a953e3(%rip),%rax        # 6a3e550 <Java_com_roblox_protocols_telemetrybindingsplatforminterface_generated_TelemetryBridge_telemetryData@@LIBROBLOX+0x5948ae>
 1fa916d:	49 89 46 28          	mov    %rax,0x28(%r14)
 1fa9171:	48 8d 05 e8 0f 00 00 	lea    0xfe8(%rip),%rax        # 1faa160 <JNI_OnLoad@@LIBROBLOX+0x1bb3>
 1fa9178:	49 89 46 30          	mov    %rax,0x30(%r14)
 1fa917c:	48 8d 05 1f 56 a9 04 	lea    0x4a9561f(%rip),%rax        # 6a3e7a2 <Java_com_roblox_protocols_telemetrybindingsplatforminterface_generated_TelemetryBridge_telemetryData@@LIBROBLOX+0x594b00>
 1fa9183:	49 89 46 38          	mov    %rax,0x38(%r14)
 1fa9187:	48 8d 05 82 57 a9 04 	lea    0x4a95782(%rip),%rax        # 6a3e910 <Java_com_roblox_protocols_telemetrybindingsplatforminterface_generated_TelemetryBridge_telemetryData@@LIBROBLOX+0x594c6e>
 1fa918e:	49 89 46 40          	mov    %rax,0x40(%r14)
 1fa9192:	48 8d 05 e5 58 a9 04 	lea    0x4a958e5(%rip),%rax        # 6a3ea7e <Java_com_roblox_protocols_telemetrybindingsplatforminterface_generated_TelemetryBridge_telemetryData@@LIBROBLOX+0x594ddc>
 1fa9199:	49 89 46 48          	mov    %rax,0x48(%r14)
 1fa919d:	48 8d 05 b4 11 02 00 	lea    0x211b4(%rip),%rax        # 1fca358 <Java_com_roblox_engine_jni_NativeSettingsInterface_nativeSetRobloxChannel@@LIBROBLOX+0xd10>
 1fa91a4:	49 89 46 50          	mov    %rax,0x50(%r14)
 1fa91a8:	48 8d 05 0d 5b a9 04 	lea    0x4a95b0d(%rip),%rax        # 6a3ecbc <Java_com_roblox_protocols_telemetrybindingsplatforminterface_generated_TelemetryBridge_telemetryData@@LIBROBLOX+0x59501a>
 1fa91af:	49 89 46 58          	mov    %rax,0x58(%r14)
 1fa91b3:	48 8d 05 90 5c a9 04 	lea    0x4a95c90(%rip),%rax        # 6a3ee4a <Java_com_roblox_protocols_telemetrybindingsplatforminterface_generated_TelemetryBridge_telemetryData@@LIBROBLOX+0x5951a8>
 1fa91ba:	49 89 46 60          	mov    %rax,0x60(%r14)
 1fa91be:	48                   	rex.W
 1fa91bf:	8d                   	.byte 0x8d

```

`1fa907a` loads the cached `JavaVM*` from `0x7739f60`, loads
`vm->functions` with `mov (%rdi),%rax`, and calls offset `0x30`:
`1fa90a5: call *0x30(%rax)`. The library's own `GetEnv` wrapper is `6a3dce8`; it
calls the saved host invoke table at `6a3ddcb`:

```text
Disassembly of section .text:

0000000006a3dce8 <Java_com_roblox_protocols_telemetrybindingsplatforminterface_generated_TelemetryBridge_telemetryData@@LIBROBLOX+0x594046>:
 6a3dce8:	55                   	push   %rbp
 6a3dce9:	48 89 e5             	mov    %rsp,%rbp
 6a3dcec:	41 57                	push   %r15
 6a3dcee:	41 56                	push   %r14
 6a3dcf0:	41 54                	push   %r12
 6a3dcf2:	53                   	push   %rbx
 6a3dcf3:	48 81 ec 60 01 00 00 	sub    $0x160,%rsp
 6a3dcfa:	41 89 d6             	mov    %edx,%r14d
 6a3dcfd:	48 89 f3             	mov    %rsi,%rbx
 6a3dd00:	49 89 ff             	mov    %rdi,%r15
 6a3dd03:	4c 8b 25 f6 88 5b 00 	mov    0x5b88f6(%rip),%r12        # 6ff6600 <strncat@plt+0x534ea0>
 6a3dd0a:	49 8b 04 24          	mov    (%r12),%rax
 6a3dd0e:	48 89 45 d8          	mov    %rax,-0x28(%rbp)
 6a3dd12:	48 8d bd 30 ff ff ff 	lea    -0xd0(%rbp),%rdi
 6a3dd19:	31 f6                	xor    %esi,%esi
 6a3dd1b:	31 d2                	xor    %edx,%edx
 6a3dd1d:	e8 0e c1 1c fc       	call   2c09e30 <Java_com_google_androidgamesdk_GameActivity_initializeNativeCode@@LIBROBLOX+0xc0e0>
 6a3dd22:	84 c0                	test   %al,%al
 6a3dd24:	0f 84 a1 00 00 00    	je     6a3ddcb <Java_com_roblox_protocols_telemetrybindingsplatforminterface_generated_TelemetryBridge_telemetryData@@LIBROBLOX+0x594129>
 6a3dd2a:	e8 cd 58 0b fb       	call   1af35fc <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x1ebf4>
 6a3dd2f:	48 8d 05 b6 dd 75 fb 	lea    -0x48a224a(%rip),%rax        # 219baec <Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeStartLuaAppDM@@LIBROBLOX+0x3307f>
 6a3dd36:	48 8d 8d 8c fe ff ff 	lea    -0x174(%rbp),%rcx
 6a3dd3d:	48 89 8d 40 ff ff ff 	mov    %rcx,-0xc0(%rbp)
 6a3dd44:	4c 89 bd 48 ff ff ff 	mov    %r15,-0xb8(%rbp)
 6a3dd4b:	48 89 9d 50 ff ff ff 	mov    %rbx,-0xb0(%rbp)
 6a3dd52:	44 89 b5 58 ff ff ff 	mov    %r14d,-0xa8(%rbp)
 6a3dd59:	48 8d 8d a0 fe ff ff 	lea    -0x160(%rbp),%rcx
 6a3dd60:	48 89 41 f0          	mov    %rax,-0x10(%rcx)
 6a3dd64:	48 8b 85 40 ff ff ff 	mov    -0xc0(%rbp),%rax
 6a3dd6b:	48 89 01             	mov    %rax,(%rcx)
 6a3dd6e:	48 8b 85 48 ff ff ff 	mov    -0xb8(%rbp),%rax
 6a3dd75:	48 89 41 08          	mov    %rax,0x8(%rcx)
 6a3dd79:	48 8b 85 50 ff ff ff 	mov    -0xb0(%rbp),%rax
 6a3dd80:	48 89 41 10          	mov    %rax,0x10(%rcx)
 6a3dd84:	8b 85 58 ff ff ff    	mov    -0xa8(%rbp),%eax
 6a3dd8a:	89 41 18             	mov    %eax,0x18(%rcx)
 6a3dd8d:	8b 85 5c ff ff ff    	mov    -0xa4(%rbp),%eax
 6a3dd93:	89 41 1c             	mov    %eax,0x1c(%rcx)
 6a3dd96:	48 89 49 f8          	mov    %rcx,-0x8(%rcx)
 6a3dd9a:	48 c7 81 80 00 00 00 	movq   $0x0,0x80(%rcx)
 6a3dda1:	00 00 00 00 
 6a3dda5:	48 8d bd 90 fe ff ff 	lea    -0x170(%rbp),%rdi
 6a3ddac:	e8 3f c2 1c fc       	call   2c09ff0 <Java_com_google_androidgamesdk_GameActivity_initializeNativeCode@@LIBROBLOX+0xc2a0>
 6a3ddb1:	48 8b 85 90 fe ff ff 	mov    -0x170(%rbp),%rax
 6a3ddb8:	48 85 c0             	test   %rax,%rax
 6a3ddbb:	74 27                	je     6a3dde4 <Java_com_roblox_protocols_telemetrybindingsplatforminterface_generated_TelemetryBridge_telemetryData@@LIBROBLOX+0x594142>
 6a3ddbd:	48 8b bd 98 fe ff ff 	mov    -0x168(%rbp),%rdi
 6a3ddc4:	48 89 fe             	mov    %rdi,%rsi
 6a3ddc7:	ff d0                	call   *%rax
 6a3ddc9:	eb 19                	jmp    6a3dde4 <Java_com_roblox_protocols_telemetrybindingsplatforminterface_generated_TelemetryBridge_telemetryData@@LIBROBLOX+0x594142>
 6a3ddcb:	48 8b 05 76 c1 cf 00 	mov    0xcfc176(%rip),%rax        # 7739f48 <__stop_ls_rbx_dyninit5@@Base+0x668b90>
 6a3ddd2:	4c 89 ff             	mov    %r15,%rdi
 6a3ddd5:	48 89 de             	mov    %rbx,%rsi
 6a3ddd8:	44 89 f2             	mov    %r14d,%edx
 6a3dddb:	ff 50 30             	call   *0x30(%rax)
 6a3ddde:	89 85 8c fe ff ff    	mov    %eax,-0x174(%rbp)
 6a3dde4:	e8 f7 63 0b fb       	call   1af41e0 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x1e010>
 6a3dde9:	48 8b 3b             	mov    (%rbx),%rdi
 6a3ddec:	48 89 78 18          	mov    %rdi,0x18(%rax)
 6a3ddf0:	e8 f6 b2 56 fb       	call   1fa90eb <JNI_OnLoad@@LIBROBLOX+0xb3e>
 6a3ddf5:	8b 85 8c fe ff ff    	mov    -0x174(%rbp),%eax
 6a3ddfb:	49 8b 0c 24          	mov    (%r12),%rcx
 6a3ddff:	48 3b 4d d8          	cmp    -0x28(%rbp),%rcx
 6a3de03:	75 10                	jne    6a3de15 <Java_com_roblox_protocols_telemetrybindingsplatforminterface_generated_TelemetryBridge_telemetryData@@LIBROBLOX+0x594173>
 6a3de05:	48 81 c4 60 01 00 00 	add    $0x160,%rsp
 6a3de0c:	5b                   	pop    %rbx
 6a3de0d:	41 5c                	pop    %r12
 6a3de0f:	41 5e                	pop    %r14
 6a3de11:	41 5f                	pop    %r15
 6a3de13:	5d                   	pop    %rbp
 6a3de14:	c3                   	ret
 6a3de15:	e8 96 32 08 00       	call   6ac10b0 <__stack_chk_fail@plt>
 6a3de1a:	eb 23                	jmp    6a3de3f <Java_com_roblox_protocols_telemetrybindingsplatforminterface_generated_TelemetryBridge_telemetryData@@LIBROBLOX+0x59419d>
 6a3de1c:	48 89 c3             	mov    %rax,%rbx
 6a3de1f:	48 8b 85 90 fe ff ff 	mov    -0x170(%rbp),%rax
 6a3de26:	48 85 c0             	test   %rax,%rax
 6a3de29:	74 0c                	je     6a3de37 <Java_com_roblox_protocols_telemetrybindingsplatforminterface_generated_TelemetryBridge_telemetryData@@LIBROBLOX+0x594195>
 6a3de2b:	48 8b bd 98 fe ff ff 	mov    -0x168(%rbp),%rdi
 6a3de32:	48 89 fe             	mov    %rdi,%rsi
 6a3de35:	ff d0                	call   *%rax
 6a3de37:	48 89 df             	mov    %rbx,%rdi
 6a3de3a:	e8 71 27 23 fc       	call   2c705b0 <Java_com_google_androidgamesdk_GameActivity_initializeNativeCode@@LIBROBLOX+0x72860>
 6a3de3f:	48 89 c7             	mov    %rax,%rdi
```

At `6a3dddb: call *0x30(%rax)` the host table is `0x404140`; pre-fix its
`+0x30` slot is `host_invoke_GetJavaVM` (`0x402e40`), not `host_invoke_GetEnv`
(`0x402e20`). The gdb markers:

```text
=== 1_8n LIB-GETENV-DISPATCH host_invoke=0x404140 slot30=0x402e40 vm=0x404180 penv=0x7fffffffd420
=== 1_8n WRONG-DISPATCH host_invoke_GetJavaVM rdi(vm)=0x404180 rsi(penv)=0x7fffffffd420
#0  0x0000000000402e40 in ls::(anonymous namespace)::host_invoke_GetJavaVM(JavaVM_*, JavaVM_**) ()
#1  0x00007ffff55e5dde in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#2  0x00007ffff0b510a8 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#3  0x00007ffff0b505e0 in JNI_OnLoad () from recon/tmp/lib/x86_64/libroblox.unpacked.so
```

`host_invoke_GetJavaVM` writes `&g_host_vm` (`0x404180`) into `*penv` and returns
`JNI_VERSION_1_6`. The library then stores `*penv` at `6a3ddec:
mov %rdi,0x18(%rax)` (the TLS env slot) and calls `1fa90eb` to build its own
`JNINativeInterface_` `X`.

### 5.4 The library builds `X` and writes it into the env

```text
### table builder store 0x1fa9db0..0x1fa9dd0
Disassembly of section .text:

0000000001fa9db0 <JNI_OnLoad@@LIBROBLOX+0x1803>:
 1fa9db0:	8d 05 9e 7c aa 04    	lea    0x4aa7c9e(%rip),%eax        # 6a51a54 <Java_com_roblox_protocols_telemetrybindingsplatforminterface_generated_TelemetryBridge_telemetryData@@LIBROBLOX+0x5a7db2>
 1fa9db6:	49 89 86 40 07 00 00 	mov    %rax,0x740(%r14)
 1fa9dbd:	4c 89 33             	mov    %r14,(%rbx)
 1fa9dc0:	48 83 c4 08          	add    $0x8,%rsp
 1fa9dc4:	5b                   	pop    %rbx
 1fa9dc5:	41 5e                	pop    %r14
 1fa9dc7:	41 5f                	pop    %r15
 1fa9dc9:	5d                   	pop    %rbp
 1fa9dca:	c3                   	ret
 1fa9dcb:	cc                   	int3
 1fa9dcc:	cc                   	int3
 1fa9dcd:	cc                   	int3
 1fa9dce:	cc                   	int3
 1fa9dcf:	cc                   	int3

```

`1fa9109: mov (%rbx),%r15` reads `*env`; with the pre-fix env `0x404180` that is
`g_host_vm.functions = 0x7739f08` (the library's own invoke table).
`1fa911a: mov %r15,(%rax)` stores that table in the TLS singleton, and
`1fa9128`.. fill `X` (`r14`) with the four reserved slots copied from the table
and 229 libroblox wrappers. `1fa9db6: mov %rax,0x740(%r14)` sets `X[232]`, and
`1fa9dbd: mov %r14,(%rbx)` writes `X` into `*env` — i.e. into
`g_host_vm.functions` when `env` is the JavaVM. The gdb marker at the crash shows
the result:

```text
=== 1_8n rdi=0x404180 *(rdi)=0x7fffae2e1888
=== 1_8n g_host_vm.functions @0x404180 = 0x7fffae2e1888
```

The three TLS accessors all route through the same `2c6ffe0` pthread/get-specific
helper, so their returns are heap/TLS pointers rather than file vaddrs:

```text
### TLS singleton accessors 0x1fa9dd0..0x1fa9e02
Disassembly of section .text:

0000000001fa9dd0 <JNI_OnLoad@@LIBROBLOX+0x1823>:
 1fa9dd0:	55                   	push   %rbp
 1fa9dd1:	48 89 e5             	mov    %rsp,%rbp
 1fa9dd4:	48 8d 3d 0d 79 05 05 	lea    0x505790d(%rip),%rdi        # 70016e8 <strncat@plt+0x53ff88>
 1fa9ddb:	e8 00 62 cc 00       	call   2c6ffe0 <Java_com_google_androidgamesdk_GameActivity_initializeNativeCode@@LIBROBLOX+0x72290>
 1fa9de0:	5d                   	pop    %rbp
 1fa9de1:	c3                   	ret
 1fa9de2:	cc                   	int3
 1fa9de3:	cc                   	int3
 1fa9de4:	cc                   	int3
 1fa9de5:	cc                   	int3
 1fa9de6:	cc                   	int3
 1fa9de7:	cc                   	int3
 1fa9de8:	cc                   	int3
 1fa9de9:	cc                   	int3
 1fa9dea:	cc                   	int3
 1fa9deb:	cc                   	int3
 1fa9dec:	cc                   	int3
 1fa9ded:	cc                   	int3
 1fa9dee:	cc                   	int3
 1fa9def:	cc                   	int3
 1fa9df0:	55                   	push   %rbp
 1fa9df1:	48 89 e5             	mov    %rsp,%rbp
 1fa9df4:	48 8d 3d cd 78 05 05 	lea    0x50578cd(%rip),%rdi        # 70016c8 <strncat@plt+0x53ff68>
 1fa9dfb:	e8 e0 61 cc 00       	call   2c6ffe0 <Java_com_google_androidgamesdk_GameActivity_initializeNativeCode@@LIBROBLOX+0x72290>
 1fa9e00:	5d                   	pop    %rbp
 1fa9e01:	c3                   	ret

### TLS env accessor 0x1af41e0..0x1af4230
Disassembly of section .text:

0000000001af41e0 <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x1e010>:
 1af41e0:	55                   	push   %rbp
 1af41e1:	48 89 e5             	mov    %rsp,%rbp
 1af41e4:	48 8d 3d bd d4 50 05 	lea    0x550d4bd(%rip),%rdi        # 70016a8 <strncat@plt+0x53ff48>
 1af41eb:	e8 f0 bd 17 01       	call   2c6ffe0 <Java_com_google_androidgamesdk_GameActivity_initializeNativeCode@@LIBROBLOX+0x72290>
 1af41f0:	5d                   	pop    %rbp
 1af41f1:	c3                   	ret
 1af41f2:	55                   	push   %rbp
 1af41f3:	48 89 e5             	mov    %rsp,%rbp
 1af41f6:	41 57                	push   %r15
 1af41f8:	41 56                	push   %r14
 1af41fa:	41 55                	push   %r13
 1af41fc:	41 54                	push   %r12
 1af41fe:	53                   	push   %rbx
 1af41ff:	48 81 ec f8 00 00 00 	sub    $0xf8,%rsp
 1af4206:	89 d3                	mov    %edx,%ebx
 1af4208:	49 89 f6             	mov    %rsi,%r14
 1af420b:	49 89 ff             	mov    %rdi,%r15
 1af420e:	4c 8b 2d eb 23 50 05 	mov    0x55023eb(%rip),%r13        # 6ff6600 <strncat@plt+0x534ea0>
 1af4215:	49 8b 45 00          	mov    0x0(%r13),%rax
 1af4219:	48 89 45 d0          	mov    %rax,-0x30(%rbp)
 1af421d:	4c 8d a5 f0 fe ff ff 	lea    -0x110(%rbp),%r12
 1af4224:	4c 89 e7             	mov    %r12,%rdi
 1af4227:	31 f6                	xor    %esi,%esi
 1af4229:	e8 ce 00 00 00       	call   1af42fc <Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX-0x1def4>
 1af422e:	48                   	rex.W
 1af422f:	63                   	.byte 0x63

### pthread_once/get-specific helper 0x2c6ffe0..0x2c70060
Disassembly of section .text:

0000000002c6ffe0 <Java_com_google_androidgamesdk_GameActivity_initializeNativeCode@@LIBROBLOX+0x72290>:
 2c6ffe0:	41 57                	push   %r15
 2c6ffe2:	41 56                	push   %r14
 2c6ffe4:	41 55                	push   %r13
 2c6ffe6:	41 54                	push   %r12
 2c6ffe8:	53                   	push   %rbx
 2c6ffe9:	48 89 fb             	mov    %rdi,%rbx
 2c6ffec:	4c 8b 6f 10          	mov    0x10(%rdi),%r13
 2c6fff0:	4d 85 ed             	test   %r13,%r13
 2c6fff3:	74 6e                	je     2c70063 <Java_com_google_androidgamesdk_GameActivity_initializeNativeCode@@LIBROBLOX+0x72313>
 2c6fff5:	8b 3d 1d 0f 48 04    	mov    0x4480f1d(%rip),%edi        # 70f0f18 <__stop_ls_rbx_dyninit5@@Base+0x1fb60>
 2c6fffb:	e8 80 f8 e4 03       	call   6abf880 <pthread_getspecific@plt>
 2c70000:	48 85 c0             	test   %rax,%rax
 2c70003:	0f 84 b7 00 00 00    	je     2c700c0 <Java_com_google_androidgamesdk_GameActivity_initializeNativeCode@@LIBROBLOX+0x72370>
 2c70009:	49 89 c6             	mov    %rax,%r14
 2c7000c:	4c 8b 78 08          	mov    0x8(%rax),%r15
 2c70010:	4d 39 ef             	cmp    %r13,%r15
 2c70013:	0f 83 fa 00 00 00    	jae    2c70113 <Java_com_google_androidgamesdk_GameActivity_initializeNativeCode@@LIBROBLOX+0x723c3>
 2c70019:	4d 8d 65 11          	lea    0x11(%r13),%r12
 2c7001d:	49 83 e4 f0          	and    $0xfffffffffffffff0,%r12
 2c70021:	4a 8d 34 e5 f0 ff ff 	lea    -0x10(,%r12,8),%rsi
 2c70028:	ff 
 2c70029:	48 83 c6 10          	add    $0x10,%rsi
 2c7002d:	4c 89 f7             	mov    %r14,%rdi
 2c70030:	e8 fc ad 34 ff       	call   1fbae31 <JNI_OnLoad@@LIBROBLOX+0x12884>
 2c70035:	48 85 c0             	test   %rax,%rax
 2c70038:	0f 84 61 01 00 00    	je     2c7019f <Java_com_google_androidgamesdk_GameActivity_initializeNativeCode@@LIBROBLOX+0x7244f>
 2c7003e:	49 89 c6             	mov    %rax,%r14
 2c70041:	49 83 c4 fe          	add    $0xfffffffffffffffe,%r12
 2c70045:	4a 8d 3c f8          	lea    (%rax,%r15,8),%rdi
 2c70049:	48 83 c7 10          	add    $0x10,%rdi
 2c7004d:	4c 89 e2             	mov    %r12,%rdx
 2c70050:	4c 29 fa             	sub    %r15,%rdx
 2c70053:	48 c1 e2 03          	shl    $0x3,%rdx
 2c70057:	31 f6                	xor    %esi,%esi
 2c70059:	e8 52 fe e4 03       	call   6abfeb0 <memset@plt>
 2c7005e:	e9                   	.byte 0xe9
 2c7005f:	9e                   	sahf
```

`1fa9dd0` returns the `X` singleton (key `0x70016e8`), `1fa9df0` returns the `S`
singleton (key `0x70016c8`), and `1af41e0` returns the TLS env block (key
`0x70016a8`) whose `+0x18` field is the stored `JNIEnv`.

Site A then calls `X[228] = 1fa9f74` (a valid libroblox function), and
`1fa9f74` uses the singleton `S` (the invoke table `0x7739f08`) as if it were a
native table:

```text
=== 1_8n SLOT228-SITE-A rax(table)=0x7fffae2e1888 rax-BASE=0xffffffffbf739888 slot720=0x7ffff0b51f74 rdi(env)=0x404180
=== 1_8n SLOT228-SITE-B rax(table)=0x7ffff62e1f08 rax-BASE=0x7739f08 slot720=0x0 rdi(env)=0x404180
```

`0x7ffff0b51f74 - 0x7fffeeba8000 = 0x1fa9f74` (site A's valid target).
`0x7ffff62e1f08 - 0x7fffeeba8000 = 0x7739f08` (the invoke table at site B), and
`0x7739f08 + 0x720` is past the 8-slot invoke table into zeroed adjacent data.

---

## 6. JNI table slot dump (named, NULL/non-NULL)

Pre-fix `rax` at the crash is `0x7ffff62e1f08 = BASE + 0x7739f08`. The 10-slot
dump from the log:

```text
=== 1_8n rax 10 slots ===
0x7ffff62e1f08:	0x0000000000000000	0x0000000000000000
0x7ffff62e1f18:	0x0000000000000000	0x00007ffff55e5ba6
0x7ffff62e1f28:	0x00007ffff55e5e48	0x00007ffff55e6064
0x7ffff62e1f38:	0x00007ffff55e5ce8	0x00007ffff55e6202
0x7ffff62e1f48:	0x0000000000404140	0x0000000000000101
```

Named map (libroblox `JNIInvokeInterface_` at `0x7739f08`):

| Slot | Offset | Name | Value | File vaddr / note |
|---|---|---|---|---|
| 0 | `0x00` | `reserved0` | `0` | reserved |
| 1 | `0x08` | `reserved1` | `0` | reserved |
| 2 | `0x10` | `reserved2` | `0` | reserved |
| 3 | `0x18` | `DestroyJavaVM` | `0x7ffff55e5ba6` | `0x6a3dba6` |
| 4 | `0x20` | `AttachCurrentThread` | `0x7ffff55e5e48` | `0x6a3de48` |
| 5 | `0x28` | `DetachCurrentThread` | `0x7ffff55e6064` | `0x6a3e064` |
| 6 | `0x30` | `GetEnv` | `0x7ffff55e5ce8` | `0x6a3dce8` |
| 7 | `0x38` | `AttachCurrentThreadAsDaemon` | `0x7ffff55e6202` | `0x6a3e202` |
| 8 | `0x40` | adjacent saved host table | `0x404140` | `g_host_invoke` (launcher) |

The failing native slot is outside this 8-slot invoke table:

```text
=== 1_8n slot228(rax+0x720)=0x0
```

The host invoke table's real `GetEnv` slot is at `+0x30`, and pre-fix it held
`host_invoke_GetJavaVM`:

```text
=== 1_8n saved_host_invoke @(BASE+0x7739f48) = 0x404140
=== 1_8n host_invoke table slot30 @0x404140+0x30 = 0x402e40
=== 1_8n host_invoke_GetEnv=0x402e20 host_invoke_GetJavaVM=0x402e40
```

Post-fix, the same slot is a full `JNINativeInterface_` whose slot 228 is
non-NULL and named:

```text
=== 1_8n_AFTER LIB-GETENV-DISPATCH host_invoke=0x405880 slot30=0x402e20 vm=0x4058c0 penv=0x7fffffffd420
=== 1_8n_AFTER CORRECT-DISPATCH host_invoke_GetEnv hit=1 vm=0x4058c0 penv=0x7fffffffd420
=== 1_8n_AFTER SLOT228-SITE-B rax(table)=0x405120 slot720=0x402ef0 rdi(env)=0x405110
ls::(anonymous namespace)::host_native_ExceptionCheck(JNIEnv_*) in section .text of /var/home/xvolfic/roblox-android-executor/build/src/rbx_launcher
=== 1_8n_AFTER HOST-EXCEPTIONCHECK hit=1 env=0x405110
=== 1_8n_AFTER SLOT228-RETURNED rax=0x0
```

`0x405120` is the launcher's `g_host_native`, `0x402ef0` is
`host_native_ExceptionCheck`, and `0x405110` is `g_host_env` (all absolute,
non-PIE). The call returns `0` (`JNI_FALSE`) six times and the program continues
past the former crash.

---

## 7. Classification

**`H1-CONFIRMED` — a NULL JNI function-pointer slot was left by the shim.**

The causal chain, with the adjacent markers:

1. The launcher populated the shim globals before `dlopen` and passed
   `vm = &g_host_vm` (`0x404180`). This refutes H2:

   ```text
   === 1_8n WRAPPER-INSTALL vm=0x404180 installed_functions=0x7ffff62e1f08 file=0x7739f08
   === 1_8n WRAPPER-INSTALL saved_host_invoke[0x7739f48]=0x404140
   ```

2. The library called `GetEnv` at the real ABI offset `0x30`, but the vendored
   `JNIInvokeInterface_` placed `GetJavaVM` there:

   ```text
   === 1_8n LIB-GETENV-DISPATCH host_invoke=0x404140 slot30=0x402e40 vm=0x404180 penv=0x7fffffffd420
   === 1_8n WRONG-DISPATCH host_invoke_GetJavaVM rdi(vm)=0x404180 rsi(penv)=0x7fffffffd420
   ```

   `0x402e40` is `host_invoke_GetJavaVM`; the correct `GetEnv` is `0x402e20`:

   ```text
   === 1_8n host_invoke_GetEnv=0x402e20 host_invoke_GetJavaVM=0x402e40
   ```

3. `host_invoke_GetJavaVM` returned `&g_host_vm` as the `JNIEnv`, so the library
   read `g_host_vm.functions` as `env->functions` and later used the 8-slot
   invoke table as a 233-slot native table:

   ```text
   === 1_8n rdi=0x404180 *(rdi)=0x7fffae2e1888
   === 1_8n g_host_vm.functions @0x404180 = 0x7fffae2e1888
   === 1_8n SLOT228-SITE-B rax(table)=0x7ffff62e1f08 rax-BASE=0x7739f08 slot720=0x0 rdi(env)=0x404180
   ```

4. Slot 228 of that table is NULL, so `call *0x720(%rax)` jumped to `0x0`:

   ```text
   === 1_8n slot228(rax+0x720)=0x0
   === 1_8n RIP = 0x0
   === 1_8n RET-ADDR = 0x7ffff0b5201a file=0x1faa01a
   ```

**H2 refuted:** the launcher created and populated `g_host_vm`, `g_host_invoke`,
and `g_host_native` before `dlopen`; the gdb marker shows `vm=0x404180` and
`saved_host_invoke=0x404140`, not a zero global.

**H3 refuted:** the failing transfer is an indirect call through a data-table
slot, not a relocation. `nm -D` shows the two anchors are defined, and the gdb
`RET-ADDR` is `0x1faa01a` (the instruction after `1faa014`):

```text
0000000001b121f0 T Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent@@LIBROBLOX
0000000001fa85ad T JNI_OnLoad@@LIBROBLOX

```

**OTHER refuted:** the NULL slot is at the exact JNI index 228 (`ExceptionCheck`)
and the dispatch error is the shim's invoke-table layout, so the failure is
inside `src/jni_shim/**`, not an unrelated instruction path.

---

## 8. Proposed fix, tests, and verifier reprobe

### 8.1 Fix location

**Fix location (exactly one file, one function):**
`src/jni_shim/jni_shim.cpp` — `ls::JniState::hostJavaVM()`.

`hostJavaVM()` is the single behavioral fix point: it installs the
`JNIInvokeInterface_` with the real ABI layout, populates every slot of the
233-slot `JNINativeInterface_` (slot 228 = `host_native_ExceptionCheck`), and
points `g_host_env.functions` at that table. It consumes the ABI declarations in
the same module's `jni.h`: `JNIInvokeInterface_` is 3 reserved `void*` + 5
functions, `JNINativeInterface_` is 233 slots, and `JNIEnv` is the C++
`_JNIEnv` wrapper whose first member is `functions`. Those declarations only
describe the ABI; all table population behavior is in `hostJavaVM()`.

The fix removes the two root causes:

- `GetEnv` is now at `JNIInvokeInterface_ + 0x30` (was `+0x28`), so the library
  reaches `host_invoke_GetEnv` and gets a real env.
- `GetEnv`/`AttachCurrentThread` now return `&g_host_env`, a `_JNIEnv` wrapper
  whose `functions` is the full native table, so `env->functions[228]` is
  `host_native_ExceptionCheck` rather than zero.

### 8.2 Diff

```diff
diff --git a/src/jni_shim/jni/jni.h b/src/jni_shim/jni/jni.h
index 1ca9a72..f785f28 100644
--- a/src/jni_shim/jni/jni.h
+++ b/src/jni_shim/jni/jni.h
@@ -6,6 +6,16 @@
 // before Phase 3 Luau execution.
 //
 // UNVERIFIED: this header is a hand-written stand-in, not the real NDK jni.h.
+//
+// Phase 1.8n: the interface layouts below now match the real JNI ABI:
+//   * JNIInvokeInterface_: 3 reserved void* slots then 5 functions
+//     (DestroyJavaVM, AttachCurrentThread, DetachCurrentThread, GetEnv,
+//     AttachCurrentThreadAsDaemon). GetEnv is at byte offset 0x30.
+//   * JNINativeInterface_: 4 reserved void* slots then 229 functions.
+//     ExceptionCheck is slot 228, at byte offset 0x720.
+//   * JNIEnv uses the C++ _JNIEnv layout: a pointer to a wrapper whose first
+//     field is the JNINativeInterface_ table pointer. libroblox consumes this
+//     form (it reads env->functions before indexing the table).
 
 #ifndef JNI_H_HOST_STANDIN
 #define JNI_H_HOST_STANDIN
@@ -34,33 +44,45 @@ typedef jobject jstring;
 typedef jobject jarray;
 typedef jobject jthrowable;
 typedef jobject jweak;
+typedef void *jmethodID;
+typedef void *jfieldID;
+
+struct JNINativeInterface_;
 
-typedef const struct JNINativeInterface_ *JNIEnv;
+// C++ JNIEnv layout: JNIEnv is a pointer to a wrapper whose first member is the
+// function table. (In the C ABI JNIEnv is the table pointer itself; the Android
+// C++ headers use the wrapper form, which is what libroblox consumes.)
+struct JNIEnv_;
+typedef struct JNIEnv_ *JNIEnv;
 
 struct JavaVM_ {
     const struct JNIInvokeInterface_ *functions;
 };
 typedef struct JavaVM_ JavaVM;
 
+// Real JNIInvokeInterface_ layout: three reserved void* slots, then the five
+// JavaVM functions. GetEnv is at byte offset 0x30 (slot 6).
 struct JNIInvokeInterface_ {
-    jint reserved0;
-    jint reserved1;
-    jint reserved2;
+    void *reserved0;
+    void *reserved1;
+    void *reserved2;
     jint (JNICALL *DestroyJavaVM)(JavaVM *vm);
     jint (JNICALL *AttachCurrentThread)(JavaVM *vm, void **penv, void *args);
     jint (JNICALL *DetachCurrentThread)(JavaVM *vm);
     jint (JNICALL *GetEnv)(JavaVM *vm, void **penv, jint version);
-    jint (JNICALL *GetJavaVM)(JavaVM *vm, JavaVM **pvm);
     jint (JNICALL *AttachCurrentThreadAsDaemon)(JavaVM *vm, void **penv, void *args);
 };
 
+struct JNIEnv_ {
+    const struct JNINativeInterface_ *functions;
+};
+
+// Real JNINativeInterface_ shape: 4 reserved void* slots followed by 229
+// function slots. Kept as a raw slot array so the byte offsets match the ABI
+// exactly (slot N is at byte offset N * sizeof(void*)).
+typedef void (JNICALL *JNIGenericFn)(void);
 struct JNINativeInterface_ {
-    jint reserved0;
-    jint reserved1;
-    jint reserved2;
-    jint (JNICALL *GetVersion)(JNIEnv *env, jint *result);
-    jint (JNICALL *GetEnv)(JavaVM *vm, void **penv, jint version);
-    jint (JNICALL *GetJavaVM)(JavaVM *vm, JavaVM **pvm);
+    JNIGenericFn slots[233];
 };
 
 #define JNI_VERSION_1_6 0x00010006
diff --git a/src/jni_shim/jni_shim.cpp b/src/jni_shim/jni_shim.cpp
index 789e30f..bf8ee7d 100644
--- a/src/jni_shim/jni_shim.cpp
+++ b/src/jni_shim/jni_shim.cpp
@@ -1,5 +1,6 @@
 #include "jni_shim.h"
 
+#include <cstddef>
 #include <mutex>
 
 namespace ls {
@@ -9,78 +10,177 @@ namespace {
 JavaVM g_host_vm;
 JNIInvokeInterface_ g_host_invoke;
 JNINativeInterface_ g_host_native;
+JNIEnv_ g_host_env;
+
+// JNINativeInterface_ slot indices from the JNI 1.6 specification. Slots 0-3
+// are reserved; the 229 function slots start at index 4.
+enum NativeSlot : int {
+    kGetVersion = 4,
+    kFindClass = 6,
+    kExceptionOccurred = 15,
+    kExceptionDescribe = 16,
+    kExceptionClear = 17,
+    kNewGlobalRef = 21,
+    kDeleteGlobalRef = 22,
+    kDeleteLocalRef = 23,
+    kIsSameObject = 24,
+    kNewLocalRef = 25,
+    kEnsureLocalCapacity = 26,
+    kGetMethodID = 33,
+    kGetStaticMethodID = 113,
+    kGetJavaVM = 219,
+    kExceptionCheck = 228,
+    kNewDirectByteBuffer = 229,
+    kGetDirectBufferAddress = 230,
+    kGetDirectBufferCapacity = 231,
+    kGetObjectRefType = 232,
+};
+
+static_assert(sizeof(JNIInvokeInterface_) == 8 * sizeof(void *),
+              "JNIInvokeInterface_ must be exactly 8 pointer-sized slots");
+static_assert(offsetof(JNIInvokeInterface_, GetEnv) == 0x30,
+              "JNIInvokeInterface_::GetEnv must be at byte offset 0x30");
+static_assert(offsetof(JNIInvokeInterface_, AttachCurrentThreadAsDaemon) == 0x38,
+              "JNIInvokeInterface_::AttachCurrentThreadAsDaemon must be at 0x38");
+static_assert(sizeof(JNINativeInterface_) == 233 * sizeof(void *),
+              "JNINativeInterface_ must be exactly 233 pointer-sized slots");
+static_assert(offsetof(JNINativeInterface_, slots[228]) == 0x720,
+              "JNINativeInterface_ slot 228 (ExceptionCheck) must be at 0x720");
+static_assert(offsetof(JNIEnv_, functions) == 0,
+              "JNIEnv_::functions must be the first member");
+
+// ---------------------------------------------------------------------------
+// JavaVM (JNIInvokeInterface_) stand-ins.
+// ---------------------------------------------------------------------------
 
 jint host_invoke_DestroyJavaVM(JavaVM*) {
     // UNVERIFIED: benign stand-in return value for the Phase 1 host stand-in.
-    return JNI_VERSION_1_6;
+    return JNI_OK;
 }
 
 jint host_invoke_AttachCurrentThread(JavaVM*, void** penv, void* args) {
-    // Phase 1: bind the host JNIEnv table into the attach context.
+    // Phase 1: bind the host JNIEnv wrapper into the attach context.
     // UNVERIFIED: benign stand-in behaviour.
     // JavaVMAttachArgs are accepted for contract fidelity but not interpreted.
     (void)args;
     if (penv != nullptr) {
-        *penv = reinterpret_cast<void*>(&g_host_native);
+        *penv = static_cast<void*>(&g_host_env);
     }
-    return JNI_VERSION_1_6;
+    return JNI_OK;
 }
 
 jint host_invoke_DetachCurrentThread(JavaVM*) {
     // UNVERIFIED: benign stand-in return value for the Phase 1 host stand-in.
-    return JNI_VERSION_1_6;
+    return JNI_OK;
 }
 
 jint host_invoke_GetEnv(JavaVM*, void** penv, jint) {
-    // Phase 1: bind the host JNIEnv table into the caller context.
+    // Phase 1: bind the host JNIEnv wrapper into the caller context.
     // UNVERIFIED: benign stand-in behaviour; real ART would validate the version.
     if (penv != nullptr) {
-        *penv = reinterpret_cast<void*>(&g_host_native);
+        *penv = static_cast<void*>(&g_host_env);
     }
-    return JNI_VERSION_1_6;
-}
-
-jint host_invoke_GetJavaVM(JavaVM*, JavaVM** pvm) {
-    // UNVERIFIED: benign stand-in behaviour for the Phase 1 host stand-in.
-    if (pvm != nullptr) {
-        *pvm = &g_host_vm;
-    }
-    return JNI_VERSION_1_6;
+    return JNI_OK;
 }
 
 jint host_invoke_AttachCurrentThreadAsDaemon(JavaVM*, void** penv, void* args) {
-    // Phase 1: bind the host JNIEnv table into the daemon context.
+    // Phase 1: bind the host JNIEnv wrapper into the daemon context.
     // UNVERIFIED: benign stand-in behaviour.
     // JavaVMAttachArgs are accepted for contract fidelity but not interpreted.
     (void)args;
     if (penv != nullptr) {
-        *penv = reinterpret_cast<void*>(&g_host_native);
+        *penv = static_cast<void*>(&g_host_env);
     }
-    return JNI_VERSION_1_6;
+    return JNI_OK;
+}
+
+// ---------------------------------------------------------------------------
+// JNIEnv (JNINativeInterface_) stand-ins.
+//
+// Every slot is populated so a library that indexes the table can never reach
+// a NULL function pointer. Slots without a meaningful host implementation point
+// at host_native_Unimplemented, which returns 0 (null/false/JNI_OK).
+// ---------------------------------------------------------------------------
+
+jint host_native_Unimplemented() {
+    return 0;
 }
 
-jint host_native_GetVersion(JNIEnv*, jint* result) {
-    // UNVERIFIED: benign stand-in behaviour for the Phase 1 host stand-in.
+jint host_native_GetVersion(JNIEnv, jint* result) {
     if (result != nullptr) {
         *result = JNI_VERSION_1_6;
     }
     return JNI_VERSION_1_6;
 }
 
-jint host_native_GetEnv(JavaVM*, void** penv, jint) {
-    // UNVERIFIED: benign stand-in behaviour for the Phase 1 host stand-in.
-    if (penv != nullptr) {
-        *penv = reinterpret_cast<void*>(&g_host_native);
-    }
-    return JNI_VERSION_1_6;
+jclass host_native_FindClass(JNIEnv, const char*) {
+    // UNVERIFIED: no host class loader exists in the Phase 1 stand-in.
+    return nullptr;
+}
+
+jthrowable host_native_ExceptionOccurred(JNIEnv) {
+    return nullptr;
+}
+
+void host_native_ExceptionDescribe(JNIEnv) {}
+
+void host_native_ExceptionClear(JNIEnv) {}
+
+jobject host_native_NewGlobalRef(JNIEnv, jobject obj) {
+    // Phase 1: the host stand-in has no global-reference table; pass through.
+    return obj;
 }
 
-jint host_native_GetJavaVM(JavaVM*, JavaVM** pvm) {
-    // UNVERIFIED: benign stand-in behaviour for the Phase 1 host stand-in.
+void host_native_DeleteGlobalRef(JNIEnv, jobject) {}
+
+void host_native_DeleteLocalRef(JNIEnv, jobject) {}
+
+jboolean host_native_IsSameObject(JNIEnv, jobject a, jobject b) {
+    return (a == b) ? JNI_TRUE : JNI_FALSE;
+}
+
+jobject host_native_NewLocalRef(JNIEnv, jobject obj) {
+    return obj;
+}
+
+jint host_native_EnsureLocalCapacity(JNIEnv, jint) {
+    return JNI_OK;
+}
+
+jmethodID host_native_GetMethodID(JNIEnv, jclass, const char*, const char*) {
+    return nullptr;
+}
+
+jmethodID host_native_GetStaticMethodID(JNIEnv, jclass, const char*, const char*) {
+    return nullptr;
+}
+
+jint host_native_GetJavaVM(JNIEnv, JavaVM** pvm) {
     if (pvm != nullptr) {
         *pvm = &g_host_vm;
     }
-    return JNI_VERSION_1_6;
+    return JNI_OK;
+}
+
+jboolean host_native_ExceptionCheck(JNIEnv) {
+    // Phase 1: the stand-in never raises a pending Java exception.
+    return JNI_FALSE;
+}
+
+jobject host_native_NewDirectByteBuffer(JNIEnv, void*, jlong) {
+    return nullptr;
+}
+
+void* host_native_GetDirectBufferAddress(JNIEnv, jobject) {
+    return nullptr;
+}
+
+jlong host_native_GetDirectBufferCapacity(JNIEnv, jobject) {
+    return -1;
+}
+
+jint host_native_GetObjectRefType(JNIEnv, jobject) {
+    return 0;  // JNIInvalidRefType
 }
 
 }  // namespace
@@ -108,21 +208,72 @@ JavaVM* JniState::hostJavaVM() {
     //   tables. Used when no ART-backed VM is available on the Linux host.
     // UNVERIFIED: this is a Phase 1 stand-in, not a real ART runtime; the real
     //   libjnivm integration or ART substitute is a Phase 2/3 concern.
+    //
+    // Phase 1.8n: the tables use the real JNI ABI layout. GetEnv is reached at
+    //   JNIInvokeInterface_ offset 0x30 and returns a C++ _JNIEnv wrapper whose
+    //   functions table has all 233 slots populated (slot 228 is ExceptionCheck
+    //   at offset 0x720).
 
+    g_host_invoke.reserved0 = nullptr;
+    g_host_invoke.reserved1 = nullptr;
+    g_host_invoke.reserved2 = nullptr;
     g_host_invoke.DestroyJavaVM = &host_invoke_DestroyJavaVM;
     g_host_invoke.AttachCurrentThread = &host_invoke_AttachCurrentThread;
     g_host_invoke.DetachCurrentThread = &host_invoke_DetachCurrentThread;
     g_host_invoke.GetEnv = &host_invoke_GetEnv;
-    g_host_invoke.GetJavaVM = &host_invoke_GetJavaVM;
     g_host_invoke.AttachCurrentThreadAsDaemon = &host_invoke_AttachCurrentThreadAsDaemon;
     g_host_vm.functions = &g_host_invoke;
 
-    g_host_native.GetVersion = &host_native_GetVersion;
-    g_host_native.GetEnv = &host_native_GetEnv;
-    g_host_native.GetJavaVM = &host_native_GetJavaVM;
+    for (auto& slot : g_host_native.slots) {
+        slot = nullptr;
+    }
+    for (int i = 4; i < 233; ++i) {
+        g_host_native.slots[i] =
+            reinterpret_cast<JNIGenericFn>(&host_native_Unimplemented);
+    }
+    g_host_native.slots[kGetVersion] =
+        reinterpret_cast<JNIGenericFn>(&host_native_GetVersion);
+    g_host_native.slots[kFindClass] =
+        reinterpret_cast<JNIGenericFn>(&host_native_FindClass);
+    g_host_native.slots[kExceptionOccurred] =
+        reinterpret_cast<JNIGenericFn>(&host_native_ExceptionOccurred);
+    g_host_native.slots[kExceptionDescribe] =
+        reinterpret_cast<JNIGenericFn>(&host_native_ExceptionDescribe);
+    g_host_native.slots[kExceptionClear] =
+        reinterpret_cast<JNIGenericFn>(&host_native_ExceptionClear);
+    g_host_native.slots[kNewGlobalRef] =
+        reinterpret_cast<JNIGenericFn>(&host_native_NewGlobalRef);
+    g_host_native.slots[kDeleteGlobalRef] =
+        reinterpret_cast<JNIGenericFn>(&host_native_DeleteGlobalRef);
+    g_host_native.slots[kDeleteLocalRef] =
+        reinterpret_cast<JNIGenericFn>(&host_native_DeleteLocalRef);
+    g_host_native.slots[kIsSameObject] =
+        reinterpret_cast<JNIGenericFn>(&host_native_IsSameObject);
+    g_host_native.slots[kNewLocalRef] =
+        reinterpret_cast<JNIGenericFn>(&host_native_NewLocalRef);
+    g_host_native.slots[kEnsureLocalCapacity] =
+        reinterpret_cast<JNIGenericFn>(&host_native_EnsureLocalCapacity);
+    g_host_native.slots[kGetMethodID] =
+        reinterpret_cast<JNIGenericFn>(&host_native_GetMethodID);
+    g_host_native.slots[kGetStaticMethodID] =
+        reinterpret_cast<JNIGenericFn>(&host_native_GetStaticMethodID);
+    g_host_native.slots[kGetJavaVM] =
+        reinterpret_cast<JNIGenericFn>(&host_native_GetJavaVM);
+    g_host_native.slots[kExceptionCheck] =
+        reinterpret_cast<JNIGenericFn>(&host_native_ExceptionCheck);
+    g_host_native.slots[kNewDirectByteBuffer] =
+        reinterpret_cast<JNIGenericFn>(&host_native_NewDirectByteBuffer);
+    g_host_native.slots[kGetDirectBufferAddress] =
+        reinterpret_cast<JNIGenericFn>(&host_native_GetDirectBufferAddress);
+    g_host_native.slots[kGetDirectBufferCapacity] =
+        reinterpret_cast<JNIGenericFn>(&host_native_GetDirectBufferCapacity);
+    g_host_native.slots[kGetObjectRefType] =
+        reinterpret_cast<JNIGenericFn>(&host_native_GetObjectRefType);
+
+    g_host_env.functions = &g_host_native;
 
     g_vm = &g_host_vm;
-    g_env = &g_host_native;
+    g_env = &g_host_env;
     return g_vm;
 }
 
```

### 8.3 Tests

```text
Test project /var/home/xvolfic/roblox-android-executor/build
    Start 1: extract_recon_selftest
1/6 Test #1: extract_recon_selftest ...........   Passed    0.21 sec
    Start 2: launcher_smoke_test
2/6 Test #2: launcher_smoke_test ..............   Passed    1.09 sec
    Start 3: offset_dumper_smoke_test
3/6 Test #3: offset_dumper_smoke_test .........   Passed    0.34 sec
    Start 4: gles_stub_test
4/6 Test #4: gles_stub_test ...................   Passed    0.20 sec
    Start 5: unpack_relocs_test
5/6 Test #5: unpack_relocs_test ...............   Passed    6.77 sec
    Start 6: flags_check
6/6 Test #6: flags_check ......................   Passed    0.47 sec

100% tests passed out of 6

Total Test time (real) =   9.08 sec
```

`100% tests passed out of 6` inside `rbx-dev`.

### 8.4 Verifier reprobe

The verifier reprobe is `recon/logs/probe_1_8n_after.gdb`; the full output is
`recon/logs/probe_1_8n_after.log`. Key markers:

```text
=== 1_8n_AFTER BASE = 0x7fffeeba8000
=== 1_8n_AFTER WRAPPER-INSTALL vm=0x4058c0 installed_functions=0x7ffff62e1f08 file=0x7739f08
=== 1_8n_AFTER saved_host_invoke[0x7739f48]=0x405880
=== 1_8n_AFTER LIB-GETENV-DISPATCH host_invoke=0x405880 slot30=0x402e20 vm=0x4058c0 penv=0x7fffffffd420
=== 1_8n_AFTER CORRECT-DISPATCH host_invoke_GetEnv hit=1 vm=0x4058c0 penv=0x7fffffffd420
=== 1_8n_AFTER SLOT228-SITE-B rax(table)=0x405120 slot720=0x402ef0 rdi(env)=0x405110
ls::(anonymous namespace)::host_native_ExceptionCheck(JNIEnv_*) in section .text of /var/home/xvolfic/roblox-android-executor/build/src/rbx_launcher
=== 1_8n_AFTER HOST-EXCEPTIONCHECK hit=1 env=0x405110
=== 1_8n_AFTER SLOT228-RETURNED rax=0x0
...
=== 1_8n_AFTER hits getenv=3 slot228=6 exceptioncheck=6
```

The former NULL indirect call is gone: `slot30` is `host_invoke_GetEnv`
(`0x402e20`), `slot720` is `host_native_ExceptionCheck` (`0x402ef0`), and the
call returns `0` six times. The reprobe then hits a **different** wall:
`SIGSEGV` inside glibc `pthread_getattr_np` during deeper init, with
`rip=0x7ffff7a8f1eb` (a libc address, not `0x0`). That is out of scope for 1.8n
and is not the NULL indirect call this gate diagnosed.

Full post-fix reprobe:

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
dl_open_worker_begin (a=0x7fffffffd120) at dl-open.c:733
warning: 733	dl-open.c: No such file or directory
=== 1_8n_AFTER BASE = 0x7fffeeba8000
Breakpoint 2 at 0x7ffff0b5104d
Breakpoint 3 at 0x7ffff55e5ddb
Breakpoint 4 at 0x402e20
Breakpoint 5 at 0x7ffff0b52014
Breakpoint 6 at 0x7ffff0b5201a
Breakpoint 7 at 0x402ef0
=== 1_8n_AFTER WRAPPER-INSTALL vm=0x4058c0 installed_functions=0x7ffff62e1f08 file=0x7739f08
=== 1_8n_AFTER saved_host_invoke[0x7739f48]=0x405880
=== 1_8n_AFTER LIB-GETENV-DISPATCH host_invoke=0x405880 slot30=0x402e20 vm=0x4058c0 penv=0x7fffffffd420
=== 1_8n_AFTER CORRECT-DISPATCH host_invoke_GetEnv hit=1 vm=0x4058c0 penv=0x7fffffffd420
=== 1_8n_AFTER SLOT228-SITE-B rax(table)=0x405120 slot720=0x402ef0 rdi(env)=0x405110
ls::(anonymous namespace)::host_native_ExceptionCheck(JNIEnv_*) in section .text of /var/home/xvolfic/roblox-android-executor/build/src/rbx_launcher
=== 1_8n_AFTER HOST-EXCEPTIONCHECK hit=1 env=0x405110
=== 1_8n_AFTER SLOT228-RETURNED rax=0x0
=== 1_8n_AFTER LIB-GETENV-DISPATCH host_invoke=0x405880 slot30=0x402e20 vm=0x4058c0 penv=0x7fffffffd3d8
=== 1_8n_AFTER CORRECT-DISPATCH host_invoke_GetEnv hit=2 vm=0x4058c0 penv=0x7fffffffd3d8
=== 1_8n_AFTER SLOT228-SITE-B rax(table)=0x405120 slot720=0x402ef0 rdi(env)=0x405110
ls::(anonymous namespace)::host_native_ExceptionCheck(JNIEnv_*) in section .text of /var/home/xvolfic/roblox-android-executor/build/src/rbx_launcher
=== 1_8n_AFTER HOST-EXCEPTIONCHECK hit=2 env=0x405110
=== 1_8n_AFTER SLOT228-RETURNED rax=0x0
=== 1_8n_AFTER SLOT228-SITE-B rax(table)=0x405120 slot720=0x402ef0 rdi(env)=0x405110
ls::(anonymous namespace)::host_native_ExceptionCheck(JNIEnv_*) in section .text of /var/home/xvolfic/roblox-android-executor/build/src/rbx_launcher
=== 1_8n_AFTER HOST-EXCEPTIONCHECK hit=3 env=0x405110
=== 1_8n_AFTER SLOT228-RETURNED rax=0x0
=== 1_8n_AFTER LIB-GETENV-DISPATCH host_invoke=0x405880 slot30=0x402e20 vm=0x4058c0 penv=0x7fffffffd3d8
=== 1_8n_AFTER CORRECT-DISPATCH host_invoke_GetEnv hit=3 vm=0x4058c0 penv=0x7fffffffd3d8
=== 1_8n_AFTER SLOT228-SITE-B rax(table)=0x405120 slot720=0x402ef0 rdi(env)=0x405110
ls::(anonymous namespace)::host_native_ExceptionCheck(JNIEnv_*) in section .text of /var/home/xvolfic/roblox-android-executor/build/src/rbx_launcher
=== 1_8n_AFTER HOST-EXCEPTIONCHECK hit=4 env=0x405110
=== 1_8n_AFTER SLOT228-RETURNED rax=0x0
=== 1_8n_AFTER SLOT228-SITE-B rax(table)=0x405120 slot720=0x402ef0 rdi(env)=0x405110
ls::(anonymous namespace)::host_native_ExceptionCheck(JNIEnv_*) in section .text of /var/home/xvolfic/roblox-android-executor/build/src/rbx_launcher
=== 1_8n_AFTER HOST-EXCEPTIONCHECK hit=5 env=0x405110
=== 1_8n_AFTER SLOT228-RETURNED rax=0x0
=== 1_8n_AFTER SLOT228-SITE-B rax(table)=0x405120 slot720=0x402ef0 rdi(env)=0x405110
ls::(anonymous namespace)::host_native_ExceptionCheck(JNIEnv_*) in section .text of /var/home/xvolfic/roblox-android-executor/build/src/rbx_launcher
=== 1_8n_AFTER HOST-EXCEPTIONCHECK hit=6 env=0x405110
=== 1_8n_AFTER SLOT228-RETURNED rax=0x0
[liblog] W JNIMain: Failed to find LoggingProtocol class, process timestamps will be inaccurate. Check proguard config.

Program received signal SIGSEGV, Segmentation fault.
0x00007ffff7a8f1eb in pthread_getattr_np@GLIBC_2.2.5 () from /usr/lib64/libc.so.6
=== 1_8n_AFTER AT-STOP ===
=== 1_8n_AFTER hits getenv=3 slot228=6 exceptioncheck=6
#0  0x00007ffff7a8f1eb in pthread_getattr_np@GLIBC_2.2.5 () from /usr/lib64/libc.so.6
#1  0x00007ffff5608b07 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#2  0x00007ffff0b54fb9 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#3  0x00007ffff0695868 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#4  0x00007ffff0691942 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#5  0x00007ffff06915ce in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#6  0x00007ffff06914f5 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#7  0x00007ffff069c0d0 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#8  0x00007ffff0b539ad in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#9  0x00007ffff55dd812 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#10 0x00007ffff0b54f67 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
#11 0x00007ffff0b53365 in ?? () from recon/tmp/lib/x86_64/libroblox.unpacked.so
=== 1_8n_AFTER RIP = 0x7ffff7a8f1eb
rip            0x7ffff7a8f1eb      0x7ffff7a8f1eb <pthread_getattr_np@GLIBC_2.2.5+91>
rax            0x0                 0
rdi            0x7fffffffce30      140737488342576
rbx            0x7fffffffcea0      140737488342688
```
