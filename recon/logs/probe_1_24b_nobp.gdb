set pagination off
set confirm off
set width 0
set height 0
set debuginfod enabled off
set breakpoint pending on
set env LD_LIBRARY_PATH=build/android_stubs
set env RBX_FAKE_SINGLETON 1
run --lib recon/tmp/lib/x86_64/libroblox.unpacked.so --drive-app
printf "=== 1_24b NOBP EXITCODE=%d ===\n", $_exitcode
