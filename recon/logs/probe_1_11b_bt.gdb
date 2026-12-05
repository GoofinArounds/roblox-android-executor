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
delete 1

break *($b + 0x20ee1a6)
commands
silent
printf "=== 1_11b BT-20ee1a6 tid=%d caller=0x%lx\n", $_thread, *(unsigned long *)$rsp
bt 16
continue
end

break *($b + 0x242c91a)
commands
silent
printf "=== 1_11b BT-242c91a tid=%d rdi=0x%lx caller=0x%lx\n", $_thread, $rdi, *(unsigned long *)$rsp
bt 20
continue
end

continue
printf "=== 1_11b STOP RIP-BASE = 0x%lx\n", $rip - $b
printf "=== 1_11b CRASH r14=0x%lx rbx=0x%lx\n", $r14, $rbx
bt 40
