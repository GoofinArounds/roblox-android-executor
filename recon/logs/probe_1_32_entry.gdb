set pagination off
set confirm off
set width 0
set debuginfod enabled off
set breakpoint pending on
set env LD_LIBRARY_PATH=build/android_stubs
set env RBX_FAKE_SINGLETON 1
set env RBX_1_28_DIRECT 1
set env RBX_1_29_FORWARD_EGL 1
set env RBX_1_29_PBUFFER 1
set env RBX_1_30_WAYLAND 1
set env RBX_1_32_NONNULL 1
break JNI_OnLoad
run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so --drive-app
set $b = (unsigned long)&Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent - 0x1b121f0
break *($b+0x20ee1a6)
commands
  silent
  printf "=== 1_32 ENTRY-20ee1a6 this=0x%lx rsi=0x%lx rdx=0x%lx\n", $rdi, $rsi, $rdx
  continue
end
break *($b+0x20eef09)
commands
  silent
  printf "=== 1_32 ENTRY-CTOR-CALLSITE\n"
  continue
end
continue
printf "=== 1_32 ENTRY-EXIT exitcode=%d ===\n", $_exitcode
