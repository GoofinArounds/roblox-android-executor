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
printf "=== 1_11 BASE = 0x%lx\n", $b

python
import gdb
import subprocess

BASE = int(gdb.parse_and_eval("$b")) & 0xffffffffffffffff
n_loop = [0]
n_slot = [0]
n_t7 = [0]
n_pc = [0]
exc_seen = {}


def u64(expr):
    try:
        return int(gdb.parse_and_eval(expr)) & 0xffffffffffffffff
    except Exception:
        return 0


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


def tid():
    try:
        return gdb.selected_thread().global_num
    except Exception:
        return -1


class LoopEnter(gdb.Breakpoint):
    def stop(self):
        n_loop[0] += 1
        if n_loop[0] <= 6 or n_loop[0] == 24:
            ret = u64("*(unsigned long*)$rsp")
            print("=== 1_11 LOOP-ENTER #%d tid=%s rsp=0x%x ret=0x%x rel=0x%x" %
                  (n_loop[0], tid(), u64("$rsp"), ret, ret - BASE))
            print(gdb.execute("bt 6", to_string=True).rstrip())
        if n_loop[0] >= 24:
            self.enabled = False
        return False


class ExcCall(gdb.Breakpoint):
    def __init__(self, spec, label):
        super().__init__(spec, gdb.BP_BREAKPOINT, internal=True)
        self.label = label

    def stop(self):
        t = tid()
        exc_seen[self.label] = exc_seen.get(self.label, 0) + 1
        if exc_seen[self.label] <= 8:
            print("=== 1_11 %s #%d tid=%s" %
                  (self.label, exc_seen[self.label], t))
        if t == 7:
            n_t7[0] += 1
            if n_t7[0] <= 8:
                print("=== 1_11 THREAD7-EXC %s hit=%d" % (self.label, n_t7[0]))
        if exc_seen[self.label] >= 8:
            self.enabled = False
        return False


class ExcCheckCall(gdb.Breakpoint):
    def stop(self):
        n_slot[0] += 1
        if n_slot[0] <= 10:
            table = u64("$rax")
            slot = u64("*(unsigned long*)($rax+0x720)")
            rdi = u64("$rdi")
            print("=== 1_11 EXCCHECK-CALL #%d tid=%s table=0x%x slot228=0x%x %s rdi=0x%x" %
                  (n_slot[0], tid(), table, slot, sym_at(slot), rdi))
        if n_slot[0] >= 10:
            self.enabled = False
        return False


class PCreate(gdb.Breakpoint):
    def stop(self):
        n_pc[0] += 1
        t = tid()
        start = u64("$rdx")
        arg = u64("$rcx")
        print("=== 1_11 PTHREAD-CREATE #%d tid=%s start=0x%x rel=0x%x arg=0x%x %s" %
              (n_pc[0], t, start, start - BASE, arg, sym_at(start)))
        print(gdb.execute("bt 5", to_string=True).rstrip())
        return False


LoopEnter("*0x%x" % (BASE + 0x1fa9f74), internal=True)
ExcCheckCall("*0x%x" % (BASE + 0x1faa014), internal=True)
PCreate("pthread_create", internal=True)

for name, label in [
    ("host_native_ExceptionOccurred", "EXC-OCCURRED"),
    ("host_native_ExceptionDescribe", "EXC-DESCRIBE"),
    ("host_native_ExceptionCheck", "EXC-CHECK"),
    ("host_native_ExceptionClear", "EXC-CLEAR"),
]:
    a = nm_hot(name)
    if a is not None:
        ExcCall("*0x%x" % a, label)
    else:
        print("=== 1_11 NO-SYMBOL %s" % name)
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

print("=== 1_11 STOP ===")
print("=== 1_11 STOP-SIGNAL = %d" % signo)
print("=== 1_11 FAULT-ADDR = 0x%x RSP = 0x%x RBP = 0x%x FAULT-MINUS-RSP = %d" %
      (fault, rsp, rbp, fault - rsp))
print("=== 1_11 RIP = 0x%x RIP-BASE = 0x%x" % (rip, rip - BASE))
print("=== 1_11 LOOP-ENTRIES-OBSERVED = %d (>=24 disables the counter)" % n_loop[0])
print("=== 1_11 EXC-SEEN = %r" % exc_seen)
print("=== 1_11 THREAD7-EXC-COUNT = %d" % n_t7[0])
print("=== 1_11 THREADS ===")
print(gdb.execute("info threads", to_string=True).rstrip())

cur = rbp
prev = 0
for i in range(40):
    try:
        saved = u64("*(unsigned long*)0x%x" % cur)
        ret = u64("*(unsigned long*)(0x%x+8)" % cur)
    except Exception:
        break
    print("=== 1_11 RBPCHAIN %d rbp=0x%x ret=0x%x rel=0x%x" %
          (i, cur, ret, ret - BASE))
    if saved == 0 or saved <= cur or saved == prev:
        break
    prev = cur
    cur = saved

print("=== 1_11 RIP-WINDOW ===")
print(gdb.execute("x/8i $rip-16", to_string=True).rstrip())
print("=== 1_11 REGS ===")
print(gdb.execute("info registers rdi rsi rdx rcx rax rbx rbp rsp r8 r9 r12 r13 r14 r15",
                  to_string=True).rstrip())
print("=== 1_11 ALL-BT ===")
print(gdb.execute("thread apply all bt 8", to_string=True).rstrip())
end
