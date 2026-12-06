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

break JNI_OnLoad
run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so --drive-app
set $b = (unsigned long)&Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent - 0x1b121f0
printf "=== 1_24 ST3 BASE = 0x%lx\n", $b
delete 1

# Break at call *0x710(%rax) inside UpdateSurfaceGame - after this call, rax = JNIEnv.vtable[0x710](env, extra)
break *($b + 0x2c78489)
commands
  silent
  printf "=== 1_24 ST3 VTBL-CALL-710 tid=%d rax(vtable_ptr)=0x%lx rdi(env)=0x%lx rsi(extra)=0x%lx\n", $_thread, $rax, $rdi, $rsi
  continue
end

# Break at mov (%r15),%rax - rax = *(r15) where r15 = result of JNIEnv.vtable[0x710] call
break *($b + 0x2c7854b)
commands
  silent
  printf "=== 1_24 ST3 VTBL-RESULT tid=%d r15=0x%lx\n", $_thread, $r15
  x/gx $r15
  printf "=== 1_24 ST3 VTBL-RESULT rax after mov (%r15),%rax = 0x%lx\n", $_thread, $rax
  continue
end

continue
printf "=== 1_24 ST3-AT-EXIT ===\n"
printf "=== 1_24 ST3 RIP-BASE = 0x%lx\n", $rip - $b
bt 8
