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
stub = glibc = None
for line in out.splitlines():
    t = line.rstrip()
    if t.endswith("build/android_stubs/libc.so"):
        stub = int(t.split()[0], 16)
    elif t.endswith("/usr/lib64/libc.so.6"):
        glibc = int(t.split()[0], 16)
print("=== 1_8rst SOLIB stub_base=0x%x glibc_base=0x%x" % (stub, glibc))
gdb.execute("set $stub_base = 0x%x" % stub)
gdb.execute("set $glibc_base = 0x%x" % glibc)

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
hits = {}

class EntryBP(gdb.Breakpoint):
    def __init__(self, addr, name, reg, cap):
        super().__init__("*0x%x" % addr, gdb.BP_BREAKPOINT, internal=True)
        self.name = name
        self.reg = reg
        self.cap = cap
        self.n = 0

    def stop(self):
        self.n += 1
        hits[self.name] = hits.get(self.name, 0) + 1
        if self.n > self.cap:
            return False
        try:
            val = int(gdb.parse_and_eval("$" + self.reg)) & 0xffffffffffffffff
            txt = "%s=0x%lx" % (self.reg, val)
        except gdb.error:
            txt = "%s=<bad>" % self.reg
        print("=== 1_8rst RT-ENTRY %-22s #%d %s" % (self.name, self.n, txt))
        return False

# name, argument register to print, hit cap
targets = [
    ("pthread_mutex_lock", "rdi", 4),
    ("pthread_mutex_init", "rdi", 3),
    ("pthread_cond_wait", "rdi", 3),
    ("pthread_cond_init", "rdi", 3),
    ("pthread_attr_init", "rdi", 3),
    ("pthread_attr_getstack", "rdi", 3),
    ("sigaction", "rdi", 4),
    ("sigemptyset", "rdi", 4),
    ("sigfillset", "rdi", 4),
    ("pthread_sigmask", "rdi", 4),
    ("stat", "rdi", 3),
    ("fstat", "rdi", 3),
    ("lstat", "rdi", 3),
    ("opendir", "rdi", 3),
    ("readdir", "rdi", 3),
    ("closedir", "rdi", 3),
    ("select", "rdi", 3),
    ("setjmp", "rdi", 3),
    ("longjmp", "rdi", 3),
]
for name, reg, cap in targets:
    off = stub_syms.get(name)
    if off is None:
        print("=== 1_8rst RT-MISSING %s" % name)
        continue
    print("=== 1_8rst RT-BP %-22s stub+0x%-6x = 0x%x" % (name, off, stub + off))
    EntryBP(stub + off, name, reg, cap)
end

continue

printf "=== 1_8rst RT-STOP ===\n"
printf "=== 1_8rst RT-RIP = 0x%lx RIP-BASE = 0x%lx\n", $rip, $rip - $b
printf "=== 1_8rst RT-int3-byte ===\n"
x/1bx $rip - 1
printf "=== 1_8rst RT-x/8i ===\n"
x/8i $rip - 8
printf "=== 1_8rst RT-BT ===\n"
bt 12

python
import gdb

for name in sorted(hits):
    print("=== 1_8rst RT-HITS %-22s %d" % (name, hits[name]))
if not hits:
    print("=== 1_8rst RT-HITS <none> 0")

rip = int(gdb.parse_and_eval("$rip")) & 0xffffffffffffffff
b = int(gdb.parse_and_eval("$b")) & 0xffffffffffffffff
try:
    byte = int(gdb.parse_and_eval("*(unsigned char*)($rip - 1)"))
except Exception:
    byte = -1
signo = 0
try:
    signo = int(gdb.parse_and_eval("$_siginfo.si_signo"))
except Exception:
    pass
print("=== 1_8rst RT-SIGNAL = %d" % signo)
if signo == 5 and (byte & 0xff) == 0xcc and (rip - b) == 0x6a53eb5:
    print("=== 1_8rst RT-NEXT-WALL = B2-HARDASSERT")
else:
    print("=== 1_8rst RT-NEXT-WALL = OTHER")
end
