set pagination off
set confirm off
set width 0
set debuginfod enabled off
set breakpoint pending on
set env LD_LIBRARY_PATH=build/android_stubs
set env RBX_FAKE_SINGLETON 1
handle SIGSEGV stop print nopass
handle SIGABRT stop print nopass

set $n = 0
break ANativeWindow_fromSurface
commands
  silent
  set $n = $n + 1
  printf "=== 1_21 AWS#%d FROM-SURFACE rdi=0x%lx rsi=0x%lx\n", $n, $rdi, $rsi
  finish
  printf "=== 1_21 AWS#%d FROM-SURFACE-RET rax=0x%lx\n", $n, $rax
  continue
end

break ANativeWindow_release
commands
  silent
  set $n = $n + 1
  printf "=== 1_21 AWS#%d RELEASE rdi=0x%lx\n", $n, $rdi
  continue
end

break ANativeWindow_acquire
commands
  silent
  set $n = $n + 1
  printf "=== 1_21 AWS#%d ACQUIRE rdi=0x%lx\n", $n, $rdi
  continue
end

break ANativeWindow_getWidth
commands
  silent
  set $n = $n + 1
  printf "=== 1_21 AWS#%d GETWIDTH rdi=0x%lx rsi=0x%lx\n", $n, $rdi, $rsi
  continue
end

break ANativeWindow_getHeight
commands
  silent
  set $n = $n + 1
  printf "=== 1_21 AWS#%d GETHEIGHT rdi=0x%lx rsi=0x%lx\n", $n, $rdi, $rsi
  continue
end

break ANativeWindow_setBuffersGeometry
commands
  silent
  set $n = $n + 1
  printf "=== 1_21 AWS#%d SETBUFGEO rdi=0x%lx rsi=0x%lx rdx=0x%lx rcx=0x%lx\n", $n, $rdi, $rsi, $rdx, $rcx
  continue
end

break ANativeWindow_setBuffersTransform
commands
  silent
  set $n = $n + 1
  printf "=== 1_21 AWS#%d SETBUFTX rdi=0x%lx rsi=0x%lx\n", $n, $rdi, $rsi
  continue
end

break JNI_OnLoad
run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so --drive-app
set $b = (unsigned long)&Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent - 0x1b121f0
printf "=== 1_21 BASE = 0x%lx\n", $b
delete 1
continue

printf "=== 1_21 AT-CRASH ===\n"
info registers rdi rsi rdx rcx r8 r9 rax rbx r12 r13 r14 r15 rip rsp rbp
printf "=== 1_21 RIP-BASE = 0x%lx\n", $rip - $b
printf "=== 1_21 DISASM-AT-RIP ===\n"
x/10i $rip - 20
printf "=== 1_21 BT ===\n"
bt 20
