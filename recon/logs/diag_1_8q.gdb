set pagination off
set confirm off
set width 0
set debuginfod enabled off
set breakpoint pending on
set env LD_LIBRARY_PATH=build/android_stubs
handle SIGSEGV stop print nopass
handle SIGABRT stop print nopass
handle SIGTRAP stop print nopass

catch load libroblox.unpacked
run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so

python
import gdb
out = gdb.execute("info sharedlibrary", to_string=True)
stub = None
for line in out.splitlines():
    t = line.rstrip()
    if t.endswith("build/android_stubs/libc.so"):
        stub = int(t.split()[0], 16)
print("=== 1_8q DIAG stub_base=0x%x" % stub)
gdb.execute("set $stub_base = 0x%x" % stub)

targets = [
    ("syscall", 0x17430, ["rdi","rsi","rdx","rcx","r8","r9"]),
    ("syslog", 0x23b20, ["rdi","rsi"]),
    ("mremap", 0x20a50, ["rdi","rsi","rdx","rcx"]),
    ("setjmp", 0x127f0, ["rdi"]),
    ("longjmp", 0x12a30, ["rdi","rsi"]),
    ("pthread_attr_setschedparam", 0x17e90, ["rdi","rsi","rdx"]),
    ("pthread_mutex_lock", 0xd160, ["rdi"]),
    ("pthread_cond_wait", 0xdb00, ["rdi","rsi"]),
    ("pthread_cond_timedwait", 0xe000, ["rdi","rsi","rdx"]),
    ("stat", 0x11ef0, ["rdi","rsi"]),
    ("lstat", 0x12130, ["rdi","rsi"]),
    ("fstat", 0x12370, ["rdi","rsi"]),
    ("opendir", 0x22ff0, ["rdi"]),
    ("readdir", 0x23220, ["rdi"]),
    ("closedir", 0x23450, ["rdi"]),
    ("sigaction", 0x25570, ["rdi","rsi","rdx"]),
    ("sigemptyset", 0x25a20, ["rdi"]),
    ("sigfillset", 0x25c50, ["rdi"]),
    ("select", 0x254b0, ["rdi","rsi","rdx","rcx"]),
    ("pthread_sigmask", 0xf640, ["rdi","rsi","rdx"]),
]
seen = {}

class BP(gdb.Breakpoint):
    def __init__(self, addr, name, regs):
        super().__init__("*0x%x" % addr, gdb.BP_BREAKPOINT, internal=True)
        self.name = name
        self.regs = regs
        self.n = 0
    def stop(self):
        if self.n >= 1:
            return False
        self.n += 1
        seen[self.name] = True
        vals = " ".join("%s=0x%x" % (r, int(gdb.parse_and_eval("$"+r)) & 0xffffffffffffffff) for r in self.regs)
        print("=== 1_8q DIAG HIT %-28s %s" % (self.name, vals))
        return False

for name, off, regs in targets:
    BP(stub + off, name, regs)

gdb.execute("set $diag_seen = 1")
end

continue
