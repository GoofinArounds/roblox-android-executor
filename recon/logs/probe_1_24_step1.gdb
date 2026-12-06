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

# EGL breakpoints
break eglChooseConfig
commands
  silent
  printf "=== 1_23 ST1 EGL eglChooseConfig\n"
  continue
end

break eglCreateContext
commands
  silent
  printf "=== 1_23 ST1 EGL eglCreateContext\n"
  continue
end

break eglCreatePbufferSurface
commands
  silent
  printf "=== 1_23 ST1 EGL eglCreatePbufferSurface\n"
  continue
end

break eglCreateWindowSurface
commands
  silent
  printf "=== 1_23 ST1 EGL eglCreateWindowSurface\n"
  continue
end

break eglDestroyContext
commands
  silent
  printf "=== 1_23 ST1 EGL eglDestroyContext\n"
  continue
end

break eglDestroySurface
commands
  silent
  printf "=== 1_23 ST1 EGL eglDestroySurface\n"
  continue
end

break eglGetConfigAttrib
commands
  silent
  printf "=== 1_23 ST1 EGL eglGetConfigAttrib\n"
  continue
end

break eglGetCurrentContext
commands
  silent
  printf "=== 1_23 ST1 EGL eglGetCurrentContext\n"
  continue
end

break eglGetDisplay
commands
  silent
  printf "=== 1_23 ST1 EGL eglGetDisplay\n"
  continue
end

break eglGetError
commands
  silent
  printf "=== 1_23 ST1 EGL eglGetError\n"
  continue
end

break eglGetProcAddress
commands
  silent
  printf "=== 1_23 ST1 EGL eglGetProcAddress\n"
  continue
end

break eglInitialize
commands
  silent
  printf "=== 1_23 ST1 EGL eglInitialize\n"
  continue
end

break eglMakeCurrent
commands
  silent
  printf "=== 1_23 ST1 EGL eglMakeCurrent\n"
  continue
end

break eglQuerySurface
commands
  silent
  printf "=== 1_23 ST1 EGL eglQuerySurface\n"
  continue
end

break eglSwapBuffers
commands
  silent
  printf "=== 1_23 ST1 EGL eglSwapBuffers\n"
  continue
end

break eglSwapInterval
commands
  silent
  printf "=== 1_23 ST1 EGL eglSwapInterval\n"
  continue
end

break eglTerminate
commands
  silent
  printf "=== 1_23 ST1 EGL eglTerminate\n"
  continue
end

# ANativeWindow calls
rbreak ANativeWindow_

# Thread creation
break pthread_create
commands
  silent
  printf "=== 1_23 THREAD-CREATE rdi=0x%lx rsi(attr)=0x%lx rdx(start_routine)=0x%lx rcx(arg)=0x%lx\n", $rdi, $rsi, $rdx, $rcx
  continue
end

break pthread_setname_np
commands
  silent
  printf "=== 1_23 THREAD-NAME rdi=0x%lx rsi(name)=%s\n", $rdi, (char*)$rsi
  continue
end

run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so --drive-app
printf "=== 1_23 ST1-AT-STOP ===\n"
info registers rdi rsi rdx rcx rax rip
printf "=== 1_23 ST1-RIP-BASE = 0x%lx\n", $rip - (unsigned long)&Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent + 0x1b121f0
bt 15
