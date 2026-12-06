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
set env RBX_1_29_DRIVE 1
set $b = 0

handle SIGSEGV stop print nopass
handle SIGABRT stop print nopass

break eglGetDisplay
commands
  silent
  printf "=== 1_29 EGL-GET-DISPLAY rdi=0x%lx\n", $rdi
  continue
end
break eglInitialize
commands
  silent
  printf "=== 1_29 EGL-INITIALIZE dpy=0x%lx major=0x%lx minor=0x%lx\n", $rdi, $rsi, $rdx
  continue
end
break eglChooseConfig
commands
  silent
  printf "=== 1_29 EGL-CHOOSE-CONFIG dpy=0x%lx attribs=0x%lx configs=0x%lx size=%ld\n", $rdi, $rsi, $rdx, $rcx
  continue
end
break eglCreateContext
commands
  silent
  printf "=== 1_29 EGL-CREATE-CONTEXT dpy=0x%lx cfg=0x%lx share=0x%lx attribs=0x%lx\n", $rdi, $rsi, $rdx, $rcx
  continue
end
break eglCreateWindowSurface
commands
  silent
  printf "=== 1_29 EGL-CREATE-WINDOW-SURFACE dpy=0x%lx cfg=0x%lx win=0x%lx attribs=0x%lx\n", $rdi, $rsi, $rdx, $rcx
  continue
end
break eglCreatePbufferSurface
commands
  silent
  printf "=== 1_29 EGL-CREATE-PBUFFER-SURFACE dpy=0x%lx cfg=0x%lx attribs=0x%lx\n", $rdi, $rsi, $rdx
  continue
end
break eglMakeCurrent
commands
  silent
  printf "=== 1_29 EGL-MAKE-CURRENT dpy=0x%lx draw=0x%lx read=0x%lx ctx=0x%lx\n", $rdi, $rsi, $rdx, $rcx
  continue
end
break eglGetProcAddress
commands
  silent
  printf "=== 1_29 EGL-GET-PROC-ADDRESS name=0x%lx\n", $rdi
  continue
end
break eglQuerySurface
commands
  silent
  printf "=== 1_29 EGL-QUERY-SURFACE dpy=0x%lx surf=0x%lx attr=0x%lx val=0x%lx\n", $rdi, $rsi, $rdx, $rcx
  continue
end
break eglSwapInterval
commands
  silent
  printf "=== 1_29 EGL-SWAP-INTERVAL dpy=0x%lx interval=%ld\n", $rdi, $rsi
  continue
end
break eglSwapBuffers
commands
  silent
  printf "=== 1_29 EGL-SWAP-BUFFERS dpy=0x%lx surf=0x%lx\n", $rdi, $rsi
  continue
end

# Anchor after libroblox is loaded, then install absolute breakpoints.
break JNI_OnLoad
run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so --drive-app
set $b = (unsigned long)&Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent - 0x1b121f0
printf "=== 1_29 base=0x%lx\n", $b

break *($b+0x338ca54)
commands
  silent
  printf "=== 1_29 CTOR ENTERED arg2=0x%lx\n", $rsi
  continue
end
break *($b+0x338ca7a)
commands
  silent
  printf "=== 1_29 CTOR CALL this=0x%lx window=0x%lx arg2=0x%lx\n", $rdi, $rsi, $rdx
  continue
end
break *($b+0x338cb72)
commands
  silent
  printf "=== 1_29 ABOUT-EGL-GET-DISPLAY\n"
  continue
end
break *($b+0x338cb8b)
commands
  silent
  printf "=== 1_29 ABOUT-EGL-INITIALIZE display=0x%lx\n", $rdi
  continue
end
break *($b+0x338cd01)
commands
  silent
  printf "=== 1_29 ABOUT-EGL-CREATE-CONTEXT\n"
  continue
end
break *($b+0x338cd7c)
commands
  silent
  printf "=== 1_29 ABOUT-EGL-MAKE-CURRENT\n"
  continue
end
break *($b+0x338db8a)
commands
  silent
  printf "=== 1_29 ABOUT-EGL-CREATE-WINDOW-SURFACE\n"
  continue
end
break *($b+0x338e0fb)
commands
  silent
  printf "=== 1_29 ABOUT-EGL-CHOOSE-CONFIG\n"
  continue
end

# After the ctor wrapper returns, dump the 0x50-byte device object and its vtable.
break *($b+0x338ca8c)
commands
  silent
  printf "=== 1_29 DEVICE this=0x%lx\n", $rax
  printf "=== 1_29 DEVICE vptr=0x%lx\n", *(unsigned long*)$rax
  printf "=== 1_29 DEVICE slots:\n"
  printf "  +0x00 = 0x%lx\n", *(unsigned long*)(*(unsigned long*)$rax + 0x00)
  printf "  +0x08 = 0x%lx\n", *(unsigned long*)(*(unsigned long*)$rax + 0x08)
  printf "  +0x10 = 0x%lx\n", *(unsigned long*)(*(unsigned long*)$rax + 0x10)
  printf "  +0x18 = 0x%lx\n", *(unsigned long*)(*(unsigned long*)$rax + 0x18)
  printf "  +0x20 = 0x%lx\n", *(unsigned long*)(*(unsigned long*)$rax + 0x20)
  printf "  +0x28 = 0x%lx\n", *(unsigned long*)(*(unsigned long*)$rax + 0x28)
  printf "  +0x30 = 0x%lx\n", *(unsigned long*)(*(unsigned long*)$rax + 0x30)
  printf "  +0x38 = 0x%lx\n", *(unsigned long*)(*(unsigned long*)$rax + 0x38)
  printf "  +0x40 = 0x%lx\n", *(unsigned long*)(*(unsigned long*)$rax + 0x40)
  printf "  +0x48 = 0x%lx\n", *(unsigned long*)(*(unsigned long*)$rax + 0x48)
  printf "=== 1_29 DEVICE fields:\n"
  printf "  [0x00]=0x%lx [0x10]=0x%lx [0x18]=0x%lx [0x20]=0x%lx\n", *(unsigned long*)$rax, *(unsigned long*)($rax+0x10), *(unsigned long*)($rax+0x18), *(unsigned long*)($rax+0x20)
  printf "  [0x28]=0x%lx [0x30]=0x%lx [0x38]=0x%lx [0x40]=0x%lx [0x48]=0x%lx\n", *(unsigned long*)($rax+0x28), *(unsigned long*)($rax+0x30), *(unsigned long*)($rax+0x38), *(unsigned long*)($rax+0x40), *(unsigned long*)($rax+0x48)
  continue
end

continue
printf "=== 1_29 EXITCODE=%d ===\n", $_exitcode
