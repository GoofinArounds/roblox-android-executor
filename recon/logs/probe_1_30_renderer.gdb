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

# Renderer constructor: this=rdi, arg=rsi
break *($b+0x3382dae)
commands
  silent
  printf "=== 1_30 RENDERER-CTOR this=0x%lx arg=0x%lx\n", $rdi, $rsi
  set $renderer = $rdi
  continue
end

# Renderer draw-batch function
break *($b+0x3384fd0)
commands
  silent
  printf "=== 1_30 RENDERER-DRAW-BATCH this=0x%lx\n", $rdi
  continue
end

# Draw dispatcher
break *($b+0x3386036)
commands
  silent
  printf "=== 1_30 DRAW-DISPATCH this=0x%lx\n", $rdi
  continue
end

# Engine setup that stores renderer at +0x240
break *($b+0x337b97e)
commands
  silent
  printf "=== 1_30 RENDERER-STORED engine=0x%lx renderer=0x%lx slot240=0x%lx\n", $r14, $rbx, *(unsigned long*)($r14+0x240)
  set $engine = $r14
  continue
end

continue
printf "=== 1_30 EXITCODE=%d ===\n", $_exitcode
