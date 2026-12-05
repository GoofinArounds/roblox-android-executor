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
printf "=== 1_11b CKPT 20ee1a6 ENTER tid=%d rdi=0x%lx rsi=0x%lx rdx=0x%lx\n", $_thread, $rdi, $rsi, $rdx
continue
end

break *($b + 0x20ee278)
commands
silent
printf "=== 1_11b CKPT 20ee278 tid=%d rbx=0x%lx\n", $_thread, $rbx
continue
end

break *($b + 0x20ee344)
commands
silent
printf "=== 1_11b CKPT 20ee344 tid=%d rbx=0x%lx\n", $_thread, $rbx
continue
end

break *($b + 0x20ee470)
commands
silent
printf "=== 1_11b CKPT 20ee470 tid=%d rbx=0x%lx\n", $_thread, $rbx
continue
end

break *($b + 0x20ee520)
commands
silent
printf "=== 1_11b CKPT 20ee520 tid=%d rbx=0x%lx\n", $_thread, $rbx
continue
end

break *($b + 0x20eecad)
commands
silent
printf "=== 1_11b CKPT 20eecad tid=%d flag=0x%x\n", $_thread, *(unsigned char *)($b + 0x708c1f0)
continue
end

break *($b + 0x20eee11)
commands
silent
printf "=== 1_11b CKPT 20eee11 SET-450 tid=%d rbx=0x%lx r14=0x%lx\n", $_thread, $rbx, $r14
continue
end

break *($b + 0x20ef046)
commands
silent
printf "=== 1_11b CKPT 20ef046 tid=%d flag=0x%x rbx=0x%lx\n", $_thread, *(unsigned char *)($b + 0x708c1f0), $rbx
continue
end

break *($b + 0x20ef8be)
commands
silent
printf "=== 1_11b CKPT 20ef8be RET tid=%d rax=0x%lx\n", $_thread, $rax
continue
end

break *($b + 0x242c91a)
commands
silent
printf "=== 1_11b CKPT 242c91a ENTER tid=%d rdi=0x%lx rsi=0x%lx rdx=0x%lx\n", $_thread, $rdi, $rsi, $rdx
continue
end

continue
printf "=== 1_11b STOP RIP-BASE = 0x%lx\n", $rip - $b
bt 8
