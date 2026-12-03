# Phase 1.8c gdb script: use pending breakpoints properly

set env LD_LIBRARY_PATH=build/android_stubs
set pagination off
handle SIGABRT stop print

# Enable pending breakpoints BEFORE setting them
set breakpoint pending on

# Set breakpoints as pending (by file offset) - they'll resolve when libroblox loads
break *0x1ae98ce
break *0x1aebac5
break *0x1aebd34
break *0x1aebd58
break *0x1aebdfa
break *0x1aebeac
break *0x1b0f0b8
break *0x1aeba26

run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so