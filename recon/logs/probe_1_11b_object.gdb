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

break *($b + 0x242cb5e)
commands
silent
continue
end

continue

printf "=== 1_11b OBJECT-RBX = 0x%lx\n", *(unsigned long*)($rbp - 0x28)
set $orbx = *(unsigned long*)($rbp - 0x28)
printf "=== 1_11b OBJECT-VTABLE = 0x%lx\n", *(unsigned long*)$orbx
info symbol *(unsigned long*)$orbx
printf "=== 1_11b OBJECT-MEMORY x/104gx ===\n"
x/104gx $orbx
printf "=== 1_11b OBJECT-FIELD-0x450 ===\n"
x/4gx $orbx + 0x450
printf "=== 1_11b OBJECT strings near vtable? ===\n"
x/8gx *(unsigned long*)$orbx
