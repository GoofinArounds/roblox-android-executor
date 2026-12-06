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
set env RBX_1_30_WAYLAND 1
set env RBX_1_32_NONNULL 1
handle SIGSEGV stop print nopass
handle SIGABRT stop print nopass

break JNI_OnLoad
run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so --drive-app
set $b = (unsigned long)&Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent - 0x1b121f0
printf "=== 1_32 TASK base=0x%lx\n", $b

set $ctor = 0
break *($b+0x215aa8e)
commands
  silent
  set $ctor = $ctor + 1
  printf "=== 1_32 TASK-CTOR n=%d this=0x%lx arg=0x%lx\n", $ctor, $rdi, $rsi
  continue
end
break *($b+0x20eef09)
commands
  silent
  printf "=== 1_32 TASK-CTOR-CALLSITE 0x20eef09 (in V2InitWithParams helper)\n"
  continue
end
break *($b+0x5ee4417)
commands
  silent
  printf "=== 1_32 TASK-CTOR-CALLSITE 0x5ee4417\n"
  continue
end
break *($b+0x23d09d0)
commands
  silent
  printf "=== 1_32 TASK-METHOD-RUN 0x23d09d0 this=0x%lx\n", $rdi
  continue
end
break *($b+0x23cfda4)
commands
  silent
  printf "=== 1_32 TASK-SIBLING-RUN 0x23cfda4\n"
  continue
end
break *($b+0x23d009b)
commands
  silent
  printf "=== 1_32 TASK-SIBLING-RUN 0x23d009b\n"
  continue
end

continue
printf "=== 1_32 TASK-EXIT ctor=%d exitcode=%d ===\n", $ctor, $_exitcode
