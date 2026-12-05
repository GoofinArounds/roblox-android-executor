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

printf "=== 1_9 R4 JNI_OnLoad reached\n"
set $b = (unsigned long)&Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent - 0x1b121f0
printf "=== 1_9 R4 BASE = 0x%lx\n", $b

python
import gdb

out = gdb.execute("info sharedlibrary", to_string=True)
bases = {}
for line in out.splitlines():
    t = line.rstrip()
    if t.endswith("build/android_stubs/libc.so"):
        bases["stub"] = int(t.split()[0], 16)
    elif "libc.so.6" in t:
        bases["glibc"] = int(t.split()[0], 16)
print("=== 1_9 R4 SOLIB stub_base=0x%x glibc_base=0x%x"
      % (bases.get("stub", 0), bases.get("glibc", 0)))
gdb.execute("set $stub_base = 0x%x" % bases.get("stub", 0))
gdb.execute("set $glibc_base = 0x%x" % bases.get("glibc", 0))

calls = {}
findclass_unique = []
getmethodid_unique = []
getfieldid_unique = []
field_reads = []
newstrings = []
utfchars = []
next_wall = ["unknown"]
stop_class = ["unknown"]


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


class R4(gdb.Breakpoint):
    def __init__(self, spec, name):
        super().__init__(spec, gdb.BP_BREAKPOINT, internal=True)
        self.name = name
        self.n = 0

    def stop(self):
        self.n += 1
        calls[self.name] = calls.get(self.name, 0) + 1
        if self.n <= 30:
            if self.name == "FindClass":
                s = cstr("(char*)$rsi")
                print("=== 1_9 R4-FindClass #%d name=%r" % (self.n, s))
                if s not in findclass_unique:
                    findclass_unique.append(s)
            elif self.name in ("GetMethodID", "GetStaticMethodID"):
                clazz = u64("$rsi")
                nm = cstr("(char*)$rdx")
                sig = cstr("(char*)$rcx")
                print("=== 1_9 R4-%s #%d clazz=0x%lx name=%r sig=%r"
                      % (self.name, self.n, clazz, nm, sig))
                tup = [hex(clazz), nm, sig]
                if tup not in getmethodid_unique:
                    getmethodid_unique.append(tup)
            elif self.name in ("GetFieldID", "GetStaticFieldID"):
                clazz = u64("$rsi")
                nm = cstr("(char*)$rdx")
                sig = cstr("(char*)$rcx")
                print("=== 1_9 R4-%s #%d clazz=0x%lx name=%r sig=%r"
                      % (self.name, self.n, clazz, nm, sig))
                tup = [hex(clazz), nm, sig]
                if tup not in getfieldid_unique:
                    getfieldid_unique.append(tup)
            elif self.name.startswith("Get") and self.name.endswith("Field"):
                obj = u64("$rsi")
                fid = u64("$rdx")
                print("=== 1_9 R4-%s #%d obj=0x%lx fid=0x%lx"
                      % (self.name, self.n, obj, fid))
                field_reads.append((self.name, obj, fid))
            elif self.name == "NewStringUTF":
                s = cstr("(char*)$rsi")
                print("=== 1_9 R4-NewStringUTF #%d str=%r" % (self.n, s))
                if s not in newstrings:
                    newstrings.append(s)
            elif self.name == "GetStringUTFChars":
                tok = u64("$rsi")
                print("=== 1_9 R4-GetStringUTFChars #%d jstr=0x%lx" % (self.n, tok))
                utfchars.append(tok)
            elif self.name.startswith("Call"):
                obj = u64("$rsi")
                mid = u64("$rdx")
                print("=== 1_9 R4-%s #%d obj=0x%lx mid=0x%lx"
                      % (self.name, self.n, obj, mid))
        if self.n == 30:
            print("=== 1_9 R4-%s CAP-30" % self.name)
        return False


import subprocess


def shim_addr(sym):
    # Parse nm -C and take the hot (non-.cold / non-clone) definition. gdb's
    # C++ expression parser can otherwise resolve to a [clone .cold] symbol.
    out = subprocess.check_output(["nm", "-C", "build/src/rbx_launcher"], text=True)
    for line in out.splitlines():
        if sym in line and "[clone" not in line:
            return int(line.split()[0], 16)
    raise RuntimeError("symbol not found: %s" % sym)


specs = [
    ("ls::(anonymous namespace)::host_native_FindClass", "FindClass"),
    ("ls::(anonymous namespace)::host_native_GetMethodID", "GetMethodID"),
    ("ls::(anonymous namespace)::host_native_GetStaticMethodID", "GetStaticMethodID"),
    ("ls::(anonymous namespace)::host_native_GetFieldID", "GetFieldID"),
    ("ls::(anonymous namespace)::host_native_GetStaticFieldID", "GetStaticFieldID"),
    ("ls::(anonymous namespace)::host_native_GetObjectField", "GetObjectField"),
    ("ls::(anonymous namespace)::host_native_GetBooleanField", "GetBooleanField"),
    ("ls::(anonymous namespace)::host_native_GetIntField", "GetIntField"),
    ("ls::(anonymous namespace)::host_native_GetLongField", "GetLongField"),
    ("ls::(anonymous namespace)::host_native_CallObject", "CallObject"),
    ("ls::(anonymous namespace)::host_native_CallBoolean", "CallBoolean"),
    ("ls::(anonymous namespace)::host_native_CallInt", "CallInt"),
    ("ls::(anonymous namespace)::host_native_CallLong", "CallLong"),
    ("ls::(anonymous namespace)::host_native_CallVoid", "CallVoid"),
    ("ls::(anonymous namespace)::host_native_NewStringUTF", "NewStringUTF"),
    ("ls::(anonymous namespace)::host_native_GetStringUTFChars", "GetStringUTFChars"),
]
for sym, name in specs:
    spec = "*0x%x" % shim_addr(sym)
    print("=== 1_9 R4-BP %-18s %s" % (name, spec))
    R4(spec, name)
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

print("=== 1_9 R4 STOP ===")
if alive:
    print("=== 1_9 R4-RIP = 0x%x RIP-BASE = 0x%x" % (rip, ripb))
    try:
        print(gdb.execute("x/10i $rip - 24", to_string=True).rstrip())
    except Exception:
        pass
    try:
        print(gdb.execute("bt 16", to_string=True).rstrip())
    except Exception:
        pass
else:
    print("=== 1_9 R4-RIP = <no registers: process exited>")

if signo == 5 and ripb == 0x6a53eb5:
    stop_class[0] = "HardAssert"
    next_wall[0] = "class-provider"
elif signo == 11:
    stop_class[0] = "SIGSEGV"
    next_wall[0] = "jni-string"
elif signo == 0:
    stop_class[0] = "exited"
    # Normal exit means the observed path needs no further JNI capability;
    # the next obstacle is a Java-side app driver, not a JNI call.
    next_wall[0] = "other"
else:
    stop_class[0] = "signal-%d" % signo
    next_wall[0] = "other"

try:
    _head = open(".head_1_9", "r").read().strip()
except Exception:
    _head = "<unavailable>"

print("=== 1_9 SUMMARY ===")
print("ROUND: 4")
print("HEAD: %s" % _head)
print("STOP-SIGNAL: %d" % signo)
print("STOP-RIP-BASE: 0x%x" % ripb)
print("STOP-CLASS: %s" % stop_class[0])
print("FINDCLASS-UNIQUE: %r" % findclass_unique)
print("GETMETHODID-UNIQUE: %r" % getmethodid_unique)
print("GETFIELDID-UNIQUE: %r" % getfieldid_unique)
print("CALL-COUNT: %r" % calls)
print("NEWSTRING-UNIQUE: %r" % newstrings)
print("STRING-UTFCHARS-TOKENS: %r" % utfchars)
print("SYSTEM-PROPERTY-UNIQUE: []")
print("ASSET-OPEN-UNIQUE: []")
print("NEXT-WALL-CLASS: %s" % next_wall[0])
print("NEXT-WALL-EVIDENCE: stop=%d rip-base=0x%x fields=%d newstrings=%d utfchars=%d"
      % (signo, ripb, len(field_reads), len(newstrings), len(utfchars)))
end
