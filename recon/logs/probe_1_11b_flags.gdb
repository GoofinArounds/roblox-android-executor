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
printf "=== 1_11b BASE = 0x%lx\n", $b
printf "=== 1_11b FLAG-AT-ONLOAD 708c1f0=%d 7093c68=%d 7093a68=%d\n", *(unsigned char *)($b + 0x708c1f0), *(unsigned char *)($b + 0x7093c68), *(unsigned char *)($b + 0x7093a68)
delete 1
watch *(unsigned char *)($b + 0x708c1f0)
commands
silent
printf "=== 1_11b FLAG-WRITE 708c1f0=%d tid=%d rip-base=0x%lx\n", *(unsigned char *)($b + 0x708c1f0), $_thread, $rip - $b
bt 5
continue
end

break *($b + 0x23ce6be)
commands
silent
printf "=== 1_11b JNI-V2START tid=%d flag708c1f0=%d flag7093c68=%d\n", $_thread, *(unsigned char *)($b + 0x708c1f0), *(unsigned char *)($b + 0x7093c68)
continue
end

break *($b + 0x20ee1a6)
commands
silent
printf "=== 1_11b V2INIT-HELPER tid=%d flag708c1f0=%d flag7093c68=%d rbx-after=?\n", $_thread, *(unsigned char *)($b + 0x708c1f0), *(unsigned char *)($b + 0x7093c68)
continue
end

break *($b + 0x242c91a)
commands
silent
printf "=== 1_11b V2START-HELPER tid=%d flag708c1f0=%d flag7093c68=%d rbx=0x%lx\n", $_thread, *(unsigned char *)($b + 0x708c1f0), *(unsigned char *)($b + 0x7093c68), $rbx
continue
end

continue
printf "=== 1_11b STOP RIP-BASE = 0x%lx\n", $rip - $b
printf "=== 1_11b CRASH r14=0x%lx rbxsaved=?\n", $r14
bt 8
