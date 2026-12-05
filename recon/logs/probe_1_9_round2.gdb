set pagination off
set confirm off
set width 0
set debuginfod enabled off
set breakpoint pending on
set env LD_LIBRARY_PATH=build/android_stubs
handle SIGSEGV stop print nopass
handle SIGABRT stop print nopass
handle SIGTRAP stop print nopass

break JNI_OnLoad
run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so

printf "=== 1_9 R2 JNI_OnLoad reached\n"
set $b = (unsigned long)&Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent - 0x1b121f0
printf "=== 1_9 R2 BASE = 0x%lx\n", $b

python
import gdb

out = gdb.execute("info sharedlibrary", to_string=True)
bases = {}
for line in out.splitlines():
    t = line.rstrip()
    if t.endswith("build/android_stubs/libc.so"):
        bases["stub"] = int(t.split()[0], 16)
    elif t.endswith("/usr/lib64/libc.so.6"):
        bases["glibc"] = int(t.split()[0], 16)
print("=== 1_9 R2 SOLIB stub_base=0x%x glibc_base=0x%x"
      % (bases.get("stub", 0), bases.get("glibc", 0)))
gdb.execute("set $stub_base = 0x%x" % bases.get("stub", 0))
gdb.execute("set $glibc_base = 0x%x" % bases.get("glibc", 0))

calls = {}
findclass_unique = []
getmethodid_unique = []
getfieldid_unique = []
callobject = []
next_wall = ["unknown"]


def cstr(expr):
    try:
        return gdb.parse_and_eval(expr).string()
    except Exception:
        return "<bad>"


def u64(expr):
    try:
        return int(gdb.parse_and_eval(expr)) & 0xffffffffffffffff
    except Exception:
        return 0


class R2(gdb.Breakpoint):
    def __init__(self, spec, name):
        super().__init__(spec, gdb.BP_BREAKPOINT, internal=True)
        self.name = name
        self.n = 0

    def stop(self):
        self.n += 1
        calls[self.name] = calls.get(self.name, 0) + 1
        if self.n <= 20:
            if self.name == "FindClass":
                s = cstr("(char*)$rsi")
                print("=== 1_9 R2-FindClass #%d name=%r" % (self.n, s))
                if s not in findclass_unique:
                    findclass_unique.append(s)
            elif self.name == "GetObjectClass":
                print("=== 1_9 R2-GetObjectClass #%d obj=0x%lx" % (self.n, u64("$rsi")))
            elif self.name == "GetSuperclass":
                print("=== 1_9 R2-GetSuperclass #%d clazz=0x%lx" % (self.n, u64("$rsi")))
            elif self.name == "IsAssignableFrom":
                print("=== 1_9 R2-IsAssignableFrom #%d c1=0x%lx c2=0x%lx"
                      % (self.n, u64("$rsi"), u64("$rdx")))
            elif self.name == "IsSameObject":
                print("=== 1_9 R2-IsSameObject #%d a=0x%lx b=0x%lx"
                      % (self.n, u64("$rsi"), u64("$rdx")))
            elif self.name in ("GetMethodID", "GetStaticMethodID"):
                clazz = u64("$rsi")
                nm = cstr("(char*)$rdx")
                sig = cstr("(char*)$rcx")
                print("=== 1_9 R2-%s #%d clazz=0x%lx name=%r sig=%r"
                      % (self.name, self.n, clazz, nm, sig))
                tup = [hex(clazz), nm, sig]
                if tup not in getmethodid_unique:
                    getmethodid_unique.append(tup)
            elif self.name in ("GetFieldID", "GetStaticFieldID"):
                clazz = u64("$rsi")
                nm = cstr("(char*)$rdx")
                sig = cstr("(char*)$rcx")
                print("=== 1_9 R2-%s #%d clazz=0x%lx name=%r sig=%r"
                      % (self.name, self.n, clazz, nm, sig))
                tup = [hex(clazz), nm, sig]
                if tup not in getfieldid_unique:
                    getfieldid_unique.append(tup)
            elif self.name == "CallObjectMethod":
                print("=== 1_9 R2-CallObjectMethod #%d obj=0x%lx mid=0x%lx"
                      % (self.n, u64("$rsi"), u64("$rdx")))
                callobject.append((u64("$rsi"), u64("$rdx")))
        if self.n == 20:
            print("=== 1_9 R2-%s CAP-20" % self.name)
        return False


# Resolve the JNI shim entry points by symbol; the launcher is non-PIE but the
# addresses move every rebuild, so a literal address would be stale.
def shim_addr(sym):
    return int(gdb.parse_and_eval("(unsigned long)&'%s'" % sym)) & 0xffffffffffffffff


specs = [
    ("ls::(anonymous namespace)::host_native_FindClass", "FindClass"),
    ("ls::(anonymous namespace)::host_native_GetObjectClass", "GetObjectClass"),
    ("ls::(anonymous namespace)::host_native_GetSuperclass", "GetSuperclass"),
    ("ls::(anonymous namespace)::host_native_IsSameObject", "IsSameObject"),
    ("ls::(anonymous namespace)::host_native_IsAssignableFrom", "IsAssignableFrom"),
    ("ls::(anonymous namespace)::host_native_GetMethodID", "GetMethodID"),
    ("ls::(anonymous namespace)::host_native_GetStaticMethodID", "GetStaticMethodID"),
    ("ls::(anonymous namespace)::host_native_GetFieldID", "GetFieldID"),
    ("ls::(anonymous namespace)::host_native_GetStaticFieldID", "GetStaticFieldID"),
]
for sym, name in specs:
    spec = "*0x%x" % shim_addr(sym)
    print("=== 1_9 R2-BP %-18s %s" % (name, spec))
    R2(spec, name)
callobj_addr = (int(gdb.parse_and_eval("$b")) & 0xffffffffffffffff) + 0x1fb9728
print("=== 1_9 R2-BP CallObjectMethod    0x%x" % callobj_addr)
R2("*0x%x" % callobj_addr, "CallObjectMethod")
end

delete 1
continue

python
import gdb

b = int(gdb.parse_and_eval("$b")) & 0xffffffffffffffff
try:
    rip = int(gdb.parse_and_eval("$rip")) & 0xffffffffffffffff
    ripb = rip - b
    alive = True
except Exception:
    rip = 0
    ripb = 0
    alive = False
try:
    signo = int(gdb.parse_and_eval("$_siginfo.si_signo"))
except Exception:
    signo = 0

print("=== 1_9 R2 STOP ===")
if alive:
    print("=== 1_9 R2-RIP = 0x%x RIP-BASE = 0x%x" % (rip, ripb))
    try:
        print(gdb.execute("x/10i $rip - 24", to_string=True).rstrip())
    except Exception:
        pass
    try:
        print(gdb.execute("bt 16", to_string=True).rstrip())
    except Exception:
        pass
else:
    print("=== 1_9 R2-RIP = <no registers: process exited>")

if signo == 5 and ripb == 0x6a53eb5:
    next_wall[0] = "class-provider (same HardAssert)"
elif signo == 11:
    next_wall[0] = "jni-method (SIGSEGV after method tokens)"
elif signo == 0:
    next_wall[0] = "exited"
else:
    next_wall[0] = "other"

try:
    _head = open(".head_1_9", "r").read().strip()
except Exception:
    _head = "<unavailable>"

print("=== 1_9 SUMMARY ===")
print("ROUND: 2")
print("HEAD: %s" % _head)
print("STOP-SIGNAL: %d" % signo)
print("STOP-RIP-BASE: 0x%x" % ripb)
print("STOP-CLASS: %s" % next_wall[0])
print("FINDCLASS-UNIQUE: %r" % findclass_unique)
print("GETMETHODID-UNIQUE: %r" % getmethodid_unique)
print("GETFIELDID-UNIQUE: %r" % getfieldid_unique)
print("CALL-COUNT: %r" % calls)
print("NEWSTRING-UNIQUE: []")
print("SYSTEM-PROPERTY-UNIQUE: []")
print("ASSET-OPEN-UNIQUE: []")
print("NEXT-WALL-CLASS: %s" % next_wall[0])
print("NEXT-WALL-EVIDENCE: stop=%d rip-base=0x%x findclass=%d getmethodid=%d getfieldid=%d callobject=%d"
      % (signo, ripb, len(findclass_unique), len(getmethodid_unique),
         len(getfieldid_unique), len(callobject)))
end
