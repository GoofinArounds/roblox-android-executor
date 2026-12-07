set pagination off
set confirm off
set width 0
set debuginfod enabled off
set breakpoint pending on
set env LD_LIBRARY_PATH=build/android_stubs
handle SIGABRT stop print nopass

catch load libroblox.unpacked
run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so
set $b = (unsigned long)&Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent - 0x1b121f0
printf "=== 1_8l2 BASE = 0x%lx\n", $b
printf "=== 1_8l2 COUNTER-INIT = 0x%x\n", *(unsigned int*)($b + 0x76d839c)
set $n = 0

break __strlen_chk
commands
  silent
  set $n = $n + 1
  printf "=== 1_8l2 HIT#%d rdi=0x%lx rsi=0x%lx r12=0x%lx r14=0x%lx counter=0x%x\n", $n, $rdi, $rsi, $r12, $r14, *(unsigned int*)($b + 0x76d839c)
  if $n == 1
    bt 12
  end
  if $n >= 20
    printf "=== 1_8l2 CAP-20\n"
    kill
    quit
  end
  continue
end

break *($b + 0x1aee354)
commands
  silent
  printf "=== 1_8l2 RET rax=0x%lx r12=0x%lx counter=0x%x\n", $rax, $r12, *(unsigned int*)($b + 0x76d839c)
  continue
end

continue
