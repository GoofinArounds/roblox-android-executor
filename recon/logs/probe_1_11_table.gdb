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
printf "=== 1_11 BASE = 0x%lx\n", $b

python
import gdb

BASE = int(gdb.parse_and_eval("$b")) & 0xffffffffffffffff
armed = [False]
done = [False]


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


class Arm(gdb.Breakpoint):
    def stop(self):
        armed[0] = True
        print("=== 1_11 ARMED at V2StartAppWithParams")
        return False


class SlotFirst(gdb.Breakpoint):
    def stop(self):
        if not armed[0] or done[0] or tid() != 7:
            return False
        done[0] = True
        t = u64("$rax")
        env = u64("$rdi")
        print("=== 1_11 SLOT-FIRST tid=%s env=0x%x table=0x%x" % (tid(), env, t))
        print("=== 1_11 TABLE-HEAD")
        print(gdb.execute("x/8gx 0x%x" % t, to_string=True).rstrip())
        print("=== 1_11 TABLE-228")
        print(gdb.execute("x/8gx 0x%x" % (t + 0x700), to_string=True).rstrip())
        print("=== 1_11 TABLE-SLOT228")
        print(gdb.execute("x/2gx 0x%x" % (t + 0x720), to_string=True).rstrip())
        print("=== 1_11 HOST-ENV-HEAD")
        print(gdb.execute("x/8gx 0x40c348", to_string=True).rstrip())
        print("=== 1_11 HOST-TABLE-HEAD")
        print(gdb.execute("x/8gx 0x40c360", to_string=True).rstrip())
        print("=== 1_11 HOST-TABLE-228")
        print(gdb.execute("x/8gx 0x40c360+0x700", to_string=True).rstrip())
        print("=== 1_11 HOST-SLOT228")
        print(gdb.execute("x/2gx 0x40c360+0x720", to_string=True).rstrip())
        self.enabled = False
        return False


Arm("*0x%x" % (BASE + 0x23ce6be), internal=True)
SlotFirst("*0x%x" % (BASE + 0x1faa014), internal=True)
end

delete 1
continue
