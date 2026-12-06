set pagination off
set confirm off
set width 0
set height 0
set debuginfod enabled off
set breakpoint pending on
set env LD_LIBRARY_PATH=build/android_stubs
set env RBX_FAKE_SINGLETON 1
set env RBX_1_27_FLAGS 1

break eglChooseConfig
commands
  silent
  printf "=== 1_26 EGL eglChooseConfig\n"
  continue
end
break eglCreateContext
commands
  silent
  printf "=== 1_26 EGL eglCreateContext\n"
  continue
end
break eglCreatePbufferSurface
commands
  silent
  printf "=== 1_26 EGL eglCreatePbufferSurface\n"
  continue
end
break eglCreateWindowSurface
commands
  silent
  printf "=== 1_26 EGL eglCreateWindowSurface\n"
  continue
end
break eglDestroyContext
commands
  silent
  printf "=== 1_26 EGL eglDestroyContext\n"
  continue
end
break eglDestroySurface
commands
  silent
  printf "=== 1_26 EGL eglDestroySurface\n"
  continue
end
break eglGetConfigAttrib
commands
  silent
  printf "=== 1_26 EGL eglGetConfigAttrib\n"
  continue
end
break eglGetCurrentContext
commands
  silent
  printf "=== 1_26 EGL eglGetCurrentContext\n"
  continue
end
break eglGetDisplay
commands
  silent
  printf "=== 1_26 EGL eglGetDisplay\n"
  continue
end
break eglGetError
commands
  silent
  printf "=== 1_26 EGL eglGetError\n"
  continue
end
break eglGetProcAddress
commands
  silent
  printf "=== 1_26 EGL eglGetProcAddress\n"
  continue
end
break eglInitialize
commands
  silent
  printf "=== 1_26 EGL eglInitialize\n"
  continue
end
break eglMakeCurrent
commands
  silent
  printf "=== 1_26 EGL eglMakeCurrent\n"
  continue
end
break eglQuerySurface
commands
  silent
  printf "=== 1_26 EGL eglQuerySurface\n"
  continue
end
break eglSwapBuffers
commands
  silent
  printf "=== 1_26 EGL eglSwapBuffers\n"
  continue
end
break eglSwapInterval
commands
  silent
  printf "=== 1_26 EGL eglSwapInterval\n"
  continue
end
break eglTerminate
commands
  silent
  printf "=== 1_26 EGL eglTerminate\n"
  continue
end

run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so --drive-app
printf "=== 1_26 EXITCODE=%d ===\n", $_exitcode
