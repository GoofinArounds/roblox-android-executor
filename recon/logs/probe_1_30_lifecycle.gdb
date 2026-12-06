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

break eglCreateContext
commands
  silent
  printf "=== 1_30 LIFE-EGL-CREATE-CONTEXT\n"
  continue
end
break eglMakeCurrent
commands
  silent
  printf "=== 1_30 LIFE-EGL-MAKE-CURRENT\n"
  continue
end
break eglCreateWindowSurface
commands
  silent
  printf "=== 1_30 LIFE-EGL-CREATE-SURFACE\n"
  continue
end
break glDrawElements
commands
  silent
  printf "=== 1_30 LIFE-GL-DRAW-ELEMENTS\n"
  continue
end
break glDrawArrays
commands
  silent
  printf "=== 1_30 LIFE-GL-DRAW-ARRAYS\n"
  continue
end
break glClear
commands
  silent
  printf "=== 1_30 LIFE-GL-CLEAR\n"
  continue
end

run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so --drive-app

printf "=== 1_30 LIFE-AT-EXIT ===\n"
printf "=== 1_30 EXITCODE=%d ===\n", $_exitcode
