# Phase 1.8c gdb script: set breakpoints after library loads

set env LD_LIBRARY_PATH=build/android_stubs
set pagination off
set stop-on-solib-events 1
handle SIGABRT stop print

# Start the program
run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so

# After the library loads, stop-on-solib-events will stop us
# Find the libroblox base address
info proc mappings

# The library will be loaded at some base. Find it and set breakpoints.
# We'll use the file offsets from objdump + the actual load base.
# This script needs to be run interactively or with a different approach.

# Let's try a different approach: set pending breakpoints
set breakpoint pending on
break *0x1ae98ce
break *0x1aebac5
break *0x1aebd34
break *0x1aebd58
break *0x1aebdfa
break *0x1aebeac
break *0x1b0f0b8
break *0x1aeba26

# Continue - gdb will resolve them when the library loads
continue
bt 6
info registers rax rbx rcx rdi rsi r12 r13 r14 r15
continue
bt 6
info registers rax rbx rcx rdi rsi r12 r13 r14 r15