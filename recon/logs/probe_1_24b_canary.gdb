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
printf "=== 1_24b CANARY BASE = 0x%lx\n", $b
delete 1

# 0x2c78489: call *0x710(%rax) -- JNI slot 226 (NewWeakGlobalRef)
break *($b + 0x2c78489)
commands
  silent
  printf "=== 1_24b CANARY SLOT226 tid=%d rax(functions)=0x%lx slot226(fn)=0x%lx rdi(env)=0x%lx rsi(arg)=0x%lx\n", $_thread, $rax, *(unsigned long*)($rax + 0x710), $rdi, $rsi
  continue
end

# 0x2c78555: after `mov (%rax),%rax`, rax holds __stack_chk_guard itself
break *($b + 0x2c78555)
commands
  silent
  printf "=== 1_24b CANARY GUARD-VALUE tid=%d rax=0x%lx eax=0x%x (=%d)\n", $_thread, $rax, $eax, $eax
  continue
end

# 0x2c7856c: ret -- rax is the function's return register
break *($b + 0x2c7856c)
commands
  silent
  printf "=== 1_24b CANARY AT-RET tid=%d rax=0x%lx eax=0x%x (=%d) r15(weakref)=0x%lx\n", $_thread, $rax, $eax, $eax, $r15
  continue
end

continue
printf "=== 1_24b CANARY NORETURN-REACHED ===\n"
