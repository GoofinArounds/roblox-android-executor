shell echo "=== 1_8p HEAD $(git rev-parse HEAD) LAUNCHER $(sha256sum build/src/rbx_launcher | cut -d' ' -f1)"

set pagination off
set confirm off
set width 0
set debuginfod enabled off
set breakpoint pending on
set env LD_LIBRARY_PATH=build/android_stubs
handle SIGSEGV stop print nopass
handle SIGABRT stop print nopass

# Catch the load of the published library, then compute $b from the exported
# anchor (file vaddr 0x1b121f0). $b is printed BEFORE continue.
catch load libroblox.unpacked
run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so

set $b = (unsigned long)&Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent - 0x1b121f0
printf "=== 1_8p BASE = 0x%lx\n", $b

# Resolve stub/glibc load bases from the loader (do not assume ASLR layout).
# The prompt's suggested `fflush - 0xd7527` uses the crash offset; the symbol
# is at glibc vaddr 0xd7480, so the true base is cross-checked from
# info sharedlibrary and from `fflush - 0xd7480`.
python
import gdb

out = gdb.execute("info sharedlibrary", to_string=True)
stub = glibc = None
for line in out.splitlines():
    t = line.rstrip()
    if t.endswith("build/android_stubs/libc.so"):
        stub = int(t.split()[0], 16)
    elif t.endswith("/usr/lib64/libc.so.6"):
        glibc = int(t.split()[0], 16)
print("=== 1_8p SOLIB stub_base=0x%x glibc_base=0x%x" % (stub, glibc))
gdb.execute("set $stub_base = 0x%x" % stub)
gdb.execute("set $glibc_base = 0x%x" % glibc)

hits = {"n": 0}

class FflushBP(gdb.Breakpoint):
    def __init__(self, addr, tag):
        super().__init__("*0x%x" % addr, gdb.BP_BREAKPOINT, internal=True)
        self.tag = tag

    def stop(self):
        if hits["n"] >= 10:
            return False
        hits["n"] += 1
        rdi = int(gdb.parse_and_eval("$rdi")) & 0xffffffffffffffff
        bt0 = int(gdb.parse_and_eval("*(unsigned long*)$rsp")) & 0xffffffffffffffff
        print("=== 1_8p FFLUSH-ENTRY #%d rdi=0x%lx bt0=0x%lx tag=%s"
              % (hits["n"], rdi, bt0, self.tag))
        if hits["n"] <= 3:
            gdb.execute("bt 5")
            try:
                gdb.execute("x/s 0x%x" % rdi)
            except gdb.error:
                pass
            gdb.execute("x/4gx 0x%x" % rdi)
        return False

FflushBP(stub + 0xd4f0, "stub")
FflushBP(glibc + 0xd7480, "glibc")
end

continue

printf "=== 1_8p AT-STOP ===\n"
printf "=== 1_8p RIP = 0x%lx RIP-BASE = 0x%lx RIP-GLIBC = 0x%lx\n", $rip, $rip - $b, $rip - $glibc_base
printf "=== 1_8p rdi=0x%lx rsi=0x%lx rax=0x%lx rbx=0x%lx r12=0x%lx r13=0x%lx r14=0x%lx r15=0x%lx\n", $rdi, $rsi, $rax, $rbx, $r12, $r13, $r14, $r15
printf "=== 1_8p stub_base=0x%lx glibc_base=0x%lx\n", $stub_base, $glibc_base
printf "=== 1_8p x/12i rip-24 ===\n"
x/12i $rip - 24
printf "=== 1_8p REGS ===\n"
info registers
printf "=== 1_8p BT ===\n"
bt 15
