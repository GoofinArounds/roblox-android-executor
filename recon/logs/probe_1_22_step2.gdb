set pagination off
set confirm off
set width 0
set height 0
set debuginfod enabled off
set breakpoint pending on
set env LD_LIBRARY_PATH=build/android_stubs
set env RBX_FAKE_SINGLETON 1
handle SIGSEGV stop print nopass
handle SIGABRT stop print nopass

# Break on pthread_setname_np to capture thread names as they're set
break pthread_setname_np
commands
  silent
  printf "=== 1_22 ST2 THREAD-NAME rdi=0x%lx rsi(name)=%s\n", $rdi, (char*)$rsi
  continue
end

# Break on pthread_create to capture new threads
break pthread_create
commands
  silent
  printf "=== 1_22 ST2 THREAD-CREATE rdi=0x%lx rsi(attr)=0x%lx rdx(start_routine)=0x%lx rcx(arg)=0x%lx\n", $rdi, $rsi, $rdx, $rcx
  continue
end

run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so --drive-app

printf "=== 1_22 ST2-AT-EXIT ===\n"
info threads
