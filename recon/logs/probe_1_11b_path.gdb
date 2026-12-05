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
printf "=== 1_11b PATH-ENTER tid=%d\n", $_thread
continue
end

break *($b + 0x20eecad)
commands
silent
printf "=== 1_11b PATH-GLOBAL-CHECK tid=%d\n", $_thread
continue
end

break *($b + 0x20eecb8)
commands
silent
printf "=== 1_11b PATH-CREATE-JOIN tid=%d\n", $_thread
continue
end

break *($b + 0x20eee11)
commands
silent
printf "=== 1_11b PATH-SET-450 tid=%d\n", $_thread
continue
end

break *($b + 0x20ef046)
commands
silent
printf "=== 1_11b PATH-AFTER tid=%d\n", $_thread
continue
end

continue
printf "=== 1_11b STOP RIP-BASE = 0x%lx\n", $rip - $b
bt 8
