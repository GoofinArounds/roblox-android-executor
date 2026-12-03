# Phase 1.8c gdb script: use stop-on-solib-events to catch libroblox load

set env LD_LIBRARY_PATH=build/android_stubs
set pagination off
handle SIGABRT stop print
set stop-on-solib-events 1

# Stop when libroblox loads
break *0x1ae98ce
break *0x1aebac5
break *0x1aebd34
break *0x1aebd58
break *0x1aebdfa
break *0x1aebeac
break *0x1b0f0b8
break *0x1aeba26

run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so