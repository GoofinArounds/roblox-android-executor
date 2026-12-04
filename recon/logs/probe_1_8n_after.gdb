set pagination off
set confirm off
set width 0
set debuginfod enabled off
set breakpoint pending on
set env LD_LIBRARY_PATH=build/android_stubs
handle SIGSEGV stop print nopass
handle SIGABRT stop print nopass

catch load libroblox.unpacked
run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so

set $b = (unsigned long)&Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent - 0x1b121f0
printf "=== 1_8n_AFTER BASE = 0x%lx\n", $b
set $hit_getenv = 0
set $hit_exceptioncheck = 0
set $hit_slot228 = 0

break *($b+0x1fa904d)
commands
  silent
  printf "=== 1_8n_AFTER WRAPPER-INSTALL vm=0x%lx installed_functions=0x%lx file=0x%lx\n", $rbx, *(unsigned long*)$rbx, *(unsigned long*)$rbx - $b
  printf "=== 1_8n_AFTER saved_host_invoke[0x7739f48]=0x%lx\n", *(unsigned long*)($b+0x7739f48)
  continue
end

break *($b+0x6a3dddb)
commands
  silent
  printf "=== 1_8n_AFTER LIB-GETENV-DISPATCH host_invoke=0x%lx slot30=0x%lx vm=0x%lx penv=0x%lx\n", $rax, *(unsigned long*)($rax+0x30), $r15, $rbx
  continue
end

break *0x402e20
commands
  silent
  set $hit_getenv = $hit_getenv + 1
  printf "=== 1_8n_AFTER CORRECT-DISPATCH host_invoke_GetEnv hit=%d vm=0x%lx penv=0x%lx\n", $hit_getenv, $rdi, $rsi
  continue
end

break *($b+0x1faa014)
commands
  silent
  set $hit_slot228 = $hit_slot228 + 1
  printf "=== 1_8n_AFTER SLOT228-SITE-B rax(table)=0x%lx slot720=0x%lx rdi(env)=0x%lx\n", $rax, *(unsigned long*)($rax+0x720), $rdi
  info symbol *(unsigned long*)($rax+0x720)
  continue
end

break *($b+0x1faa01a)
commands
  silent
  printf "=== 1_8n_AFTER SLOT228-RETURNED rax=0x%lx\n", $rax
  continue
end

break *0x402ef0
commands
  silent
  set $hit_exceptioncheck = $hit_exceptioncheck + 1
  printf "=== 1_8n_AFTER HOST-EXCEPTIONCHECK hit=%d env=0x%lx\n", $hit_exceptioncheck, $rdi
  continue
end

continue

printf "=== 1_8n_AFTER AT-STOP ===\n"
printf "=== 1_8n_AFTER hits getenv=%d slot228=%d exceptioncheck=%d\n", $hit_getenv, $hit_slot228, $hit_exceptioncheck
bt 12
printf "=== 1_8n_AFTER RIP = 0x%lx\n", $rip
info registers rip rax rdi rbx
