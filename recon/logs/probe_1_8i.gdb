set pagination off
set confirm off
set width 0
set debuginfod enabled off
set env LD_LIBRARY_PATH=build/android_stubs
handle SIGABRT stop print nopass

catch load libroblox.unpacked
run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so

# $b = runtime load base; nativeRecordTouchEvent is at file vaddr 0x1b121f0.
set $b = (unsigned long)&Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent - 0x1b121f0
printf "=== 1_8i BASE = 0x%lx\n", $b

break *($b + 0x1aebac5)
commands
  silent
  printf "=== 1aebac5 entry: rsi=0x%lx rdi=0x%lx\n", $rsi, $rdi
  continue
end

break *($b + 0x1aebeac)
commands
  silent
  printf "=== 1aebeac entry: rdi=0x%lx rsi=0x%lx rdx=0x%lx rcx=0x%lx\n", $rdi, $rsi, $rdx, $rcx
  continue
end

break *($b + 0x1aebf06)
commands
  silent
  printf "=== 1aebf06 je 1aec24c: rax=0x%lx r15=0x%lx\n", $rax, $r15
  continue
end

break *($b + 0x1aec24c)
commands
  silent
  printf "=== 1aec24c global-check: rdi=0x%lx rsi=0x%lx r15=0x%lx\n", $rdi, $rsi, $r15
  printf "  global@70b0908 = 0x%lx: 0x%08x\n", $b + 0x70b0908, *(unsigned int*)($b + 0x70b0908)
  continue
end

break *($b + 0x1aea2cf)
commands
  silent
  printf "=== 1aea2cf entry: rdi=0x%lx rsi=0x%lx\n", $rdi, $rsi
  continue
end

break *($b + 0x1aea2d7)
commands
  silent
  printf "=== ret@1aea2d7 (in 1aea2cf): rax=0x%lx al=0x%x\n", $rax, $al
  continue
end

break *($b + 0x1aec2ad)
commands
  silent
  printf "=== 1aec2ad call 1aec3a3: rdi=0x%lx rsi=0x%lx rdx=0x%lx rcx=0x%lx\n", $rdi, $rsi, $rdx, $rcx
  continue
end

break *($b + 0x1aec2b2)
commands
  silent
  printf "=== 1aec2b2 after 1aec3a3: rax=0x%lx\n", $rax
  continue
end

break *($b + 0x1aec3a3)
commands
  silent
  printf "=== 1aec3a3 entry: rdi=0x%lx rsi=0x%lx rdx=0x%lx rcx=0x%lx\n", $rdi, $rsi, $rdx, $rcx
  continue
end

break *($b + 0x1aec440)
commands
  silent
  printf "=== 1aec440 call 1aec771: rdi=0x%lx rsi=0x%lx rdx=0x%lx rcx=0x%lx\n", $rdi, $rsi, $rdx, $rcx
  continue
end

break *($b + 0x1aec445)
commands
  silent
  printf "=== 1aec445 after 1aec771: rax=0x%lx\n", $rax
  continue
end

break *($b + 0x1aec4d4)
commands
  silent
  printf "=== 1aec4d4 call 1aecc29: rdi=0x%lx rsi=0x%lx rdx=0x%lx rcx=0x%lx r8=0x%lx r9=0x%lx\n", $rdi, $rsi, $rdx, $rcx, $r8, $r9
  continue
end

break *($b + 0x1aec4d9)
commands
  silent
  printf "=== 1aec4d9 after 1aecc29: rax=0x%lx\n", $rax
  continue
end

break *($b + 0x1aec747)
commands
  silent
  printf "=== 1aec747 xor r14d (propagator)\n"
  continue
end

break *($b + 0x1aec7af)
commands
  silent
  printf "=== 1aec7af call 1aeca65: rdi=0x%lx rsi=0x%lx rdx=0x%lx rcx=0x%lx\n", $rdi, $rsi, $rdx, $rcx
  continue
end

break *($b + 0x1aeca65)
commands
  silent
  printf "=== 1aeca65 entry: rdi=0x%lx rsi=0x%lx rdx=0x%lx rcx=0x%lx\n", $rdi, $rsi, $rdx, $rcx
  continue
end

break *($b + 0x1aecb4a)
commands
  silent
  printf "=== 1aecb4a error path in 1aeca65: r12=0x%lx\n", $r12
  continue
end

break *($b + 0x1aecb4e)
commands
  silent
  printf "=== 1aecb4e in 1aeca65: rax=0x%lx\n", $rax
  continue
end

break *($b + 0x1aec7b4)
commands
  silent
  printf "=== 1aec7b4 rax_after_1aeca65=0x%lx\n", $rax
  continue
end

break *($b + 0x1aec7b7)
commands
  silent
  printf "=== 1aec7b7 jne: eflags=0x%lx (ZF=%d)\n", $eflags, ($eflags >> 6) & 1
  continue
end

break *($b + 0x1aec7c9)
commands
  silent
  printf "=== 1aec7c9 call 1aea2cf: rdi=0x%lx rsi=0x%lx\n", $rdi, $rsi
  continue
end

break *($b + 0x1aec7ce)
commands
  silent
  printf "=== 1aec7ce al_after_1aea2cf=0x%x (al=%d)\n", $al, $al
  continue
end

break *($b + 0x1aec7d2)
commands
  silent
  printf "=== 1aec7d2 xor eax (small-path zeroing site)\n"
  continue
end

break *($b + 0x1aecc29)
commands
  silent
  printf "=== 1aecc29 entry: rdi=0x%lx rsi=0x%lx rdx=0x%lx rcx=0x%lx r8=0x%lx r9=0x%lx\n", $rdi, $rsi, $rdx, $rcx, $r8, $r9
  continue
end

break *($b + 0x1aecc5a)
commands
  silent
  printf "=== 1aecc5a: val_0x70b0628=0x%x\n", *(unsigned int*)($b + 0x70b0628)
  continue
end

break *($b + 0x1aecc61)
commands
  silent
  printf "=== 1aecc61 je: eflags=0x%lx (ZF=%d)\n", $eflags, ($eflags >> 6) & 1
  continue
end

break *($b + 0x1aecc67)
commands
  silent
  printf "=== 1aecc67 test rbx (early error): rbx=0x%lx\n", $rbx
  continue
end

break *($b + 0x1aecc6c)
commands
  silent
  printf "=== 1aecc6c: val_0x70b0620=0x%lx\n", *(unsigned long*)($b + 0x70b0620)
  continue
end

break *($b + 0x1aecc79)
commands
  silent
  printf "=== 1aecc79 je 1aeccd8: r13=0x%lx eflags=0x%lx (ZF=%d)\n", $r13, $eflags, ($eflags >> 6) & 1
  continue
end

break *($b + 0x1aeccd8)
commands
  silent
  printf "=== 1aeccd8 r13==0 path taken\n"
  continue
end

break *($b + 0x1aecd00)
commands
  silent
  printf "=== 1aecd00 jmp 1aeb007 (tail call)\n"
  continue
end

break *($b + 0x1aecc74)
commands
  silent
  printf "=== 1aecc74 jne: eflags=0x%lx (ZF=%d)\n", $eflags, ($eflags >> 6) & 1
  continue
end

break *($b + 0x1aecd26)
commands
  silent
  printf "=== 1aecd26 call 1aeb007: rdi=0x%lx rsi=0x%lx rdx=0x%lx rcx=0x%lx\n", $rdi, $rsi, $rdx, $rcx
  continue
end

break *($b + 0x1aeb007)
commands
  silent
  printf "=== 1aeb007 entry: rdi=0x%lx rsi=0x%lx rdx=0x%lx rcx=0x%lx r8=0x%lx r9=0x%lx\n", $rdi, $rsi, $rdx, $rcx, $r8, $r9
  continue
end

break *($b + 0x1aeb2fa)
commands
  silent
  printf "=== ret@1aeb2fa (in 1aeb007): rax=0x%lx\n", $rax
  continue
end

break *($b + 0x1aecd2b)
commands
  silent
  printf "=== 1aecd2b after 1aeb007: rax=0x%lx\n", $rax
  continue
end

break *($b + 0x1aecd2e)
commands
  silent
  printf "=== 1aecd2e je: eflags=0x%lx (ZF=%d)\n", $eflags, ($eflags >> 6) & 1
  continue
end

break *($b + 0x1aecd6e)
commands
  silent
  printf "=== 1aecd6e xor r14d\n"
  continue
end

break *($b + 0x1aecd7d)
commands
  silent
  printf "=== 1aecd7d init: rdi=0x%lx\n", $rdi
  continue
end

break *($b + 0x1aecd88)
commands
  silent
  printf "=== 1aecd88 call 6a695db: rdi=0x%lx\n", $rdi
  continue
end

break *($b + 0x1aecd8d)
commands
  silent
  printf "=== 1aecd8d after 6a695db: rax=0x%lx val_0x70b0620=0x%lx val_0x70b0628=0x%x\n", $rax, *(unsigned long*)($b + 0x70b0620), *(unsigned int*)($b + 0x70b0628)
  continue
end

break *($b + 0x1aebd33)
commands
  silent
  printf "=== ret@1aebd33: rax=0x%lx rdi=0x%lx rsi=0x%lx\n", $rax, $rdi, $rsi
  continue
end

break *($b + 0x1aec330)
commands
  silent
  printf "=== ret@1aec330: rax=0x%lx (1aebeac ret)\n", $rax
  continue
end

break *($b + 0x1aeba26)
commands
  silent
  printf "=== 1aeba26 failure log: rsi=0x%lx\n", $rsi
  continue
end

break *($b + 0x2c70190)
commands
  silent
  printf "=== 2c70190 ABORT\n"
  bt 8
  continue
end

continue
