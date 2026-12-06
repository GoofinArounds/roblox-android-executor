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
printf "=== 1_32 DIVERGE base=0x%lx\n", $b

# StartAppWithParams milestones (entry 0x23ce6be, ret 0x23ce8ac).
break *($b+0x23ce6be)
commands
  silent
  printf "=== 1_32 SAP-ENTRY arg1=0x%lx\n", $rdx
  continue
end
break *($b+0x23ce755)
commands
  silent
  printf "=== 1_32 SAP-AFTER-GETOBJECTCLASS rax=0x%lx\n", $rax
  continue
end
break *($b+0x23ce7d7)
commands
  silent
  printf "=== 1_32 SAP-AFTER-JNI-0x710 rax=0x%lx\n", $rax
  continue
end
break *($b+0x23ce7ef)
commands
  silent
  printf "=== 1_32 SAP-AFTER-HELPER-23cea0a\n"
  continue
end
break *($b+0x23ce82f)
commands
  silent
  printf "=== 1_32 SAP-BEFORE-ALLOC\n"
  continue
end
break *($b+0x23ce87a)
commands
  silent
  printf "=== 1_32 SAP-CALL-2c7d617\n"
  continue
end
break *($b+0x23ce886)
commands
  silent
  printf "=== 1_32 SAP-CALL-2c765a0\n"
  continue
end
break *($b+0x23ce89b)
commands
  silent
  printf "=== 1_32 SAP-EPILOGUE-REACHED\n"
  continue
end

# Task/class object that owns the installer: vtable 0x6f69f98 -> [0]=0x5ee3fae.
# If any of these run, the scheduler/task object was instantiated.
break *($b+0x5ee3fae)
commands
  silent
  printf "=== 1_32 TASK-VTABLE0 0x5ee3fae\n"
  continue
end
break *($b+0x5ee43d0)
commands
  silent
  printf "=== 1_32 TASK-VTABLE1 0x5ee43d0\n"
  continue
end
break *($b+0x23d0f98)
commands
  silent
  printf "=== 1_32 TASK-VTABLE3 0x23d0f98\n"
  continue
end
break *($b+0x23d196c)
commands
  silent
  printf "=== 1_32 TASK-VTABLE4 0x23d196c\n"
  continue
end

# The other caller of the slot driver (0x23cffea, 0x5ee4c7c) tells us if the
# task path is live through a different entry.
break *($b+0x23cffea)
commands
  silent
  printf "=== 1_32 CALLSITE-23cffea->23d1c7a\n"
  continue
end

continue
printf "=== 1_32 DIVERGE-EXIT exitcode=%d ===\n", $_exitcode
