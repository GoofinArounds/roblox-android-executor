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
printf "=== 1_11 BASE = 0x%lx\n", $b
printf "=== 1_11 ENV-BEFORE functions=0x%lx\n", *(unsigned long*)0x40c348

watch *(unsigned long*)0x40c348
commands
silent
printf "=== 1_11 ENVWRITE tid=%d rip=0x%lx rel=0x%lx new=0x%lx\n", $_thread, $rip, $rip - $b, *(unsigned long*)0x40c348
bt 10
continue
end

continue

printf "=== 1_11 STOP-SIGNAL = %d\n", $_siginfo.si_signo
printf "=== 1_11 RIP-BASE = 0x%lx\n", $rip - $b
printf "=== 1_11 ENV-AFTER functions=0x%lx\n", *(unsigned long*)0x40c348
