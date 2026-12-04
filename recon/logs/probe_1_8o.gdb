set pagination off
set confirm off
set width 0
set debuginfod enabled off
set breakpoint pending on
set env LD_LIBRARY_PATH=build/android_stubs
handle SIGSEGV stop print nopass
handle SIGABRT stop print nopass

# Catch the load of the published library, then compute the runtime base from
# the exported anchor (file vaddr 0x1b121f0). $b is printed BEFORE continue.
catch load libroblox.unpacked
run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so

set $b = (unsigned long)&Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent - 0x1b121f0
printf "=== 1_8o BASE = 0x%lx\n", $b

# Resolve the two DSO load bases without assuming ASLR layout, then place a
# pre-call hook on the stub's pthread_getattr_np and on glibc's.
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
print("=== 1_8o SOLIB stub_base=0x%x glibc_base=0x%x" % (stub, glibc))
gdb.execute("set $stub_base = 0x%x" % stub)
gdb.execute("set $glibc_base = 0x%x" % glibc)

hits = {"n": 0}

class PthreadGetattrBP(gdb.Breakpoint):
    def __init__(self, addr, tag):
        super().__init__("*0x%x" % addr, gdb.BP_BREAKPOINT, internal=True)
        self.tag = tag

    def stop(self):
        if hits["n"] >= 10:
            return False
        hits["n"] += 1
        rdi = int(gdb.parse_and_eval("$rdi")) & 0xffffffffffffffff
        rsi = int(gdb.parse_and_eval("$rsi")) & 0xffffffffffffffff
        pc = int(gdb.parse_and_eval("$pc")) & 0xffffffffffffffff
        ret = int(gdb.parse_and_eval("*(unsigned long*)$rsp")) & 0xffffffffffffffff
        print("=== 1_8o PTHREAD_GETATTR_NP from=0x%x thid=0x%lx attr=0x%lx ret=0x%lx tag=%s"
              % (pc, rdi, rsi, ret, self.tag))
        return False

PthreadGetattrBP(stub + 0xf7e0, "stub")
PthreadGetattrBP(glibc + 0xef190, "glibc")
end

continue

printf "=== 1_8o AT-STOP ===\n"
printf "=== 1_8o RIP = 0x%lx RIP-BASE = 0x%lx\n", $rip, $rip - $b
printf "=== 1_8o glibc-vaddr RIP-glibc_base = 0x%lx\n", $rip - $glibc_base
printf "=== 1_8o rdi=0x%lx rsi=0x%lx rax=0x%lx rbx=0x%lx\n", $rdi, $rsi, $rax, $rbx
printf "=== 1_8o r15(thid)=0x%lx rcx(thid+0x620)=0x%lx\n", $r15, $rcx
printf "=== 1_8o stub_base=0x%lx glibc_base=0x%lx\n", $stub_base, $glibc_base
printf "=== 1_8o RET-ADDR-at-rsp = 0x%lx\n", *(unsigned long*)$rsp
info symbol *(unsigned long*)($rsp)
printf "=== 1_8o RETURN-ADDR-at-rbp+8 = 0x%lx file=0x%lx\n", *(unsigned long*)($rbp+8), *(unsigned long*)($rbp+8) - $b
info symbol *(unsigned long*)($rbp+8)
printf "=== 1_8o x/12i rip-24 ===\n"
x/12i $rip - 24
printf "=== 1_8o REGS ===\n"
info registers
printf "=== 1_8o BT ===\n"
bt 20
