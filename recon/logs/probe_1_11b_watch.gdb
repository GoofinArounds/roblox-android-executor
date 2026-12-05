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

break *($b + 0x242c942)
commands
silent
printf "=== 1_11b WP-SET object=0x%lx field=0x%lx value=0x%lx\n", $rbx, $rbx + 0x450, *(unsigned long*)($rbx + 0x450)
watch *(unsigned long*)($rbx + 0x450)
continue
end

continue

printf "=== 1_11b STOP RIP-BASE = 0x%lx\n", $rip - $b
printf "=== 1_11b STOP object-field = 0x%lx\n", *(unsigned long*)(*(unsigned long*)($rbp - 0x28) + 0x450)
bt 12
