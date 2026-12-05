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

set $orbx = *(unsigned long*)($rbp - 0x28)
set $vt = *(unsigned long*)$orbx
printf "=== 1_11b OBJECT-RBX = 0x%lx\n", $orbx
printf "=== 1_11b OBJECT-VTABLE = 0x%lx (rel 0x%lx)\n", $vt, $vt - $b
printf "=== 1_11b VTABLE[-2..-1] ===\n"
x/2gx $vt - 16
set $ti = *(unsigned long*)($vt - 8)
printf "=== 1_11b TYPEINFO = 0x%lx (rel 0x%lx)\n", $ti, $ti - $b
printf "=== 1_11b TYPEINFO-NAME ===\n"
x/s $ti + 8
printf "=== 1_11b OBJECT+0x320 ===\n"
x/12gx $orbx + 0x320
printf "=== 1_11b OBJECT+0x440 ===\n"
x/8gx $orbx + 0x440
printf "=== 1_11b VTABLE first 12 entries ===\n"
x/12gx $vt
