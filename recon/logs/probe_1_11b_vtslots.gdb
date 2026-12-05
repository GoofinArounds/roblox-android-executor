set pagination off
set confirm off
set width 0
set debuginfod enabled off
set breakpoint pending on
set env LD_LIBRARY_PATH=build/android_stubs

break JNI_OnLoad
run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so --drive-app
set $b = (unsigned long)&Java_com_roblox_engine_jni_InputTraceBridge_nativeRecordTouchEvent - 0x1b121f0
printf "=== 1_11b BASE = 0x%lx\n", $b

python
import gdb
b = int(gdb.parse_and_eval("$b"))
vt = b + 0x6f69130
wanted = {
    b + 0x20ee800: "SingleSurfaceAppImpl-create-UserController",
    b + 0x242c91a: "startAppWithParams-caller",
    b + 0x242cb5e: "startAppWithParams-callee",
    b + 0x20ed9be: "SingleSurfaceAppImpl-ctor",
}
for i in range(0, 128):
    try:
        v = int(gdb.parse_and_eval("*(unsigned long*)0x%x" % (vt + i * 8))) & 0xffffffffffffffff
    except Exception:
        break
    if v in wanted:
        print("=== 1_11b VTABLE-SLOT idx=%d off=0x%x value=0x%x rel=0x%x %s" % (i, i*8, v, v - b, wanted[v]))
end
