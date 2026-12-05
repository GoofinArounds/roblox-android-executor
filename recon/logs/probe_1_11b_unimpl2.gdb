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

set $ucnt = 0
break 'ls::(anonymous namespace)::host_native_Unimplemented()'
commands
silent
set $ucnt = $ucnt + 1
if $ucnt <= 40
printf "=== 1_11b UNIMPL #%d tid=%d rip=0x%lx\n", $ucnt, $_thread, $rip
bt 3
end
continue
end

continue
printf "=== 1_11b STOP RIP-BASE = 0x%lx UNIMPL-TOTAL=%d\n", $rip - $b, $ucnt
bt 6
