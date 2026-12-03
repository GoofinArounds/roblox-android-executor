#!/usr/bin/env gdb -batch

# Phase 1.8c gdb script: wait for library load, then set breakpoints at runtime addresses

set env LD_LIBRARY_PATH=build/android_stubs
set pagination off
set stop-on-solib-events 1
handle SIGABRT stop print

# Breakpoint at dlopen in our launcher to catch when libroblox loads
# The dlopen call is at main+0x1bc = offset 0x243c in main
# main is at 0x2280 in the binary, so dlopen call is at 0x555555554000 + 0x243c = 0x55555555643c
# Break AFTER the dlopen call (at 0x243c) so RAX has the handle
break *0x55555555643c
commands
  silent
  # After dlopen returns, libroblox is loaded. Find its base.
  info proc mappings
  python
import gdb, re
# Find libroblox.unpacked.so mapping
out = gdb.execute("info proc mappings", to_string=True)
for line in out.split('\n'):
    if 'libroblox.unpacked.so' in line and 'r-xp' in line:
        parts = line.split()
        start = int(parts[0], 16)
        print(f"FOUND: libroblox base = {start:#x}")
        # Set breakpoints at actual virtual addresses
        bp_offsets = [
            (0x1ae98ce, "1ae98ce - allocator init entry"),
            (0x1aebac5, "1aebac5 - main alloc wrapper"),
            (0x1aebd34, "1aebd34 - quota check"),
            (0x1aebd58, "1aebd58 - quota failure (Branch B)"),
            (0x1aebdfa, "1aebdfa - slab refill (Branch C)"),
            (0x1aebeac, "1aebeac - small slab allocator"),
            (0x1b0f0b8, "1b0f0b8 - disabled size class (Branch D)"),
            (0x1aeba26, "1aeba26 - final failure log"),
        ]
        for off, name in bp_offsets:
            addr = start + off
            gdb.execute(f"break *{addr:#x}")
            print(f"  Set breakpoint at {addr:#x} ({name})")
        break
  end
  continue
end

# Now run the program - we need to continue past initial shared library events
run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so

# The run command will stop at the dlopen breakpoint (or earlier at solib events)
# If we hit solib events first, we need to continue
# But the run command will stop at the first breakpoint, which might be solib events
# Let's try a different approach - just run and handle the events

# After breakpoints hit, capture state
bt 6
info registers rax rbx rcx rdi rsi r12 r13 r14 r15
continue
bt 6
info registers rax rbx rcx rdi rsi r12 r13 r14 r15