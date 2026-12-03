# Phase 1.8c gdb script: break AFTER dlopen returns, then set breakpoints in libroblox

set env LD_LIBRARY_PATH=build/android_stubs
set pagination off
handle SIGABRT stop print

# Break AFTER dlopen call in main (at 0x243c in the binary)
# The binary base is 0x555555554000 (typical), so dlopen call is at 0x555555556437
# Break at 0x55555555643c (after the call, result in RAX)
break *0x55555555643c
commands
  silent
  # RAX has the dlopen handle. The library is loaded.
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

# Now run
run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so

# After breakpoints hit, we'll continue
bt 6
info registers rax rbx rcx rdi rsi r12 r13 r14 r15
continue
bt 6
info registers rax rbx rcx rdi rsi r12 r13 r14 r15