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

break *($b + 0x20ed9be)
commands
silent
printf "=== 1_11b CTOR tid=%d rdi=0x%lx\n", $_thread, $rdi
continue
end

break *($b + 0x20eee11)
commands
silent
printf "=== 1_11b SETTER-450 tid=%d rbx=0x%lx r14=0x%lx\n", $_thread, $rbx, $r14
continue
end

break *($b + 0x242c91a)
commands
silent
printf "=== 1_11b METHOD-242c91a tid=%d rdi=0x%lx rsi=0x%lx rdx=0x%lx\n", $_thread, $rdi, $rsi, $rdx
continue
end

break *($b + 0x242c942)
commands
silent
printf "=== 1_11b METHOD-242c942 tid=%d rbx=0x%lx field450=0x%lx\n", $_thread, $rbx, *(unsigned long*)($rbx + 0x450)
continue
end

continue
printf "=== 1_11b STOP RIP-BASE = 0x%lx\n", $rip - $b
bt 8
