shell echo "=== 1_8q HEAD $(git rev-parse HEAD) LAUNCHER $(sha256sum build/src/rbx_launcher | cut -d' ' -f1)"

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
printf "=== 1_8q BASE = 0x%lx\n", $b

python
import gdb
import subprocess

out = gdb.execute("info sharedlibrary", to_string=True)
stub = glibc = stub_end = None
for line in out.splitlines():
    t = line.rstrip()
    if t.endswith("build/android_stubs/libc.so"):
        parts = t.split()
        stub = int(parts[0], 16)
        try:
            stub_end = int(parts[1], 16)
        except Exception:
            stub_end = stub + 0x40000
    elif t.endswith("/usr/lib64/libc.so.6"):
        glibc = int(t.split()[0], 16)
print("=== 1_8q SOLIB stub_base=0x%x glibc_base=0x%x" % (stub, glibc))
gdb.execute("set $stub_base = 0x%x" % stub)
gdb.execute("set $stub_end = 0x%x" % (stub_end or (stub + 0x40000)))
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
glibc_syms = symtab("/lib64/libc.so.6", dynamic=True)
gdb.execute("set $sF = 0x%x" % (stub + stub_syms["__sF"]))
print("=== 1_8q __sF = 0x%x (stub + 0x%x)" % (stub + stub_syms["__sF"], stub_syms["__sF"]))

hits = {}

class EntryBP(gdb.Breakpoint):
    def __init__(self, addr, name, reg, cap, host=False):
        super().__init__("*0x%x" % addr, gdb.BP_BREAKPOINT, internal=True)
        self.name = name
        self.reg = reg
        self.cap = cap
        self.host = host
        self.n = 0

    def stop(self):
        if self.n >= self.cap:
            return False
        self.n += 1
        val = int(gdb.parse_and_eval("$" + self.reg)) & 0xffffffffffffffff
        sF = int(gdb.parse_and_eval("$sF"))
        if sF <= val < sF + 0x1c8:
            kind = "bionic=__sF+0x%x" % (val - sF)
        else:
            kind = "host/other"
        print("=== 1_8q FN-ENTRY %-22s #%d %s=0x%lx %s"
              % (self.name, self.n, self.reg, val, kind))
        if self.host and self.n <= 3:
            try:
                print("=== 1_8q   " + gdb.execute("info symbol 0x%x" % val, to_string=True).strip())
            except gdb.error:
                pass
        return False

# name, FILE*/argument register, hit cap
stub_targets = [
    ("translate_bionic_file", "rdi", 8),
    ("fwrite", "rcx", 3),
    ("fflush", "rdi", 3),
    ("fputs", "rsi", 2),
    ("fputc", "rsi", 2),
    ("fprintf", "rdi", 2),
    ("fopen", "rdi", 2),
    ("fscanf", "rdi", 2),
    ("clearerr", "rdi", 2),
    ("setvbuf", "rdi", 2),
    ("pthread_create", "rdi", 2),
    ("pthread_once", "rdi", 2),
    ("open", "rdi", 2),
    ("fcntl", "rdi", 2),
    ("ioctl", "rdi", 2),
    ("syscall", "rdi", 2),
    ("readlink", "rdi", 2),
    ("pthread_attr_setschedparam", "rdi", 2),
    ("__strlen_chk", "rdi", 2),
    ("__strchr_chk", "rdi", 2),
    ("__strncpy_chk2", "rdi", 2),
    ("__gnu_strerror_r", "rdi", 2),
]
for name, reg, cap in stub_targets:
    off = stub_syms.get(name)
    if off is None:
        print("=== 1_8q BP-MISSING %s" % name)
        continue
    print("=== 1_8q BP-SYM %-24s stub+0x%-6x = 0x%x" % (name, off, stub + off))
    EntryBP(stub + off, name, reg, cap)

# Host glibc entry points: show that bionic FILE* values were translated to
# real _IO_FILE* objects before the host implementation is called.
for name, reg, cap in [("fwrite", "rcx", 3), ("fflush", "rdi", 3)]:
    off = glibc_syms[name]
    print("=== 1_8q BP-SYM glibc_%-18s glibc+0x%-6x = 0x%x" % (name, off, glibc + off))
    EntryBP(glibc + off, "glibc_" + name, reg, cap, host=True)
end

continue

printf "=== 1_8q AT-STOP ===\n"
printf "=== 1_8q RIP = 0x%lx RIP-BASE = 0x%lx RIP-GLIBC = 0x%lx\n", $rip, $rip - $b, $rip - $glibc_base
printf "=== 1_8q rdi=0x%lx rsi=0x%lx rdx=0x%lx rcx=0x%lx rbx=0x%lx r12=0x%lx\n", $rdi, $rsi, $rdx, $rcx, $rbx, $r12
printf "=== 1_8q stub_base=0x%lx glibc_base=0x%lx\n", $stub_base, $glibc_base
printf "=== 1_8q x/8i rip-24 ===\n"
x/8i $rip - 24
printf "=== 1_8q REGS ===\n"
info registers
printf "=== 1_8q BT ===\n"
bt 12

python
import gdb

rip = int(gdb.parse_and_eval("$rip")) & 0xffffffffffffffff
b = int(gdb.parse_and_eval("$b")) & 0xffffffffffffffff
stub = int(gdb.parse_and_eval("$stub_base")) & 0xffffffffffffffff
stub_end = int(gdb.parse_and_eval("$stub_end")) & 0xffffffffffffffff

signo = 0
try:
    signo = int(gdb.parse_and_eval("$_siginfo.si_signo"))
except Exception:
    try:
        if int(gdb.parse_and_eval("*(unsigned char*)($rip - 1)")) == 0xcc:
            signo = 5
    except Exception:
        pass

try:
    sym = gdb.execute("info symbol 0x%x" % rip, to_string=True).strip()
except gdb.error:
    sym = "<unknown>"

stdio = ("fwrite", "fflush", "fputs", "fputc", "fread", "fgets",
         "fclose", "fprintf", "fscanf", "feof", "ferror", "clearerr",
         "vfprintf")

cls = "OTHER"
reason = "unclassified stop"
if signo == 5:
    cls = "OTHER"
    reason = "SIGTRAP (deliberate int3 / HardAssert), not a libc ABI fault"
elif signo == 6:
    cls = "OTHER"
    reason = "SIGABRT outside the known libc ABI classes"
elif signo == 11:
    if any(n in sym for n in stdio):
        cls = "5"
        reason = "SIGSEGV in glibc stdio: bionic FILE*/struct-layout class"
    elif stub <= rip < stub_end:
        cls = "2"
        reason = "SIGSEGV inside the bionic stub: self-resolution/forwarding class"
    else:
        cls = "OTHER"
        reason = "SIGSEGV outside the known libc/fd classes"
else:
    reason = "signal %d at %s" % (signo, sym)

print("=== 1_8q STOP-SIGNAL = %d" % signo)
print("=== 1_8q STOP-SYMBOL = %s" % sym)
print("=== 1_8q NEXT-WALL = %s" % cls)
print("=== 1_8q CLASS-REASON = %s" % reason)
end
