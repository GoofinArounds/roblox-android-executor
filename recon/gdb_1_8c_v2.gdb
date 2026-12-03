# Phase 1.8c gdb script: wait for dlopen, then set breakpoints

set env LD_LIBRARY_PATH=build/android_stubs
set pagination off
handle SIGABRT stop print

# Break at dlopen return to find the loaded library
break *0x55555555543c
commands
  silent
  info proc mappings
  python
import gdb
import re

# Find the libroblox mapping
mappings = gdb.execute("info proc mappings", to_string=True)
for line in mappings.split('\n'):
    if 'libroblox.unpacked.so' in line and 'r-xp' in line:
        parts = line.split()
        start = int(parts[0], 16)
        print(f"libroblox base: {start:#x}")
        # Set breakpoints at actual virtual addresses
        breakpoints = [
            (0x1ae98ce, "1ae98ce - allocator init entry"),
            (0x1aebac5, "1aebac5 - main alloc wrapper"),
            (0x1aebd34, "1aebd34 - quota check"),
            (0x1aebd58, "1aebd58 - quota failure (Branch B)"),
            (0x1aebdfa, "1aebdfa - slab refill (Branch C)"),
            (0x1aebeac, "1aebeac - small slab allocator"),
            (0x1b0f0b8, "1b0f0b8 - disabled size class (Branch D)"),
            (0x1aeba26, "1aeba26 - final failure log"),
        ]
        for off, desc in breakpoints:
            addr = start + off
            gdb.execute(f"break *{addr:#x}")
            print(f"Set breakpoint at {addr:#x} ({desc})")
        break
  end
  continue
end

# Now run
run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so