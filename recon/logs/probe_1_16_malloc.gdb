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
printf "=== 1_16 BASE = 0x%lx\n", $b
set *(unsigned char *)($b + 0x708c1f0) = 1
printf "=== 1_16 FORCED flag=0x%x   (0x708c0d8 left at 0x%x)\n", *(unsigned char *)($b + 0x708c1f0), *(unsigned char *)($b + 0x708c0d8)
delete 1

# Break at malloc ret instruction: 1ae9500
break *($b + 0x1ae9500)
commands
silent
set $n = $n + 1
printf "=== 1_16 MALLOC-RET#%d rax=0x%lx tid=%d\n", $n, $rax, $_thread
continue
end

# Stop at crash site
break *($b + 0x2c79c7c)
commands
silent
printf "=== 1_16 CRASH-2c79c7c tid=%d rdi=0x%lx\n", $_thread, $rdi
printf "=== 1_16 STOP RIP-BASE = 0x%lx\n", $rip - $b
bt 8
continue
end

# Confirm original crash NOT reached
break *($b + 0x242cc9c)
commands
silent
printf "=== 1_16 ORIGINAL-CRASH-242cc9c tid=%d r14=0x%lx\n", $_thread, $r14
continue
end

continue
printf "=== 1_16 PROGRAM-EXITED normally\n"
