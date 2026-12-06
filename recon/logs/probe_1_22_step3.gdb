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

break JNI_OnLoad
run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so --drive-app
set $b = (unsigned long)&Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent - 0x1b121f0
printf "=== 1_22 BASE = 0x%lx\n", $b
delete 1

# Vtable call return capture - break at instruction AFTER each call
break *($b + 0x242d729)
commands
  silent
  printf "=== 1_22 ST3 VTABLE-38 ret=0x%lx\n", $rax
  continue
end

break *($b + 0x242d748)
commands
  silent
  printf "=== 1_22 ST3 VTABLE-90 ret=0x%lx\n", $rax
  continue
end

break *($b + 0x242d76f)
commands
  silent
  printf "=== 1_22 ST3 VTABLE-10 ret=0x%lx\n", $rax
  continue
end

break *($b + 0x242d88d)
commands
  silent
  printf "=== 1_22 ST3 VTABLE-1D8 ret=0x%lx\n", $rax
  continue
end

break *($b + 0x242d8a0)
commands
  silent
  printf "=== 1_22 ST3 VTABLE-E8 ret=0x%lx\n", $rax
  continue
end

break *($b + 0x242d8c9)
commands
  silent
  printf "=== 1_22 ST3 VTABLE-100 ret=0x%lx\n", $rax
  continue
end

break *($b + 0x242d8f8)
commands
  silent
  printf "=== 1_22 ST3 VTABLE-F8 ret=0x%lx\n", $rax
  continue
end

break *($b + 0x242d925)
commands
  silent
  printf "=== 1_22 ST3 VTABLE-108 ret=0x%lx\n", $rax
  continue
end

printf "=== 1_22 ST3-READY ===\n"
continue
