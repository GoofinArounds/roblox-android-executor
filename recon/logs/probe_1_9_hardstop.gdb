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

printf "=== 1_9 HS JNI_OnLoad reached\n"
set $b = (unsigned long)&Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent - 0x1b121f0
printf "=== 1_9 HS BASE = 0x%lx\n", $b

python
import gdb
import subprocess

out = gdb.execute("info sharedlibrary", to_string=True)
bases = {}
for line in out.splitlines():
    t = line.rstrip()
    if t.endswith("build/android_stubs/libc.so"):
        bases["stub"] = int(t.split()[0], 16)
    elif t.endswith("build/android_stubs/libEGL.so"):
        bases["egl"] = int(t.split()[0], 16)
    elif t.endswith("build/android_stubs/libmediandk.so"):
        bases["media"] = int(t.split()[0], 16)
    elif t.endswith("build/android_stubs/libandroid.so"):
        bases["android"] = int(t.split()[0], 16)
print("=== 1_9 HS SOLIB stub=0x%x egl=0x%x media=0x%x android=0x%x"
      % (bases.get("stub", 0), bases.get("egl", 0),
         bases.get("media", 0), bases.get("android", 0)))


def sym_off(so, name):
    out = subprocess.check_output(["nm", "-D", so], text=True)
    best = None
    for line in out.splitlines():
        parts = line.split()
        if len(parts) >= 3:
            sym = parts[2].split("@")[0]
            if sym == name:
                return int(parts[0], 16)
    return None


targets = [
    ("stub", "build/android_stubs/libc.so", ["setjmp", "longjmp", "_setjmp", "_longjmp"]),
    ("egl", "build/android_stubs/libEGL.so",
     ["eglCreateContext", "eglMakeCurrent", "eglCreateWindowSurface", "eglCreatePbufferSurface"]),
    ("media", "build/android_stubs/libmediandk.so",
     ["AMediaCodec_createDecoderByType", "AMediaCodec_configure", "AMediaCodec_start",
      "AMediaExtractor_setDataSource"]),
    ("android", "build/android_stubs/libandroid.so",
     ["AAssetManager_open", "AAssetManager_fromJava", "ALooper_prepare"]),
]

hits = {}


class HS(gdb.Breakpoint):
    def __init__(self, spec, name):
        super().__init__(spec, gdb.BP_BREAKPOINT, internal=True)
        self.name = name
        self.n = 0

    def stop(self):
        self.n += 1
        hits[self.name] = hits.get(self.name, 0) + 1
        if self.n <= 5:
            print("=== 1_9 HS-HIT %s #%d" % (self.name, self.n))
        return False


wired = []
for key, so, names in targets:
    base = bases.get(key, 0)
    if base == 0:
        print("=== 1_9 HS-SKIP %s (not loaded)" % so)
        continue
    for name in names:
        off = sym_off(so, name)
        if off is None:
            print("=== 1_9 HS-NOSYM %s" % name)
            continue
        spec = "*0x%x" % (base + off)
        print("=== 1_9 HS-BP %-36s %s" % (name, spec))
        HS(spec, name)
        wired.append(name)
end

delete 1
continue

python
import gdb

try:
    signo = int(gdb.parse_and_eval("$_siginfo.si_signo"))
except Exception:
    signo = 0

print("=== 1_9 HS STOP-SIGNAL = %d" % signo)
print("=== 1_9 HS HITS = %r" % hits)
hardstop = [k for k in hits if k in (
    "setjmp", "longjmp", "_setjmp", "_longjmp",
    "eglCreateContext", "eglMakeCurrent", "eglCreateWindowSurface", "eglCreatePbufferSurface",
    "AMediaCodec_createDecoderByType", "AMediaCodec_configure", "AMediaCodec_start",
    "AMediaExtractor_setDataSource")]
priority78 = [k for k in hits if k in (
    "AAssetManager_open", "AAssetManager_fromJava", "ALooper_prepare")]
print("=== 1_9 HS HARDSTOP-HIT = %r" % hardstop)
print("=== 1_9 HS PRIORITY-7-8-HIT = %r" % priority78)
print("=== 1_9 HS VERDICT = %s" %
      ("HARDSTOP-REACHED" if hardstop else "NO-HARDSTOP-CALL"))
end
