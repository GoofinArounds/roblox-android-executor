set pagination off
set confirm off
set width 0
set debuginfod enabled off
set breakpoint pending on
set env LD_LIBRARY_PATH=build/android_stubs
handle SIGABRT stop print nopass
handle SIGSEGV stop print nopass
run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so
printf "=== 1_8m AT-STOP ===\n"
bt 15
printf "=== 1_8m REGS ===\n"
info registers rip rdi rsi rdx rcx r8 r9
