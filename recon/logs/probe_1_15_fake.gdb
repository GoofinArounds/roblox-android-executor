set pagination off
set confirm off
set width 0
set debuginfod enabled off
set breakpoint pending on
set env LD_LIBRARY_PATH=build/android_stubs
handle SIGSEGV stop print nopass
handle SIGABRT stop print nopass

break JNI_OnLoad
run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so --drive-app
set $b = (unsigned long)&Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent - 0x1b121f0
printf "=== 1_15 BASE = 0x%lx\n", $b
printf "=== 1_15 FLAG-BEFORE 708c1f0 = 0x%x\n", *(unsigned char *)($b + 0x708c1f0)
printf "=== 1_15 SINGLETON-BEFORE 73dc000 = 0x%lx\n", *(unsigned long *)($b + 0x73dc000)
printf "=== 1_15 VTABLE-BEFORE 6f58f88+0x10 = 0x%lx\n", *(unsigned long *)($b + 0x6f58f88 + 0x10)
printf "=== 1_15 VTABLE-BEFORE 6f58f88+0xa8 = 0x%lx\n", *(unsigned long *)($b + 0x6f58f88 + 0xa8)
# Force flag = 1
set *(unsigned char *)($b + 0x708c1f0) = 1
# Patch vtable slot2 (+0x10) and slot21 (+0xa8) to point to safe function
set *(unsigned long *)($b + 0x6f58f88 + 0x10) = $b + 0x2c705b0
set *(unsigned long *)($b + 0x6f58f88 + 0xa8) = $b + 0x2c705b0
printf "=== 1_15 FORCED 708c1f0=0x%x\n", *(unsigned char *)($b + 0x708c1f0)
printf "=== 1_15 PATCHED vtable+0x10 = 0x%lx\n", *(unsigned long *)($b + 0x6f58f88 + 0x10)
printf "=== 1_15 PATCHED vtable+0xa8 = 0x%lx\n", *(unsigned long *)($b + 0x6f58f88 + 0xa8)
# Force 0x73dc000 = &0x73dc0c0
set *(unsigned long *)($b + 0x73dc000) = $b + 0x73dc0c0
printf "=== 1_15 FORCED 73dc000 = 0x%lx\n", *(unsigned long *)($b + 0x73dc000)
delete 1

break *($b + 0x2c79bb2)
commands
silent
printf "=== 1_15 AT-2c79bb2 tid=%d rax(vtable)=0x%lx\n", $_thread, $rax
printf "=== 1_15 AT-2c79bb2 calling slot2 at 0x%lx\n", *(unsigned long *)($rax + 0x10)
continue
end

break *($b + 0x2c79c7c)
commands
silent
printf "=== 1_15 CRASH-2c79c7c tid=%d rdi=0x%lx\n", $_thread, $rdi
printf "=== 1_15 CRASH-2c79c7c *(rdi)=0x%lx\n", *(unsigned long *)$rdi
printf "=== 1_15 CRASH-2c79c7c *(*(rdi)+0xa8)=0x%lx\n", *(unsigned long *)(*(unsigned long *)$rdi + 0xa8)
continue
end

break *($b + 0x242cc9c)
commands
silent
printf "=== 1_15 ORIGINAL-CRASH-242cc9c tid=%d r14=0x%lx\n", $_thread, $r14
continue
end

continue
printf "=== 1_15 STOP RIP-BASE = 0x%lx\n", $rip - $b
printf "=== 1_15 SINGLETON-AFTER-RUN 73dc000 = 0x%lx\n", *(unsigned long *)($b + 0x73dc000)
bt 8
