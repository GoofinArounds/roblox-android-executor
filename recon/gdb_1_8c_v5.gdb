# Phase 1.8c gdb script: breakpoint at dlopen return, then find base and set real breakpoints

set env LD_LIBRARY_PATH=build/android_stubs
set pagination off
handle SIGABRT stop print

# Break at the dlopen call in our launcher
# From objdump of rbx_launcher: dlopen call is at main+0x1bc = 0x55555555543c
break *0x55555555543c
commands
  silent
  # After dlopen returns, RAX has the handle (or 0)
  # The libroblox base is in the mappings
  info proc mappings
  python
import gdb, re
# Find libroblox mapping
out = gdb.execute("info proc mappings", to_string=True)
for line in out.split('\n'):
    if 'libroblox.unpacked.so' in line and 'r-xp' in line:
        parts = line.split()
        start = int(parts[0], 16)
        print(f"FOUND: libroblox base = {start:#x}")
        # Set breakpoints
        bp_offsets = [
            (0x1ae98ce, "1ae98ce"),
            (0x1aebac5, "1aebac5"),
            (0x1aebd34, "1aebd34"),
            (0x1aebd58, "1aebd58"),
            (0x1aebdfa, "1aebdfa"),
            (0x1aebeac, "1aebeac"),
            (0x1b0f0b8, "1b0f0b8"),
            (0x1aeba26, "1aeba26"),
        ]
        for off, name in bp_offsets:
            addr = start + off
            gdb.execute(f"break *{addr:#x}")
            print(f"  Set breakpoint at {addr:#x} ({name})")
        break
  end
  continue
end

# Break at dlopen entry point in our launcher
# dlopen call in main is at main+0x1bc
break *0x55555555543c
commands
  silent
  continue
end

run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so