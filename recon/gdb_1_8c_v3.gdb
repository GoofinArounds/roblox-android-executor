# Phase 1.8c gdb script: set pending breakpoints by function offset

set env LD_LIBRARY_PATH=build/android_stubs
set pagination off
handle SIGABRT stop print

# Enable pending breakpoints - they'll be resolved when the library loads
set breakpoint pending on

# Break at dlopen in our launcher to catch the load
break *0x55555555543c
commands
  silent
  # After dlopen returns, libroblox is loaded
  # Find its base from the dlopen return value (in RAX)
  # But we can't easily get RAX from a breakpoint command
  # Instead, let's just continue and use the stop-on-solib-events
  continue
end

# Stop when libroblox loads
set stop-on-solib-events 1

# Set breakpoints as pending - they'll resolve when libroblox loads
break *0x1ae98ce
break *0x1aebac5
break *0x1aebd34
break *0x1aebd58
break *0x1aebdfa
break *0x1aebeac
break *0x1b0f0b8
break *0x1aeba26

run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so