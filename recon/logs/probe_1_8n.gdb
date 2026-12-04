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
