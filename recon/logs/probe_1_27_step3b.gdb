set pagination off
set confirm off
set width 0
set height 0
set debuginfod enabled off
set breakpoint pending on
set env LD_LIBRARY_PATH=build/android_stubs
set env RBX_FAKE_SINGLETON 1
set env RBX_1_27_DIRECT 1
set $b = 0

break eglInitialize
commands
  silent
  printf "=== 1_27 EGL eglInitialize\n"
  continue
end
break eglGetDisplay
commands
  silent
  printf "=== 1_27 EGL eglGetDisplay\n"
  continue
end
break eglChooseConfig
commands
  silent
  printf "=== 1_27 EGL eglChooseConfig\n"
  continue
end
break eglCreateContext
commands
  silent
  printf "=== 1_27 EGL eglCreateContext\n"
  continue
end
break eglCreateWindowSurface
commands
  silent
  printf "=== 1_27 EGL eglCreateWindowSurface\n"
  continue
end
break eglMakeCurrent
commands
  silent
  printf "=== 1_27 EGL eglMakeCurrent\n"
  continue
end
break eglGetProcAddress
commands
  silent
  printf "=== 1_27 EGL eglGetProcAddress\n"
  continue
end
break eglSwapBuffers
commands
  silent
  printf "=== 1_27 EGL eglSwapBuffers\n"
  continue
end

# Anchor after libroblox is loaded, then install absolute breakpoints.
break JNI_OnLoad
run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so --drive-app
set $b = (unsigned long)&Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent - 0x1b121f0
printf "=== 1_27 base=0x%lx\n", $b

break *($b+0x2c7ce04)
commands
  silent
  printf "=== 1_27 RUN ENTERED task=0x%lx\n", $rdi
  printf "=== 1_27 FLAGS at run: 0x7739e88=%u 0x70aceb8=%u\n", *(unsigned char*)($b+0x7739e88), *(unsigned char*)($b+0x70aceb8)
  continue
end
break *($b+0x2c7ce38)
commands
  silent
  printf "=== 1_27 JNI +0xc8 (NewLocalRef) table=0x%lx target=0x%lx\n", $rax, *(unsigned long*)($rax+0xc8)
  info symbol *(unsigned long*)($rax+0xc8)
  continue
end
break *($b+0x2c7ce50)
commands
  silent
  printf "=== 1_27 JNI +0xf8 (GetObjectClass) table=0x%lx target=0x%lx\n", $rax, *(unsigned long*)($rax+0xf8)
  info symbol *(unsigned long*)($rax+0xf8)
  continue
end
break *($b+0x2c7ce6e)
commands
  silent
  printf "=== 1_27 JNI +0x108 (GetMethodID) table=0x%lx target=0x%lx\n", $r8, *(unsigned long*)($r8+0x108)
  info symbol *(unsigned long*)($r8+0x108)
  continue
end
break *($b+0x2c7ce86)
commands
  silent
  printf "=== 1_27 CALLVOID callsite env=0x%lx obj=0x%lx mid=0x%lx\n", $rdi, $rsi, $rdx
  continue
end

continue
printf "=== 1_27 EXITCODE=%d ===\n", $_exitcode
