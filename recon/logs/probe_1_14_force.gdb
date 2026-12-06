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
printf "=== 1_14 BASE = 0x%lx\n", $b
printf "=== 1_14 FLAG-BYTE-BEFORE 708c1f0 = 0x%x\n", *(unsigned char *)($b + 0x708c1f0)
printf "=== 1_14 SINGLETON-BEFORE 73dc000 = 0x%lx\n", *(unsigned long *)($b + 0x73dc000)
# Force flag = 1 AND singleton = &0x73dc0c0 (adjacent initialized object)
set *(unsigned char *)($b + 0x708c1f0) = 1
set *(unsigned long *)($b + 0x73dc000) = $b + 0x73dc0c0
printf "=== 1_14 FORCED flag=0x%x singleton=0x%lx\n", *(unsigned char *)($b + 0x708c1f0), *(unsigned long *)($b + 0x73dc000)
delete 1

# Does the 0x73dc000 setter (201b5e3) ever fire?
break *($b + 0x201b5e3)
commands
silent
printf "=== 1_14 SETTER-201b5e3-FIRED tid=%d r15=0x%lx stored-to-73dc000\n", $_thread, $r15
continue
end

# Flag check before setter
break *($b + 0x201b57a)
commands
silent
printf "=== 1_14 FLAG-CHECK-201b57a tid=%d flag=0x%x\n", $_thread, *(unsigned char *)($b + 0x708c1f0)
continue
end

break *($b + 0x2c79c7c)
commands
silent
printf "=== 1_14 CRASH-2c79c7c tid=%d rdi=0x%lx\n", $_thread, $rdi
continue
end

break *($b + 0x242cc9c)
commands
silent
printf "=== 1_14 ORIGINAL-CRASH-242cc9c tid=%d r14=0x%lx\n", $_thread, $r14
continue
end

continue
printf "=== 1_14 STOP RIP-BASE = 0x%lx\n", $rip - $b
printf "=== 1_14 FLAG-BYTE-AFTER 708c1f0 = 0x%x\n", *(unsigned char *)($b + 0x708c1f0)
printf "=== 1_14 SINGLETON-AFTER 73dc000 = 0x%lx\n", *(unsigned long *)($b + 0x73dc000)
bt 8
