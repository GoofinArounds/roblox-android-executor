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
printf "=== 1_15 FLAG-BEFORE 708c0d8 = 0x%x\n", *(unsigned char *)($b + 0x708c0d8)
printf "=== 1_15 SINGLETON-BEFORE 73dc000 = 0x%lx\n", *(unsigned long *)($b + 0x73dc000)
# Force both flags = 1
set *(unsigned char *)($b + 0x708c1f0) = 1
set *(unsigned char *)($b + 0x708c0d8) = 1
printf "=== 1_15 FORCED 708c1f0=0x%x 708c0d8=0x%x\n", *(unsigned char *)($b + 0x708c1f0), *(unsigned char *)($b + 0x708c0d8)
# Call 201b4e5 to populate 0x73dc000
printf "=== 1_15 CALLING 201b4e5...\n"
call (void (*)())($b + 0x201b4e5)
printf "=== 1_15 201b4e5 RETURNED\n"
printf "=== 1_15 SINGLETON-AFTER 73dc000 = 0x%lx\n", *(unsigned long *)($b + 0x73dc000)
printf "=== 1_15 [73dc000+0] vtable = 0x%lx\n", *(unsigned long *)($b + 0x73dc000)
delete 1

break *($b + 0x2c79c7c)
commands
silent
printf "=== 1_15 CRASH-2c79c7c tid=%d rdi=0x%lx\n", $_thread, $rdi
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
printf "=== 1_15 FLAG-AFTER 708c1f0 = 0x%x\n", *(unsigned char *)($b + 0x708c1f0)
printf "=== 1_15 SINGLETON-AFTER-RUN 73dc000 = 0x%lx\n", *(unsigned long *)($b + 0x73dc000)
bt 8
