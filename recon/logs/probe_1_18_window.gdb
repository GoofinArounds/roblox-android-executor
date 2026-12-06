set pagination off
set confirm off
set width 0
set debuginfod enabled off
set breakpoint pending on
set env LD_LIBRARY_PATH=build/android_stubs
set env RBX_FAKE_SINGLETON 1
handle SIGSEGV stop print nopass
handle SIGABRT stop print nopass

break JNI_OnLoad
run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so --drive-app
set $b = (unsigned long)&Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent - 0x1b121f0
printf "=== 1_18 BASE = 0x%lx\n", $b
printf "=== 1_18 FLAG-BEFORE 708c1f0 = 0x%x\n", *(unsigned char *)($b + 0x708c1f0)
printf "=== 1_18 SINGLETON-BEFORE 73dc000 = 0x%lx\n", *(unsigned long *)($b + 0x73dc000)
delete 1

# EGL breakpoints
break eglInitialize
commands
silent
printf "=== 1_18 EGL-CALL eglInitialize\n"
continue
end

break eglGetDisplay
commands
silent
printf "=== 1_18 EGL-CALL eglGetDisplay\n"
continue
end

break eglChooseConfig
commands
silent
printf "=== 1_18 EGL-CALL eglChooseConfig\n"
continue
end

break eglCreateContext
commands
silent
printf "=== 1_18 EGL-CALL eglCreateContext\n"
continue
end

break eglCreateWindowSurface
commands
silent
printf "=== 1_18 EGL-CALL eglCreateWindowSurface\n"
continue
end

break eglMakeCurrent
commands
silent
printf "=== 1_18 EGL-CALL eglMakeCurrent\n"
continue
end

break *($b + 0x2c79c7c)
commands
silent
printf "=== 1_18 CRASH-2c79c7c tid=%d\n", $_thread
continue
end

continue
printf "=== 1_18 STOP RIP-BASE = 0x%lx\n", $rip - $b
printf "=== 1_18 EXIT normally\n"
bt 8
