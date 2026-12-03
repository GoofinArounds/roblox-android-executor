#!/usr/bin/env gdb -batch

# Phase 1.8c gdb script: catch library load, set breakpoints, run to abort

set env LD_LIBRARY_PATH=build/android_stubs
set pagination off
handle SIGABRT stop print

# Catch when libroblox loads
catch load libroblox.unpacked.so
commands
  silent
  # Library loaded, find its base and set breakpoints
  info proc mappings
  python
import gdb
out = gdb.execute("info proc mappings", to_string=True)
for line in out.split('\n'):
    if 'libroblox.unpacked.so' in line and 'r-xp' in line:
        parts = line.split()
        start = int(parts[0], 16)
        print(f"FOUND: libroblox base = {start:#x}")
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

handle SIGABRT stop print

# Run to completion (abort) - breakpoints will be hit automatically
run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so

# When abort happens, capture state
bt 6
info registers rax rbx rcx rdi rsi r12 r13 r14 r15