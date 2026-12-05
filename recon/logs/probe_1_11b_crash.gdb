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
printf "=== 1_11b CALLEE-ENTRY tid=%d\n", $_thread
printf "=== 1_11b CALLEE-ENTRY rdi=0x%lx rsi=0x%lx rbx=0x%lx rbp=0x%lx r14=0x%lx\n", $rdi, $rsi, $rbx, $rbp, $r14
printf "=== 1_11b CALLEE-ENTRY x/2gx rbx+0x450 (rdi source):\n"
x/2gx $rbx + 0x450
printf "=== 1_11b CALLEE-ENTRY x/4gx rsi (caller rbx+0x148):\n"
x/4gx $rsi
continue
end

continue

printf "=== 1_11b AT-CRASH ===\n"
info registers
printf "=== 1_11b RIP-BASE = 0x%lx\n", $rip - $b
printf "=== 1_11b DISASM-AT-RIP ===\n"
x/8i $rip - 16
printf "=== 1_11b r14 = 0x%lx\n", $r14
printf "=== 1_11b bt ===\n"
bt 20
printf "=== 1_11b x/4gx rbx+0x148 ===\n"
x/4gx $rbx + 0x148
printf "=== 1_11b x/4gx rsi ===\n"
x/4gx $rsi
printf "=== 1_11b saved caller rbx at rbp-0x28 ===\n"
x/1gx $rbp - 0x28
printf "=== 1_11b caller rbx+0x450 ===\n"
x/2gx *(unsigned long*)($rbp - 0x28) + 0x450
