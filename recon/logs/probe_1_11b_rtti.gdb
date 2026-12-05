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
delete 1
break *($b + 0x242cb5e)
commands
silent
continue
end
continue

set $orbx = *(unsigned long*)($rbp - 0x28)
set $vt = *(unsigned long*)$orbx
set $ti = *(unsigned long*)($vt - 8)
printf "=== 1_11b RTTI-NAME-PTR = 0x%lx\n", *(unsigned long*)($ti + 8)
printf "=== 1_11b RTTI-NAME = "
x/s *(unsigned long*)($ti + 8)
printf "=== 1_11b OBJ-0x320 x/24gx ===\n"
x/24gx $orbx + 0x300
printf "=== 1_11b FIELD-0x450 = 0x%lx\n", *(unsigned long*)($orbx + 0x450)
