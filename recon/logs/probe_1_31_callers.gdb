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

# Level-4 caller functions of the L3 dispatcher 0x51822b8.
set $c1 = 0
break *($b+0x25f54e6)
commands
  silent
  set $c1 = $c1 + 1
  printf "=== 1_31 L4-HIT fn=25f54e6 n=%d\n", $c1
  continue
end
set $c2 = 0
break *($b+0x26403be)
commands
  silent
  set $c2 = $c2 + 1
  printf "=== 1_31 L4-HIT fn=26403be n=%d\n", $c2
  continue
end
set $c3 = 0
break *($b+0x26405c3)
commands
  silent
  set $c3 = $c3 + 1
  printf "=== 1_31 L4-HIT fn=26405c3 n=%d\n", $c3
  continue
end
set $c4 = 0
break *($b+0x51d2cf2)
commands
  silent
  set $c4 = $c4 + 1
  printf "=== 1_31 L4-HIT fn=51d2cf2 n=%d\n", $c4
  continue
end
set $c5 = 0
break *($b+0x51d3466)
commands
  silent
  set $c5 = $c5 + 1
  printf "=== 1_31 L4-HIT fn=51d3466 n=%d\n", $c5
  continue
end
set $c6 = 0
break *($b+0x51d3d78)
commands
  silent
  set $c6 = $c6 + 1
  printf "=== 1_31 L4-HIT fn=51d3d78 n=%d\n", $c6
  continue
end
set $c7 = 0
break *($b+0x51ff3da)
commands
  silent
  set $c7 = $c7 + 1
  printf "=== 1_31 L4-HIT fn=51ff3da n=%d\n", $c7
  continue
end

continue
printf "=== 1_31 L4-TOTALS c1(25f54e6)=%d c2(26403be)=%d c3(26405c3)=%d c4(51d2cf2)=%d c5(51d3466)=%d c6(51d3d78)=%d c7(51ff3da)=%d\n", $c1, $c2, $c3, $c4, $c5, $c6, $c7
printf "=== 1_31 EXITCODE=%d ===\n", $_exitcode
