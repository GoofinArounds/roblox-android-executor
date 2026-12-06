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
printf "=== 1_13 BASE = 0x%lx\n", $b
printf "=== 1_13 FLAG-BYTE-BEFORE 708c1f0 = 0x%x\n", *(unsigned char *)($b + 0x708c1f0)
# FORCE flag = 1 (diagnostic only, no permanent fix)
set *(unsigned char *)($b + 0x708c1f0) = 1
printf "=== 1_13 FORCED flag byte = 0x%x\n", *(unsigned char *)($b + 0x708c1f0)
delete 1

break *($b + 0x20eecb8)
commands
silent
printf "=== 1_13 USERCTRL-CREATION-REACHED tid=%d flag=0x%x rbx=0x%lx\n", $_thread, *(unsigned char *)($b + 0x708c1f0), $rbx
continue
end

break *($b + 0x20eeef2)
commands
silent
printf "=== 1_13 USERCTRL-SKIP-TAKEN tid=%d flag=0x%x\n", $_thread, *(unsigned char *)($b + 0x708c1f0)
continue
end

break *($b + 0x242cb5e)
commands
silent
printf "=== 1_13 242cb5e-ENTRY tid=%d rdi=0x%lx rsi=0x%lx rbx=0x%lx\n", $_thread, $rdi, $rsi, $rbx
printf "=== 1_13 242cb5e-ENTRY [rbx+0x450]:\n"
x/2gx $rbx+0x450
continue
end

break *($b + 0x242cc9c)
commands
silent
printf "=== 1_13 242cc9c-REACHED tid=%d r14=0x%lx\n", $_thread, $r14
continue
end

continue
printf "=== 1_13 STOP RIP-BASE = 0x%lx\n", $rip - $b
printf "=== 1_13 FLAG-BYTE-AFTER 708c1f0 = 0x%x\n", *(unsigned char *)($b + 0x708c1f0)
bt 8
