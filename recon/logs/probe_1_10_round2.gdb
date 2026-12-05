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
run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so --drive-app-start

set $b = (unsigned long)&Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent - 0x1b121f0
set $sym = (unsigned long)&Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeStartLuaAppDM
printf "=== 1_10 R2 BASE = 0x%lx ENTRY = 0x%lx (rel 0x%lx)\n", $b, $sym, $sym - $b

python
import gdb
import subprocess

counts = {}
last = []
hardstop_hits = []
armed = [False]


def nm_addr(sym):
    out = subprocess.check_output(["nm", "-C", "build/src/rbx_launcher"], text=True)
    for line in out.splitlines():
        parts = line.split()
        if len(parts) >= 3 and sym in line and "[clone" not in line:
            return int(parts[0], 16)
    return None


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


class Shim(gdb.Breakpoint):
    def __init__(self, spec, name):
        super().__init__(spec, gdb.BP_BREAKPOINT, internal=True)
        self.name = name

    def stop(self):
        if not armed[0]:
            return False
        counts[self.name] = counts.get(self.name, 0) + 1
        n = counts[self.name]
        if self.name == "FindClass" and n <= 8:
            last.append("FindClass(%r)" % cstr("(char*)$rsi"))
        elif self.name in ("GetMethodID", "GetStaticMethodID", "GetFieldID"):
            last.append("%s(%r,%r)" % (self.name, cstr("(char*)$rdx"), cstr("(char*)$rcx")))
        elif self.name == "CallObject":
            last.append("CallObject(obj=0x%x mid=0x%x)" % (u64("$rsi"), u64("$rdx")))
        elif self.name == "CallVoid":
            last.append("CallVoid(obj=0x%x mid=0x%x)" % (u64("$rsi"), u64("$rdx")))
        elif self.name.startswith("CallStatic"):
            last.append("%s(mid=0x%x)" % (self.name, u64("$rdx")))
        elif self.name == "NewStringUTF":
            last.append("NewStringUTF(%r)" % cstr("(char*)$rsi"))
        if len(last) > 12:
            del last[0]
        return False


class Hard(gdb.Breakpoint):
    def __init__(self, spec, name):
        super().__init__(spec, gdb.BP_BREAKPOINT, internal=True)
        self.name = name

    def stop(self):
        if not armed[0]:
            return False
        hardstop_hits.append(self.name)
        print("=== 1_10 R2-HARDSTOP %s" % self.name)
        return False


class Arm(gdb.Breakpoint):
    def stop(self):
        if armed[0]:
            return False
        armed[0] = True
        print("=== 1_10 R2-ARMED at StartLuaAppDM entry")
        return False


shims = [
    ("FindClass", "host_native_FindClass"),
    ("GetMethodID", "host_native_GetMethodID"),
    ("GetStaticMethodID", "host_native_GetStaticMethodID"),
    ("GetFieldID", "host_native_GetFieldID"),
    ("GetObjectField", "host_native_GetObjectField"),
    ("CallObject", "host_native_CallObject"),
    ("CallVoid", "host_native_CallVoid"),
    ("CallStaticObject", "host_native_CallObject"),
    ("CallStaticVoid", "host_native_CallVoid"),
    ("NewStringUTF", "host_native_NewStringUTF"),
    ("GetStringUTFChars", "host_native_GetStringUTFChars"),
]
for name, sym in shims:
    a = nm_addr(sym)
    if a is not None:
        Shim("*0x%x" % a, name)

# Hard-stop surfaces: EGL context creation, media codec, setjmp/longjmp.
hard = [
    ("build/android_stubs/libEGL.so", ["eglCreateContext", "eglMakeCurrent",
                                        "eglCreateWindowSurface", "eglCreatePbufferSurface"]),
    ("build/android_stubs/libmediandk.so", ["AMediaCodec_createDecoderByType",
                                            "AMediaCodec_configure", "AMediaCodec_start"]),
    ("build/android_stubs/libc.so", ["setjmp", "longjmp", "_setjmp", "_longjmp"]),
]
out = gdb.execute("info sharedlibrary", to_string=True)
bases = {}
for line in out.splitlines():
    t = line.rstrip()
    for so, _ in hard:
        if t.endswith(so):
            bases[so] = int(t.split()[0], 16)
for so, names in hard:
    base = bases.get(so)
    if base is None:
        print("=== 1_10 R2-SKIP %s (not loaded)" % so)
        continue
    try:
        nmout = subprocess.check_output(["nm", "-D", so], text=True)
    except Exception:
        continue
    offs = {}
    for line in nmout.splitlines():
        p = line.split()
        if len(p) >= 3:
            offs[p[2].split("@")[0]] = int(p[0], 16)
    for n in names:
        if n in offs:
            Hard("*0x%x" % (base + offs[n]), n)

Arm("*0x%x" % int(gdb.parse_and_eval("$sym")), internal=True)
end

delete 1
continue

python
import gdb

try:
    signo = int(gdb.parse_and_eval("$_siginfo.si_signo"))
except Exception:
    signo = 0
try:
    rip = int(gdb.parse_and_eval("$rip")) & 0xffffffffffffffff
    b = int(gdb.parse_and_eval("$b")) & 0xffffffffffffffff
    ripb = rip - b
    riphex = "0x%x" % rip
    relic = "0x%x" % ripb
except Exception:
    riphex = "<none>"
    relic = "<none>"

print("=== 1_10 R2 STOP ===")
print("=== 1_10 R2 STOP-SIGNAL = %d" % signo)
print("=== 1_10 R2 RIP = %s RIP-BASE = %s" % (riphex, relic))
print("=== 1_10 R2 HARDSTOP-HITS = %r" % hardstop_hits)
print("=== 1_10 R2 JNI-COUNT = %r" % counts)
print("=== 1_10 R2 LAST-JNI = %r" % last)
end
