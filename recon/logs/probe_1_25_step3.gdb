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

# Compute the libroblox base from a stable exported symbol once JNI_OnLoad hits.
break JNI_OnLoad
commands
  silent
  set $b = (unsigned long)&Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent - 0x1b121f0
  printf "=== 1_25 NEWWEAK BASE=0x%lx\n", $b
  delete 1
  continue
end

# Break on the shim's weak-ref function (local symbol, mangled form).
break _ZN2ls12_GLOBAL__N_1L28host_native_NewWeakGlobalRefEP7JNIEnv_Pv
commands
  silent
  printf "=== 1_25 NEWWEAK obj=0x%lx ret=0x%lx liboff=0x%lx\n", $rsi, *(unsigned long*)$rsp, *(unsigned long*)$rsp - $b
  bt 5
  continue
end

run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so --drive-app
printf "=== 1_25 NEWWEAK EXITCODE=%d ===\n", $_exitcode
