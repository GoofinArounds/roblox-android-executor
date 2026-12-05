shell echo "=== 1_8rst HEAD $(git rev-parse HEAD) LAUNCHER $(sha256sum build/src/rbx_launcher | cut -d' ' -f1)"

set pagination off
set confirm off
set width 0
set debuginfod enabled off
set breakpoint pending on
set env LD_LIBRARY_PATH=build/android_stubs
handle SIGSEGV stop print nopass
handle SIGABRT stop print nopass
handle SIGTRAP stop print nopass

catch load libroblox.unpacked
run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so

set $b = (unsigned long)&Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent - 0x1b121f0
printf "=== 1_8rst WALL-BASE = 0x%lx\n", $b

python
import gdb
out = gdb.execute("info sharedlibrary", to_string=True)
stub = glibc = None
for line in out.splitlines():
    t = line.rstrip()
    if t.endswith("build/android_stubs/libc.so"):
        stub = int(t.split()[0], 16)
    elif t.endswith("/usr/lib64/libc.so.6"):
        glibc = int(t.split()[0], 16)
print("=== 1_8rst WALL-SOLIB stub_base=0x%x glibc_base=0x%x" % (stub, glibc))
gdb.execute("set $stub_base = 0x%x" % stub)
gdb.execute("set $glibc_base = 0x%x" % glibc)
end

continue

printf "=== 1_8rst WALL-AT-STOP ===\n"
printf "=== 1_8rst WALL-RIP = 0x%lx RIP-BASE = 0x%lx\n", $rip, $rip - $b
printf "=== 1_8rst WALL-int3-byte ===\n"
x/1bx $rip - 1
printf "=== 1_8rst WALL-x/10i ===\n"
x/10i $rip - 10
printf "=== 1_8rst WALL-REGS ===\n"
info registers
printf "=== 1_8rst WALL-BT ===\n"
bt 14

python
import gdb
rip = int(gdb.parse_and_eval("$rip")) & 0xffffffffffffffff
b = int(gdb.parse_and_eval("$b")) & 0xffffffffffffffff
try:
    byte = int(gdb.parse_and_eval("*(unsigned char*)($rip - 1)"))
except Exception:
    byte = -1
signo = 0
try:
    signo = int(gdb.parse_and_eval("$_siginfo.si_signo"))
except Exception:
    pass
print("=== 1_8rst WALL-SIGNAL = %d" % signo)
print("=== 1_8rst WALL-STOP-BYTE-RIP-1 = 0x%x" % (byte & 0xff))
if signo == 5 and (byte & 0xff) == 0xcc and (rip - b) == 0x6a53eb5:
    print("=== 1_8rst WALL = B2-HARDASSERT")
else:
    print("=== 1_8rst WALL = OTHER")
end
