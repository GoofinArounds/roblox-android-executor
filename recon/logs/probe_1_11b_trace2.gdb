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

break *($b + 0x23ce6be)
commands
silent
printf "=== 1_11b JNI-V2START tid=%d\n", $_thread
continue
end

break *($b + 0x20ee1a6)
commands
silent
printf "=== 1_11b CREATE-USERCTRL-ENTER tid=%d rdi=0x%lx rsi=0x%lx rdx=0x%lx\n", $_thread, $rdi, $rsi, $rdx
bt 5
continue
end

break *($b + 0x242c91a)
commands
silent
printf "=== 1_11b METHOD-242c91a tid=%d\n", $_thread
continue
end

break *($b + 0x242cb5e)
commands
silent
printf "=== 1_11b METHOD-242cb5e tid=%d rdi=0x%lx\n", $_thread, $rdi
continue
end

continue
printf "=== 1_11b STOP RIP-BASE = 0x%lx\n", $rip - $b
bt 8
