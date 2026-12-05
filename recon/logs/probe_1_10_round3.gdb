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
printf "=== 1_10 R3 BASE = 0x%lx\n", $b

python
import gdb
import subprocess

hits = []
seen = []


def nm_dyn(so, name):
    try:
        out = subprocess.check_output(["nm", "-D", so], text=True)
    except Exception:
        return None
    for line in out.splitlines():
        p = line.split()
        if len(p) >= 3 and p[2].split("@")[0] == name and p[1] in ("T", "t", "W"):
            return int(p[0], 16)
    return None


class Hard(gdb.Breakpoint):
    def __init__(self, spec, name):
        super().__init__(spec, gdb.BP_BREAKPOINT, internal=True)
        self.name = name

    def stop(self):
        hits.append(self.name)
        if len(hits) <= 20:
            print("=== 1_10 R3-HARDSTOP-HIT %s" % self.name)
        return False


class Step(gdb.Breakpoint):
    def __init__(self, spec, name):
        super().__init__(spec, gdb.BP_BREAKPOINT, internal=True)
        self.name = name

    def stop(self):
        seen.append(self.name)
        print("=== 1_10 R3-ENTER %s" % self.name)
        return False


out = gdb.execute("info sharedlibrary", to_string=True)
bases = {}
for line in out.splitlines():
    t = line.rstrip()
    if t.endswith("build/android_stubs/libEGL.so"):
        bases["libEGL.so"] = int(t.split()[0], 16)
    elif t.endswith("build/android_stubs/libmediandk.so"):
        bases["libmediandk.so"] = int(t.split()[0], 16)
    elif t.endswith("build/android_stubs/libc.so"):
        bases["libc.so"] = int(t.split()[0], 16)
    elif t.endswith("build/android_stubs/libandroid.so"):
        bases["libandroid.so"] = int(t.split()[0], 16)

targets = [
    ("libEGL.so", ["eglCreateContext", "eglMakeCurrent", "eglCreateWindowSurface",
                   "eglCreatePbufferSurface", "eglSwapBuffers"]),
    ("libmediandk.so", ["AMediaCodec_createDecoderByType", "AMediaCodec_configure",
                        "AMediaCodec_start"]),
    ("libc.so", ["setjmp", "longjmp", "_setjmp", "_longjmp"]),
    ("libandroid.so", ["ANativeWindow_fromSurface", "ANativeWindow_acquire",
                       "ANativeWindow_release", "ANativeWindow_getWidth",
                       "ANativeWindow_getHeight", "ALooper_prepare"]),
]
for so, names in targets:
    base = bases.get(so)
    if base is None:
        print("=== 1_10 R3-SKIP %s (not loaded)" % so)
        continue
    for n in names:
        off = nm_dyn("build/android_stubs/" + so, n)
        if off is None:
            continue
        Hard("*0x%x" % (base + off), n)

steps = [
    ("SetInitParams",
     "Java_com_roblox_client_startup_MainGameActivity_nativeAppBridgeSetInitParams"),
    ("V2InitWithParams",
     "Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2InitWithParams"),
    ("AppStart",
     "Java_com_roblox_engine_jni_NativeAppBridgeInterface_nativeAppBridgeAppStart__"
     "Ljava_lang_String_2Ljava_lang_String_2ZLjava_lang_String_2Ljava_lang_String_2"
     "Ljava_lang_String_2"),
    ("V2StartAppWithParams",
     "Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeV2StartAppWithParams"),
    ("StartLuaAppDM",
     "Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeStartLuaAppDM"),
]
for label, sym in steps:
    try:
        a = int(gdb.parse_and_eval("(unsigned long)&%s" % sym))
        Step("*0x%x" % a, label)
    except Exception as e:
        print("=== 1_10 R3-NOSTEP %s (%s)" % (label, e))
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
    riphex = "0x%x" % rip
    relic = "0x%x" % (rip - b)
except Exception:
    riphex = "<none>"
    relic = "<none>"

print("=== 1_10 R3 STOP ===")
print("=== 1_10 R3 STOP-SIGNAL = %d" % signo)
print("=== 1_10 R3 RIP = %s RIP-BASE = %s" % (riphex, relic))
print("=== 1_10 R3 STEPS-ENTERED = %r" % seen)
print("=== 1_10 R3 HARDSTOP-HITS = %r" % hits)
print("=== 1_10 R3 BT ===")
try:
    print(gdb.execute("bt 16", to_string=True).rstrip())
except Exception:
    pass
print("=== 1_10 R3 REGS ===")
print(gdb.execute("info registers rax rbx rcx rdx rsi rdi rbp rsp r8 r9", to_string=True).rstrip())
end
