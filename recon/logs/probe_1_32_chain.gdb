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
printf "=== 1_32 base=0x%lx\n", $b

# StartAppWithParams entry: confirm arg1 (rdx) is non-null now.
break *($b+0x23ce6be)
commands
  silent
  printf "=== 1_32 SAP-ENTRY env=0x%lx receiver=0x%lx arg1=0x%lx\n", $rdi, $rsi, $rdx
  continue
end

# Callback chain (Builder 1.31 trace).
break *($b+0x23d09d0)
commands
  silent
  printf "=== 1_32 TASK-RUN-ENTER 0x23d09d0 this=0x%lx arg=0x%lx\n", $rdi, $rsi
  continue
end
break *($b+0x23d0e78)
commands
  silent
  printf "=== 1_32 CALLBACK-INSTALL 0x23d0e78 (slot 0x7265650)\n"
  continue
end
break *($b+0x23d1c7a)
commands
  silent
  printf "=== 1_32 CALLBACK-DRIVER 0x23d1c7a\n"
  continue
end
break *($b+0x23d2095)
commands
  silent
  printf "=== 1_32 CALLBACK-INVOKE 0x23d2095\n"
  continue
end
break *($b+0x5190ce9)
commands
  silent
  printf "=== 1_32 CALLBACK-ENTER 0x5190ce9\n"
  continue
end
break *($b+0x23d2874)
commands
  silent
  printf "=== 1_32 FACTORY 0x23d2874 type=%d\n", $edi
  continue
end
break *($b+0x337962a)
commands
  silent
  printf "=== 1_32 RENDER-SETUP 0x337962a\n"
  continue
end
break *($b+0x3382dae)
commands
  silent
  printf "=== 1_32 RENDERER-CTOR 0x3382dae\n"
  continue
end
break *($b+0x3384fd0)
commands
  silent
  printf "=== 1_32 DRAW-DISPATCH 0x3384fd0\n"
  continue
end

# Render calls.
break glDrawElements
commands
  silent
  printf "=== 1_32 GL-DRAW-ELEMENTS\n"
  continue
end
break glDrawArrays
commands
  silent
  printf "=== 1_32 GL-DRAW-ARRAYS\n"
  continue
end
break glClear
commands
  silent
  printf "=== 1_32 GL-CLEAR\n"
  continue
end
break eglCreateContext
commands
  silent
  printf "=== 1_32 EGL-CREATE-CONTEXT\n"
  continue
end

continue
printf "=== 1_32 AT-EXIT exitcode=%d ===\n", $_exitcode
info threads
