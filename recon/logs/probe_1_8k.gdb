set pagination off
set confirm off
set width 0
set debuginfod enabled off
set env LD_LIBRARY_PATH=build/android_stubs
handle SIGABRT stop print nopass

catch load libroblox.unpacked
run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so

# $b is the runtime load base. The exported symbol is at file vaddr 0x1b121f0.
set $b = (unsigned long)&Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent - 0x1b121f0
printf "=== 1_8k BASE = 0x%lx\n", $b
printf "=== 1_8k 70b0960 = 0x%lx\n", *(unsigned long*)($b + 0x70b0960)
printf "=== 1_8k 70b0968 = 0x%lx\n", *(unsigned long*)($b + 0x70b0968)
printf "=== 1_8k 808a0a0 = 0x%x\n", *(unsigned char*)($b + 0x808a0a0)

break *($b + 0x1aeb007)
commands
  silent
  printf "=== 1_8k ENTRY 1aeb007 rdi=0x%lx rsi=0x%lx rdx=0x%lx rcx=0x%lx r8=0x%lx r9=0x%lx\n", $rdi, $rsi, $rdx, $rcx, $r8, $r9
  printf "=== 1_8k ENTRY-GLOBALS [70b0960]=0x%lx [70b0968]=0x%lx\n", *(unsigned long*)($b + 0x70b0960), *(unsigned long*)($b + 0x70b0968)
  continue
end

break *($b + 0x1aeb04b)
commands
  silent
  printf "=== 1_8k AFTER 1aeb30a rax=0x%lx\n", $rax
  continue
end

break *($b + 0x1aeb04e)
commands
  silent
  printf "=== 1_8k ALIGN-GLOBAL [70b0960]=0x%lx\n", *(unsigned long*)($b + 0x70b0960)
  continue
end

break *($b + 0x1aeb037)
commands
  silent
  printf "=== 1_8k ARG1-CHECK rdi=0x%lx (je 1aeb1e3 if zero)\n", $rdi
  continue
end

break *($b + 0x1aeb07d)
commands
  silent
  printf "=== 1_8k POST-ALIGN r13=0x%lx rcx=0x%lx rsi=0x%lx r14=0x%lx\n", $r13, $rcx, $rsi, $r14
  continue
end

break *($b + 0x1aeb09d)
commands
  silent
  printf "=== 1_8k ALIGN-VALID-CHECK jne 1aeb2ea eflags=0x%lx al=0x%x dl=0x%x r13=0x%lx rcx=0x%lx\n", $eflags, $al, $dl, $r13, $rcx
  continue
end

break *($b + 0x1aeb0d9)
commands
  silent
  printf "=== 1_8k FASTPATH-CHECK jae 1aeb166 r14shr3=0x%lx r13=0x%lx\n", ($r14 >> 3), $r13
  continue
end

break *($b + 0x1aeb16f)
commands
  silent
  printf "=== 1_8k OVERFLOW-CHECK jae 1aeb1e3 r14=0x%lx r13=0x%lx notr13=0x%lx\n", $r14, $r13, (~$r13)
  continue
end

break *($b + 0x1aeb0c2)
commands
  silent
  printf "=== 1_8k THRESH-CHECK [70b0968]=0x%lx r13=0x%lx r14=0x%lx\n", *(unsigned long*)($b + 0x70b0968), $r13, $r14
  continue
end

break *($b + 0x1aeb0f8)
commands
  silent
  printf "=== 1_8k CALL#1 1aeb37e rdi=0x%lx rsi=0x%lx rdx=0x%lx rcx=0x%lx\n", $rdi, $rsi, $rdx, $rcx
  continue
end

break *($b + 0x1aeb0fd)
commands
  silent
  printf "=== 1_8k RET#1 rax=0x%lx\n", $rax
  continue
end

break *($b + 0x1aeb175)
commands
  silent
  printf "=== 1_8k FIRSTTIME-FLAG [808a0a0]=0x%x\n", *(unsigned char*)($b + 0x808a0a0)
  continue
end

break *($b + 0x1aeb198)
commands
  silent
  printf "=== 1_8k CALL#2 1aeb37e rdi=0x%lx rsi=0x%lx\n", $rdi, $rsi
  continue
end

break *($b + 0x1aeb19d)
commands
  silent
  printf "=== 1_8k RET#2 rax=0x%lx\n", $rax
  continue
end

break *($b + 0x1aeb1ff)
commands
  silent
  printf "=== 1_8k CALL#3 1aeb37e rdi=0x%lx rsi=0x%lx\n", $rdi, $rsi
  continue
end

break *($b + 0x1aeb204)
commands
  silent
  printf "=== 1_8k RET#3 rax=0x%lx\n", $rax
  continue
end

break *($b + 0x1aeb1e3)
commands
  silent
  printf "=== 1_8k EXIT 1aeb1e3 caller=0x%lx savedrbp=0x%lx r14=0x%lx r13=0x%lx\n", *(unsigned long*)($rbp + 8), *(unsigned long*)$rbp, $r14, $r13
  continue
end

break *($b + 0x1aeb2e3)
commands
  silent
  printf "=== 1_8k EXIT 1aeb2e3 r12=0x%lx caller=0x%lx\n", $r12, *(unsigned long*)($rbp + 8)
  continue
end

break *($b + 0x1aeb2ea)
commands
  silent
  printf "=== 1_8k EXIT 1aeb2ea r12=0x%lx caller=0x%lx\n", $r12, *(unsigned long*)($rbp + 8)
  continue
end

break *($b + 0x1aecda2)
commands
  silent
  printf "=== 1_8k ERRORLOG 1aecda2\n"
  continue
end

break *($b + 0x1aececa)
commands
  silent
  printf "=== 1_8k FREE 1aececa rdi=0x%lx\n", $rdi
  continue
end

break *($b + 0x2c70190)
commands
  silent
  printf "=== 1_8k ABORT 2c70190 rax=0x%lx\n", $rax
  bt 8
  continue
end

continue
