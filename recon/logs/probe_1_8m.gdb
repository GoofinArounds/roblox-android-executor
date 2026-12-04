set pagination off
set confirm off
set width 0
set debuginfod enabled off
set breakpoint pending on
set env LD_LIBRARY_PATH=build/android_stubs
handle SIGABRT stop print nopass
handle SIGSEGV stop print nopass

set $sn = 0
break snprintf
commands
  silent
  set $sn = $sn + 1
  if $sn <= 5
    printf "=== 1_8m snprintf#%d rdi=0x%lx rsi=0x%lx rdx=0x%lx rcx=0x%lx r8=0x%lx\n", $sn, $rdi, $rsi, $rdx, $rcx, $r8
  end
  continue
end

break __snprintf_chk
commands
  silent
  printf "=== 1_8m __snprintf_chk rdi=0x%lx rsi=0x%lx rdx=0x%lx rcx=0x%lx r8=0x%lx r9=0x%lx\n", $rdi, $rsi, $rdx, $rcx, $r8, $r9
  continue
end

break vsnprintf
commands
  silent
  printf "=== 1_8m vsnprintf rdi=0x%lx rsi=0x%lx rdx=0x%lx rcx=0x%lx\n", $rdi, $rsi, $rdx, $rcx
  continue
end

break __vsnprintf_chk
commands
  silent
  printf "=== 1_8m __vsnprintf_chk rdi=0x%lx rsi=0x%lx rdx=0x%lx rcx=0x%lx r8=0x%lx r9=0x%lx\n", $rdi, $rsi, $rdx, $rcx, $r8, $r9
  continue
end

run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so

printf "=== 1_8m AT-CRASH ===\n"
bt 20
printf "=== 1_8m REGISTERS ===\n"
info registers rip rdi rsi rdx rcx r8 r9
