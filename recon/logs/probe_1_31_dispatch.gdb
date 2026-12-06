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
printf "=== 1_31 base=0x%lx\n", $b

# Level 3 dispatcher: enum in %esi; case 8 (esi==9) is the scene path.
set $l3 = 0
set $l3n9 = 0
break *($b+0x51822b8)
commands
  silent
  set $l3 = $l3 + 1
  if $esi == 9
    set $l3n9 = $l3n9 + 1
  end
  if $l3 <= 60
    printf "=== 1_31 L3-HIT n=%d rdi=0x%lx esi=%d rdx=0x%lx rcx=0x%lx\n", $l3, $rdi, $esi, $rdx, $rcx
  end
  continue
end

# The case-8 cold block that tail-jumps into level 2 (0x518f1fc).
break *($b+0x5182587)
commands
  silent
  printf "=== 1_31 L3-CASE8-ENTER rdi=0x%lx\n", $rdi
  continue
end

# Level 2 and level 1 entries.
set $l2 = 0
break *($b+0x518f1fc)
commands
  silent
  set $l2 = $l2 + 1
  if $l2 <= 20
    printf "=== 1_31 L2-ENTER n=%d rdi=0x%lx esi=0x%lx\n", $l2, $rdi, $rsi
  end
  continue
end
set $l1 = 0
break *($b+0x5190511)
commands
  silent
  set $l1 = $l1 + 1
  printf "=== 1_31 L1-ENTER n=%d rdi=0x%lx esi=0x%lx\n", $l1, $rdi, $rsi
  continue
end

# 1.30 chain tail (expected 0).
break *($b+0x5190a2a)
commands
  silent
  printf "=== 1_31 SCENE-CALLER-ENTER rdi=0x%lx rsi=0x%lx\n", $rdi, $rsi
  continue
end
break *($b+0x23d2874)
commands
  silent
  printf "=== 1_31 FACTORY-ENTER type=%d\n", $edi
  continue
end

continue
printf "=== 1_31 L3-TOTAL=%d L3-ESI9=%d L2-TOTAL=%d L1-TOTAL=%d\n", $l3, $l3n9, $l2, $l1
printf "=== 1_31 EXITCODE=%d ===\n", $_exitcode
