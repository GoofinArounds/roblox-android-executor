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
set $jctor = 0
break *($b+0x20ed72e)
commands
  silent
  set $jctor = $jctor + 1
  printf "=== 1_32 J-VPTR-SET n=%d this=0x%lx\n", $jctor, $rdi
  continue
end
set $jv0 = 0
break *($b+0x5ed9f86)
commands
  silent
  set $jv0 = $jv0 + 1
  printf "=== 1_32 J-VTABLE0 n=%d this=0x%lx\n", $jv0, $rdi
  continue
end
break *($b+0x20ee1a6)
commands
  silent
  printf "=== 1_32 J-VTABLE2-METHOD 0x20ee1a6\n"
  continue
end
break *($b+0x215aa8e)
commands
  silent
  printf "=== 1_32 K-CTOR 0x215aa8e\n"
  continue
end
continue
printf "=== 1_32 GRAPH-EXIT jctor=%d jv0=%d exitcode=%d ===\n", $jctor, $jv0, $_exitcode
