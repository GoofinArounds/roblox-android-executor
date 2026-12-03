#!/usr/bin/env gdb -batch

# Phase 1.8c gdb script: disable ASLR, then set breakpoints at known offsets

set env LD_LIBRARY_PATH=build/android_stubs
set pagination off
handle SIGABRT stop print

# Disable ASLR so the library loads at a predictable address
set disable-randomization on

# Set breakpoints as pending - they'll resolve when libroblox loads
set breakpoint pending on

break *0x1ae98ce
break *0x1aebac5
break *0x1aebd34
break *0x1aebd58
break *0x1aebdfa
break *0x1aebeac
break *0x1b0f0b8
break *0x1aeba26

handle SIGABRT stop print

run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so

# After breakpoints hit, capture state
bt 6
info registers rax rbx rcx rdi rsi r12 r13 r14 r15
continue
bt 6
info registers rax rbx rcx rdi rsi r12 r13 r14 r15