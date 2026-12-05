shell echo "=== 1_8rst HEAD $(git rev-parse HEAD) LAUNCHER $(sha256sum build/src/rbx_launcher | cut -d' ' -f1)"

set pagination off
set confirm off
set width 0
set debuginfod enabled off
set breakpoint pending on
set env LD_LIBRARY_PATH=build/android_stubs
handle SIGSEGV stop print nopass
handle SIGABRT stop print nopass
handle SIGTRAP stop print nopass

# Catch the load of the published library, then compute $b from the exported
# anchor (file vaddr 0x1b121f0).  $b is printed BEFORE continue.
catch load libroblox.unpacked
run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so

set $b = (unsigned long)&Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent - 0x1b121f0
printf "=== 1_8rst BASE = 0x%lx\n", $b

python
import gdb
import subprocess

out = gdb.execute("info sharedlibrary", to_string=True)
bases = {}
for line in out.splitlines():
    t = line.rstrip()
    if t.endswith("build/android_stubs/libc.so"):
        bases["stub"] = int(t.split()[0], 16)
    elif t.endswith("build/android_stubs/liblog.so"):
        bases["log"] = int(t.split()[0], 16)
    elif t.endswith("/usr/lib64/libc.so.6"):
        bases["glibc"] = int(t.split()[0], 16)
print("=== 1_8rst SOLIB stub_base=0x%x glibc_base=0x%x liblog_base=0x%x"
      % (bases.get("stub", 0), bases.get("glibc", 0), bases.get("log", 0)))
gdb.execute("set $stub_base = 0x%x" % bases.get("stub", 0))
gdb.execute("set $glibc_base = 0x%x" % bases.get("glibc", 0))

def symtab(so, dynamic=False):
    args = ["nm"] + (["-D"] if dynamic else []) + [so]
    raw = subprocess.check_output(args, text=True)
    offs = {}
    for line in raw.splitlines():
        p = line.split()
        if len(p) >= 3 and p[1] in ("T", "t", "W", "w", "B", "b", "D", "d", "R", "r"):
            offs.setdefault(p[2].split("@")[0], int(p[0], 16))
    return offs

stub_syms = symtab("build/android_stubs/libc.so")
log_syms = symtab("build/android_stubs/liblog.so")

# The JNI shim lives in the (non-PIE) launcher; gdb reports its absolute
# address as 0x402e60 (info functions host_native_FindClass).
findclass_addr = int(gdb.parse_and_eval("(unsigned long)&'ls::(anonymous namespace)::host_native_FindClass'"))
print("=== 1_8rst FINDCLASS-SHIM = 0x%x" % findclass_addr)
print("=== 1_8rst FINDCLASS-DISASM ===")
print(gdb.execute("x/6i 0x%x" % findclass_addr, to_string=True).rstrip())
gdb.execute("set $fin = 0x%x" % findclass_addr)

class FindClassBP(gdb.Breakpoint):
    def __init__(self):
        super().__init__("*0x%x" % findclass_addr, gdb.BP_BREAKPOINT, internal=True)
        self.n = 0
    def stop(self):
        self.n += 1
        if self.n > 40:
            return False
        try:
            arg = gdb.execute("x/s $rsi", to_string=True).strip()
        except gdb.error:
            arg = "rsi=<bad>"
        print("=== 1_8rst FINDCLASS #%d %s" % (self.n, arg))
        return False

class LogWriteBP(gdb.Breakpoint):
    def __init__(self, addr, name, regs, cap):
        super().__init__("*0x%x" % addr, gdb.BP_BREAKPOINT, internal=True)
        self.name = name
        self.regs = regs
        self.cap = cap
        self.n = 0
    def stop(self):
        self.n += 1
        if self.n > self.cap:
            return False
        print("=== 1_8rst %s #%d" % (self.name, self.n))
        for label, reg, fmt in self.regs:
            try:
                if fmt == "s":
                    val = gdb.execute("x/s $%s" % reg, to_string=True).strip()
                else:
                    val = gdb.execute("p/x $%s" % reg, to_string=True).strip()
            except gdb.error:
                val = "%s=<bad>" % reg
            print("=== 1_8rst   %s %s" % (label, val))
        return False

FindClassBP()

if "android_set_abort_message" in stub_syms:
    off = stub_syms["android_set_abort_message"]
    print("=== 1_8rst BP-SYM android_set_abort_message stub+0x%x = 0x%x"
          % (off, bases["stub"] + off))
    LogWriteBP(bases["stub"] + off, "ABORT-MSG",
               [("msg", "rdi", "s")], 8)

for name, regs, cap in [
    ("__android_log_assert", [("cond", "rdi", "s"), ("tag", "rsi", "s"), ("fmt", "rdx", "s")], 12),
    ("__android_log_write", [("prio", "rdi", "x"), ("tag", "rsi", "s"), ("text", "rdx", "s")], 60),
    ("__android_log_print", [("prio", "rdi", "x"), ("tag", "rsi", "s"), ("fmt", "rdx", "s")], 40),
]:
    off = log_syms.get(name)
    if off is None:
        print("=== 1_8rst BP-MISSING %s" % name)
        continue
    print("=== 1_8rst BP-SYM %-22s liblog+0x%-5x = 0x%x"
          % (name, off, bases["log"] + off))
    LogWriteBP(bases["log"] + off, name,
               [("arg%d.%s" % (i + 1, lab), reg, fmt)
                for i, (lab, reg, fmt) in enumerate(regs)], cap)

# The int3 sits at file vaddr 0x6a53eb4; SIGTRAP reports RIP just past it.
gdb.execute("set $assert_int3 = $b + 0x6a53eb4")
print("=== 1_8rst ASSERT-INT3 = 0x%x (file vaddr 0x6a53eb4)" % (int(gdb.parse_and_eval("$b")) + 0x6a53eb4))
end

continue

printf "=== 1_8rst AT-STOP ===\n"
printf "=== 1_8rst RIP = 0x%lx RIP-BASE = 0x%lx RIP-GLIBC = 0x%lx\n", $rip, $rip - $b, $rip - $glibc_base
printf "=== 1_8rst rdi=0x%lx rsi=0x%lx rdx=0x%lx rcx=0x%lx rbx=0x%lx r12=0x%lx\n", $rdi, $rsi, $rdx, $rcx, $rbx, $r12
printf "=== 1_8rst stub_base=0x%lx glibc_base=0x%lx\n", $stub_base, $glibc_base
printf "=== 1_8rst int3 byte at RIP-1 ===\n"
x/1bx $rip - 1
printf "=== 1_8rst x/10i RIP-10 ===\n"
x/10i $rip - 10
printf "=== 1_8rst REGS ===\n"
info registers
printf "=== 1_8rst BT ===\n"
bt 20

python
import gdb

rip = int(gdb.parse_and_eval("$rip")) & 0xffffffffffffffff
b = int(gdb.parse_and_eval("$b")) & 0xffffffffffffffff
int3 = int(gdb.parse_and_eval("$assert_int3")) & 0xffffffffffffffff
signo = 0
try:
    signo = int(gdb.parse_and_eval("$_siginfo.si_signo"))
except Exception:
    pass
try:
    byte = int(gdb.parse_and_eval("*(unsigned char*)($rip - 1)"))
except Exception:
    byte = -1

hit_assert = (signo == 5 and byte == 0xcc and rip == int3 + 1)
print("=== 1_8rst STOP-SIGNAL = %d" % signo)
print("=== 1_8rst STOP-BYTE-RIP-1 = 0x%x" % (byte & 0xff))
if hit_assert:
    print("=== 1_8rst CLASS = B2")
    print("=== 1_8rst CLASS-REASON = JNI FindClass shim returns null (no ART/APK class loader); libroblox HardAsserts before any libc struct consumer is reached")
else:
    print("=== 1_8rst CLASS = B4")
    print("=== 1_8rst CLASS-REASON = stop is not the expected int3/assert site")
end
