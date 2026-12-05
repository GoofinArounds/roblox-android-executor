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
run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so --drive-app

set $b = (unsigned long)&Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent - 0x1b121f0
printf "=== 1_10 R4 BASE = 0x%lx\n", $b

python
import gdb
import subprocess

counts = {}
last = []
hits = []
armed = [False]


def nm_sym(path, name):
    try:
        out = subprocess.check_output(["nm", "-C", path], text=True)
    except Exception:
        return None
    for line in out.splitlines():
        p = line.split()
        if len(p) >= 3 and name in line and "[clone" not in line:
            return int(p[0], 16)
    return None


def nm_dyn(path, name):
    try:
        out = subprocess.check_output(["nm", "-D", path], text=True)
    except Exception:
        return None
    for line in out.splitlines():
        p = line.split()
        if len(p) >= 3 and p[2].split("@")[0] == name:
            return int(p[0], 16)
    return None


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
        if self.name == "CallObject":
            last.append("CallObject(obj=0x%x mid=0x%x)" % (u64("$rsi"), u64("$rdx")))
        elif self.name == "CallVoid":
            last.append("CallVoid(obj=0x%x mid=0x%x)" % (u64("$rsi"), u64("$rdx")))
        elif self.name == "ExceptionCheck":
            last.append("ExceptionCheck")
        elif self.name == "GetMethodID":
            last.append("GetMethodID(mid=0x%x)" % u64("$rdx"))
        elif self.name == "FindClass":
            last.append("FindClass")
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
        hits.append(self.name)
        print("=== 1_10 R4-HIT %s" % self.name)
        return False


class Arm(gdb.Breakpoint):
    def stop(self):
        if armed[0]:
            return False
        armed[0] = True
        print("=== 1_10 R4-ARMED at V2StartAppWithParams")
        return False


for name, sym in [
    ("FindClass", "host_native_FindClass"),
    ("GetMethodID", "host_native_GetMethodID"),
    ("GetStaticMethodID", "host_native_GetStaticMethodID"),
    ("GetFieldID", "host_native_GetFieldID"),
    ("CallObject", "host_native_CallObject"),
    ("CallVoid", "host_native_CallVoid"),
    ("NewStringUTF", "host_native_NewStringUTF"),
    ("GetStringUTFChars", "host_native_GetStringUTFChars"),
    ("ExceptionCheck", "host_native_ExceptionCheck"),
]:
    a = nm_sym("build/src/rbx_launcher", sym)
    if a is not None:
        Shim("*0x%x" % a, name)

out = gdb.execute("info sharedlibrary", to_string=True)
bases = {}
for line in out.splitlines():
    t = line.rstrip()
    for key, suffix in [
        ("egl", "build/android_stubs/libEGL.so"),
        ("media", "build/android_stubs/libmediandk.so"),
        ("libc", "build/android_stubs/libc.so"),
        ("android", "build/android_stubs/libandroid.so"),
    ]:
        if t.endswith(suffix):
            bases[key] = int(t.split()[0], 16)

for key, path, names in [
    ("egl", "build/android_stubs/libEGL.so",
     ["eglCreateContext", "eglMakeCurrent", "eglCreateWindowSurface", "eglSwapBuffers"]),
    ("media", "build/android_stubs/libmediandk.so",
     ["AMediaCodec_createDecoderByType", "AMediaCodec_configure", "AMediaCodec_start"]),
    ("libc", "build/android_stubs/libc.so",
     ["setjmp", "longjmp", "_setjmp", "_longjmp"]),
    ("android", "build/android_stubs/libandroid.so",
     ["ANativeWindow_fromSurface", "ANativeWindow_acquire", "ANativeWindow_getWidth",
      "ANativeWindow_getHeight"]),
]:
    base = bases.get(key)
    if base is None:
        continue
    for n in names:
        off = nm_dyn(path, n)
        if off is not None:
            Hard("*0x%x" % (base + off), n)

v2start = int(gdb.parse_and_eval(
    "(unsigned long)&Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2StartAppWithParams"))
Arm("*0x%x" % v2start)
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
    fault = int(gdb.parse_and_eval("$_siginfo._sifields._sigfault.si_addr")) & 0xffffffffffffffff
    faulthex = "0x%x" % fault
except Exception:
    faulthex = "<none>"
try:
    rip = int(gdb.parse_and_eval("$rip")) & 0xffffffffffffffff
    b = int(gdb.parse_and_eval("$b")) & 0xffffffffffffffff
    riphex = "0x%x" % rip
    relic = "0x%x" % (rip - b)
except Exception:
    riphex = "<none>"
    relic = "<none>"

print("=== 1_10 R4 STOP ===")
print("=== 1_10 R4 STOP-SIGNAL = %d" % signo)
print("=== 1_10 R4 FAULT-ADDR = %s" % faulthex)
print("=== 1_10 R4 RIP = %s RIP-BASE = %s" % (riphex, relic))
try:
    rsp = int(gdb.parse_and_eval("$rsp")) & 0xffffffffffffffff
    rbp = int(gdb.parse_and_eval("$rbp")) & 0xffffffffffffffff
    print("=== 1_10 R4 RSP = 0x%x RBP = 0x%x" % (rsp, rbp))
    if faulthex != "<none>":
        print("=== 1_10 R4 FAULT-MINUS-RSP = %d" % (fault - rsp))
except Exception:
    pass
print("=== 1_10 R4 HARDSTOP-HITS = %r" % hits)
print("=== 1_10 R4 JNI-COUNT = %r" % counts)
print("=== 1_10 R4 LAST-JNI = %r" % last)
print("=== 1_10 R4 THREADS ===")
print(gdb.execute("info threads", to_string=True).rstrip())
print("=== 1_10 R4 ALL-BT ===")
print(gdb.execute("thread apply all bt 6", to_string=True).rstrip())
end
