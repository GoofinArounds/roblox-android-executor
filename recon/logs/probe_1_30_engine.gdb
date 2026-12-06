set pagination off
set confirm off
set width 0
set height 0
set debuginfod enabled off
set breakpoint pending on
set env LD_LIBRARY_PATH=build/android_stubs
set env RBX_FAKE_SINGLETON 1
set env RBX_1_28_DIRECT 1
set env RBX_1_29_FORWARD_EGL 1
set env RBX_1_29_PBUFFER 1
handle SIGSEGV stop print nopass
handle SIGABRT stop print nopass

break JNI_OnLoad
run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so --drive-app
set $b = (unsigned long)&Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent - 0x1b121f0
printf "=== 1_30 base=0x%lx\n", $b

break *($b+0x23d2874)
commands
  silent
  printf "=== 1_30 ENGINE-FACTORY type=%d engine=0x%lx\n", $edi, $rsi
  continue
end
break *($b+0x5190a2a)
commands
  silent
  printf "=== 1_30 ENGINE-FACTORY-CALLER rdi=0x%lx rsi=0x%lx\n", $rdi, $rsi
  continue
end
break *($b+0x337962a)
commands
  silent
  printf "=== 1_30 RENDER-SETUP this=0x%lx engine=0x%lx\n", $rdi, $rsi
  continue
end
break *($b+0x3382dae)
commands
  silent
  printf "=== 1_30 RENDERER-CTOR this=0x%lx arg=0x%lx\n", $rdi, $rsi
  continue
end

continue
printf "=== 1_30 EXITCODE=%d ===\n", $_exitcode
