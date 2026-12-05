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
printf "=== 1_12 BASE = 0x%lx\n", $b
printf "=== 1_12 FLAG_BYTE_708c1f0 = 0x%x\n", *(unsigned char *)($b + 0x708c1f0)
printf "=== 1_12 PTR_AT_6f58d10 = 0x%lx (points to 4651c7?)\n", *(unsigned long *)($b + 0x6f58d10)
printf "=== 1_12 PTR_AT_6f58d20 = 0x%lx (points to 708c1f0?)\n", *(unsigned long *)($b + 0x6f58d20)
printf "=== 1_12 BYTE_AT_4651c7 = 0x%x\n", *(unsigned char *)($b + 0x4651c7)
delete 1

# Watch for any write to the flag byte at 0x708c1f0
watch *(unsigned char *)($b + 0x708c1f0)
commands
silent
printf "=== 1_12 FLAG-WRITE 708c1f0 OLD=0x%x NEW=0x%x tid=%d rip-base=0x%lx\n", $old_value, *(unsigned char *)($b + 0x708c1f0), $_thread, $rip - $b
bt 4
continue
end

# Watch for any write to 0x4651c7
watch *(unsigned char *)($b + 0x4651c7)
commands
silent
printf "=== 1_12 FLAG-WRITE 4651c7 OLD=0x%x NEW=0x%x tid=%d rip-base=0x%lx\n", $old_value, *(unsigned char *)($b + 0x4651c7), $_thread, $rip - $b
bt 4
continue
end

continue
printf "=== 1_12 STOP RIP-BASE = 0x%lx\n", $rip - $b
printf "=== 1_12 FINAL FLAG_BYTE_708c1f0 = 0x%x\n", *(unsigned char *)($b + 0x708c1f0)
printf "=== 1_12 FINAL BYTE_AT_4651c7 = 0x%x\n", *(unsigned char *)($b + 0x4651c7)
bt 8
