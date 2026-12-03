#!/usr/bin/env gdb -batch

# Phase 1.8c gdb script: use pending breakpoints correctly

set env LD_LIBRARY_PATH=build/android_stubs
set pagination off
set stop-on-solib-events 1
handle SIGABRT stop print

# Enable pending breakpoints BEFORE setting them
set breakpoint pending on

# Set all breakpoints as pending (by file offset) - they'll resolve when libroblox loads
break *0x1ae98ce
break *0x1aebac5
break *0x1aebd34
break *0x1aebd58
break *0x1aebdfa
break *0x1aebeac
break *0x1b0f0b8
break *0x1aeba26

# Now run the program - breakpoints will resolve when libroblox loads
run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so

# After breakpoints hit, capture state
bt 6
info registers rax rbx rcx rdi rsi r12 r13 r14 r15
continue
bt 6
info registers rax rbx rcx rdi rsi r12 r13 r14 r15