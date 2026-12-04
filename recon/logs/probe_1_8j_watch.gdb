set pagination off
set confirm off
set width 0
set debuginfod enabled off
set env LD_LIBRARY_PATH=build/android_stubs
handle SIGABRT stop print nopass

catch load libroblox.unpacked
run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so

set $b = (unsigned long)&Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent - 0x1b121f0
printf "=== 1_8j BASE = 0x%lx\n", $b
printf "=== 1_8j PRE-WATCH 70b0960 = 0x%lx 70b0968 = 0x%lx\n", *(unsigned long*)($b + 0x70b0960), *(unsigned long*)($b + 0x70b0968)

watch *(unsigned long*)($b + 0x70b0960)
commands
  silent
  printf "=== 1_8j WRITE 70b0960 value=0x%lx pc=0x%lx\n", *(unsigned long*)($b + 0x70b0960), $pc
  bt 5
  continue
end

watch *(unsigned long*)($b + 0x70b0968)
commands
  silent
  printf "=== 1_8j WRITE 70b0968 value=0x%lx pc=0x%lx\n", *(unsigned long*)($b + 0x70b0968), $pc
  bt 5
  continue
end

continue
