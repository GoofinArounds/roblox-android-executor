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
printf "=== 1_15 AT-JNI_ONLOAD flag=0x%x 73dc000=0x%lx *(73dc0c0+0)=0x%lx\n", *(unsigned char *)($b + 0x708c1f0), *(unsigned long *)($b + 0x73dc000), *(unsigned long *)($b + 0x73dc0c0)
delete 1

# Flag check in nativeScheduleOnFirstFrame - force flag=1 here
break *($b + 0x2c79b8a)
commands
silent
set *(unsigned char *)($b + 0x708c1f0) = 1
printf "=== 1_15 FORCED flag=0x%x at 2c79b8a\n", *(unsigned char *)($b + 0x708c1f0)
continue
end

# Crash site - override rdi and check 0x73dc0c0 state
break *($b + 0x2c79c7c)
commands
silent
printf "=== 1_15 CRASH-2c79c7c tid=%d rdi=0x%lx\n", $_thread, $rdi
printf "=== 1_15 *(73dc0c0+0) = 0x%lx\n", *(unsigned long *)($b + 0x73dc0c0)
printf "=== 1_15 73dc000 = 0x%lx\n", *(unsigned long *)($b + 0x73dc000)
set $rdi = $b + 0x73dc0c0
printf "=== 1_15 OVERRIDE rdi = 0x%lx *(rdi)=0x%lx\n", $rdi, *(unsigned long *)$rdi
printf "=== 1_15 *(*(rdi)+0xa8) = 0x%lx\n", *(unsigned long *)(*(unsigned long *)$rdi + 0xa8)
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
bt 8
