set pagination off
set confirm off
set width 0
set debuginfod enabled off
set breakpoint pending on
set env LD_LIBRARY_PATH=build/android_stubs
handle SIGABRT stop print nopass
set $n = 0
break __strlen_chk
commands
  silent
  set $n = $n + 1
  if $n <= 10
    printf "=== 1_8l HIT#%d rdi=0x%lx rsi=0x%lx r12=0x%lx\n", $n, $rdi, $rsi, $r12
  end
  if $n == 1
    bt 8
  end
  continue
end
run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so
