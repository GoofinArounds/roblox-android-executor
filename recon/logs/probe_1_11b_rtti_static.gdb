set pagination off
set confirm off
set width 0
set debuginfod enabled off
set breakpoint pending on
set env LD_LIBRARY_PATH=build/android_stubs

break JNI_OnLoad
run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so --drive-app
set $b = (unsigned long)&Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent - 0x1b121f0
printf "=== 1_11b BASE = 0x%lx\n", $b

printf "=== 1_11b RTTI 6f69130 ===\n"
set $vt = $b + 0x6f69130
set $ti = *(unsigned long*)($vt - 8)
x/s *(unsigned long*)($ti + 8)

printf "=== 1_11b RTTI 6f69940 ===\n"
set $vt = $b + 0x6f69940
set $ti = *(unsigned long*)($vt - 8)
x/s *(unsigned long*)($ti + 8)

printf "=== 1_11b RTTI 6f69758 ===\n"
set $vt = $b + 0x6f69758
set $ti = *(unsigned long*)($vt - 8)
x/s *(unsigned long*)($ti + 8)

printf "=== 1_11b RTTI 6b48cd0 ===\n"
set $vt = $b + 0x6b48cd0
set $ti = *(unsigned long*)($vt - 8)
x/s *(unsigned long*)($ti + 8)

printf "=== 1_11b RTTI 6b48d20 ===\n"
set $vt = $b + 0x6b48d20
set $ti = *(unsigned long*)($vt - 8)
x/s *(unsigned long*)($ti + 8)

printf "=== 1_11b RTTI 6f697f8 ===\n"
set $vt = $b + 0x6f697f8
set $ti = *(unsigned long*)($vt - 8)
x/s *(unsigned long*)($ti + 8)
