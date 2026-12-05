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
printf "=== 1_11b A ENTER-20ee1a6 tid=%d rdi=0x%lx\n", $_thread, $rdi
continue
end

break *($b + 0x20ef8be)
commands
silent
printf "=== 1_11b A RET-20ef8be tid=%d rax=0x%lx caller=0x%lx\n", $_thread, $rax, *(unsigned long *)$rsp
continue
end

break *($b + 0x20ef8ad)
commands
silent
printf "=== 1_11b A EPILOG-20ef8ad tid=%d\n", $_thread
continue
end

break *($b + 0x2c79c5f)
commands
silent
printf "=== 1_11b A RETURNED-TO-2c79c5f tid=%d\n", $_thread
continue
end

break *($b + 0x20eecad)
commands
silent
printf "=== 1_11b A FLAG-CHECK-20eecad tid=%d flag=%d\n", $_thread, *(unsigned char *)($b + 0x708c1f0)
continue
end

continue
printf "=== 1_11b A STOP RIP-BASE = 0x%lx\n", $rip - $b
bt 8
