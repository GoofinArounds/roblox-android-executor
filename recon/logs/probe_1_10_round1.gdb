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

printf "=== 1_10 R1 JNI_OnLoad reached\n"
set $b = (unsigned long)&Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent - 0x1b121f0
printf "=== 1_10 R1 BASE = 0x%lx\n", $b

# Resolve the driver entry point the same way the launcher does.
set $sym = (unsigned long)&Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeStartLuaAppDM
printf "=== 1_10 R1 StartLuaAppDM = 0x%lx (base-relative 0x%lx)\n", $sym, $sym - $b

python
import gdb

class Note(gdb.Breakpoint):
    def __init__(self, spec, name):
        super().__init__(spec, gdb.BP_BREAKPOINT, internal=True)
        self.name = name

    def stop(self):
        try:
            rdi = int(gdb.parse_and_eval("$rdi")) & 0xffffffffffffffff
            rsi = int(gdb.parse_and_eval("$rsi")) & 0xffffffffffffffff
            print("=== 1_10 R1-ENTER %s env=0x%x receiver=0x%x" % (self.name, rdi, rsi))
        except Exception as e:
            print("=== 1_10 R1-ENTER %s <regs unavailable: %s>" % (self.name, e))
        return False

Note("*%d" % int(gdb.parse_and_eval("$sym")), "nativeAppBridgeStartLuaAppDM")
end

delete 1
continue

python
import gdb

try:
    signo = int(gdb.parse_and_eval("$_siginfo.si_signo"))
except Exception:
    signo = 0

print("=== 1_10 R1 STOP ===")
print("=== 1_10 R1 STOP-SIGNAL = %d" % signo)
try:
    rip = int(gdb.parse_and_eval("$rip")) & 0xffffffffffffffff
    b = int(gdb.parse_and_eval("$b")) & 0xffffffffffffffff
    print("=== 1_10 R1 RIP = 0x%x RIP-BASE = 0x%x" % (rip, rip - b))
    fault = int(gdb.parse_and_eval("$_siginfo._sifields._sigfault.si_addr")) & 0xffffffffffffffff
    rsp = int(gdb.parse_and_eval("$rsp")) & 0xffffffffffffffff
    print("=== 1_10 R1 FAULT-ADDR = 0x%x RSP = 0x%x FAULT-MINUS-RSP = %d" %
          (fault, rsp, fault - rsp))
    print(gdb.execute("x/12i $rip - 24", to_string=True).rstrip())
    print(gdb.execute("info registers rax rbx rcx rdx rsi rdi rbp rsp r8 r9", to_string=True).rstrip())
except Exception as e:
    print("=== 1_10 R1 RIP = <unavailable: %s>" % e)

try:
    print(gdb.execute("bt 24", to_string=True).rstrip())
except Exception:
    pass

def _head():
    try:
        txt = open(".git/HEAD", "r").read().strip()
    except Exception:
        return "unavailable"
    if not txt.startswith("ref: "):
        return txt
    ref = txt[5:]
    try:
        return open(".git/" + ref, "r").read().strip()
    except Exception:
        pass
    try:
        for line in open(".git/packed-refs", "r"):
            parts = line.split()
            if len(parts) == 2 and parts[1] == ref:
                return parts[0]
    except Exception:
        pass
    return "unavailable"


_head = _head()
print("=== 1_10 SUMMARY ===")
print("ROUND: 1")
print("HEAD: %s" % _head)
print("PATH: A (exported Java_* symbols)")
print("ENTRY: Java_com_roblox_engine_jni_NativeGLInterface_nativeAppBridgeStartLuaAppDM")
print("STOP-SIGNAL: %d" % signo)
end
