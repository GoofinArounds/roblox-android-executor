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
printf "=== 1_16 BASE = 0x%lx\n", $b
set *(unsigned char *)($b + 0x708c1f0) = 1
printf "=== 1_16 FORCED flag=0x%x\n", *(unsigned char *)($b + 0x708c1f0)
delete 1
continue
printf "=== 1_16 STOP RIP-BASE = 0x%lx\n", $rip - $b
bt 8
