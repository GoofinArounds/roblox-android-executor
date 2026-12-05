set pagination off
set confirm off
set width 0
set debuginfod enabled off
set breakpoint pending on
set env LD_LIBRARY_PATH=build/android_stubs
handle SIGSEGV stop print nopass
handle SIGABRT stop print nopass

break JNI_OnLoad
run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so --drive-app

set $b = (unsigned long)&Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent - 0x1b121f0
printf "=== 1_11V BASE = 0x%lx\n", $b

python
import gdb
import subprocess

BASE = int(gdb.parse_and_eval("$b")) & 0xffffffffffffffff
T7 = [None]
loop_entries = [0]
loop_reentries = [0]
slot_calls = [0]
slot_self = [0]
getenv_calls = 0
exc_calls = {}
throw_calls = [0]
thrownew_calls = [0]


def u64(expr):
    try:
        return int(gdb.parse_and_eval(expr)) & 0xffffffffffffffff
    except Exception:
        return 0


def tid():
    try:
        return gdb.selected_thread().global_num
    except Exception:
        return -1


def sym_at(addr):
    try:
        return gdb.execute("info symbol 0x%x" % addr, to_string=True).strip()
    except Exception:
        return "<none>"


def nm_hot(name):
    try:
        out = subprocess.check_output(["nm", "-C", "build/src/rbx_launcher"], text=True)
    except Exception:
        return None
    for line in out.splitlines():
        if name in line and "[clone" not in line:
            parts = line.split()
            if len(parts) >= 3:
                return int(parts[0], 16)
    return None


class T7Start(gdb.Breakpoint):
    def stop(self):
        T7[0] = tid()
        print("=== 1_11V T7-START tid=%s" % T7[0])
        return False


class LoopEnter(gdb.Breakpoint):
    def stop(self):
        if T7[0] is None or tid() != T7[0]:
            return False
        loop_entries[0] += 1
        ret = u64("*(unsigned long*)$rsp")
        if ret == (BASE + 0x1faa01a):
            loop_reentries[0] += 1
        if loop_entries[0] <= 8:
            print("=== 1_11V T7-LOOP #%d rsp=0x%x ret=0x%x rel=0x%x reentry=%d" %
                  (loop_entries[0], u64("$rsp"), ret, ret - BASE,
                   int(ret == (BASE + 0x1faa01a))))
        return False


class SlotCall(gdb.Breakpoint):
    def stop(self):
        if T7[0] is None or tid() != T7[0]:
            return False
        slot_calls[0] += 1
        table = u64("$rax")
        slot = u64("*(unsigned long*)($rax+0x720)")
        if slot == (BASE + 0x1fa9f74):
            slot_self[0] += 1
        if slot_calls[0] <= 8:
            print("=== 1_11V T7-SLOT228 #%d table=0x%x slot=0x%x rel=0x%x self=%d %s" %
                  (slot_calls[0], table, slot, slot - BASE,
                   int(slot == (BASE + 0x1fa9f74)), sym_at(slot)))
        return False


class GetEnvAfter(gdb.Breakpoint):
    def stop(self):
        if tid() not in (1, 2, 6, 7):
            return False
        global getenv_calls
        getenv_calls += 1
        outslot = u64("$rbx")
        env = u64("*(unsigned long*)0x%x" % outslot) if outslot else 0
        if getenv_calls <= 12 or tid() == 7:
            print("=== 1_11V GETENV tid=%s outslot=0x%x env=0x%x functions=0x%x" %
                  (tid(), outslot, env, u64("*(unsigned long*)0x%x" % env) if env else 0))
        return False


class ExcCall(gdb.Breakpoint):
    def __init__(self, spec, label):
        super().__init__(spec, gdb.BP_BREAKPOINT, internal=True)
        self.label = label

    def stop(self):
        t = tid()
        exc_calls[t] = exc_calls.get(t, 0) + 1
        if exc_calls[t] <= 4:
            print("=== 1_11V %s tid=%s hit=%d" % (self.label, t, exc_calls[t]))
        return False


class ThrowCall(gdb.Breakpoint):
    def __init__(self, spec, label, counter):
        super().__init__(spec, gdb.BP_BREAKPOINT, internal=True)
        self.label = label
        self.counter = counter

    def stop(self):
        self.counter[0] += 1
        if self.counter[0] <= 12:
            print("=== 1_11V %s tid=%s hit=%d" % (self.label, tid(), self.counter[0]))
        return False


T7Start("*0x%x" % (BASE + 0x20e00e5), internal=True)
LoopEnter("*0x%x" % (BASE + 0x1fa9f74), internal=True)
SlotCall("*0x%x" % (BASE + 0x1faa014), internal=True)
GetEnvAfter("*0x%x" % (BASE + 0x1fa90a8), internal=True)
ThrowCall("*0x%x" % nm_hot("host_native_Throw"), "HOST-THROW", throw_calls)
ThrowCall("*0x%x" % nm_hot("host_native_ThrowNew"), "HOST-THROWNEW", thrownew_calls)
ExcCall("*0x%x" % nm_hot("host_native_ExceptionCheck"), "HOST-EXCCHECK")
end

delete 1
continue

python
import gdb

BASE = int(gdb.parse_and_eval("$b")) & 0xffffffffffffffff


def u64(expr):
    try:
        return int(gdb.parse_and_eval(expr)) & 0xffffffffffffffff
    except Exception:
        return 0


try:
    signo = int(gdb.parse_and_eval("$_siginfo.si_signo"))
except Exception:
    signo = 0
fault = u64("$_siginfo._sifields._sigfault.si_addr")
rip = u64("$rip")
rsp = u64("$rsp")
rbp = u64("$rbp")
r14 = u64("$r14")

print("=== 1_11V STOP-SIGNAL = %d" % signo)
print("=== 1_11V FAULT-ADDR = 0x%x RSP = 0x%x RBP = 0x%x R14 = 0x%x" %
      (fault, rsp, rbp, r14))
print("=== 1_11V RIP = 0x%x RIP-BASE = 0x%x" % (rip, rip - BASE))
print("=== 1_11V T7 = %r T7-LOOP-ENTRIES = %d T7-REENTRIES = %d" %
      (T7[0], loop_entries[0], loop_reentries[0]))
print("=== 1_11V T7-SLOT228-CALLS = %d T7-SLOT228-SELF = %d" %
      (slot_calls[0], slot_self[0]))
print("=== 1_11V HOST-EXCCHECK-CALLS = %r" % exc_calls)
print("=== 1_11V HOST-THROW-CALLS = %d HOST-THROWNEW-CALLS = %d" %
      (throw_calls[0], thrownew_calls[0]))
print("=== 1_11V RIP-WINDOW")
print(gdb.execute("x/6i $rip-12", to_string=True).rstrip())
print("=== 1_11V BT")
print(gdb.execute("bt 10", to_string=True).rstrip())
print("=== 1_11V ALL-BT")
print(gdb.execute("thread apply all bt 6", to_string=True).rstrip())
end
