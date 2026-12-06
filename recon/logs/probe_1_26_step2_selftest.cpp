// Phase 1.26 STEP 2 self-test: exercises the real ALooper implementation with
// the Android NDK ABI (6-arg addFd, 4-arg pollOnce, pointer-returning prepare).
#include <cstdio>
#include <unistd.h>

extern "C" void* ALooper_prepare(int);
extern "C" void* ALooper_forThread();
extern "C" int ALooper_addFd(void*, int, int, int, void*, void*);
extern "C" int ALooper_removeFd(void*, int);
extern "C" int ALooper_pollOnce(int, int*, int*, void**);
extern "C" void ALooper_wake(void*);

int main() {
    auto* lp = ALooper_prepare(1);  // opts=1 matches the GameActivity bootstrap
    if (!lp) {
        printf("PREPARE-FAILED\n");
        return 1;
    }
    if (ALooper_forThread() != lp) {
        printf("FORTHREAD-MISMATCH %p != %p\n", ALooper_forThread(), lp);
        return 3;
    }
    int p[2];
    if (pipe(p) != 0) {
        printf("PIPE-FAILED\n");
        return 4;
    }
    int add = ALooper_addFd(lp, p[0], /*ident=*/0x1234, /*events=*/1,
                            /*cb=*/nullptr, /*data=*/(void*)0xDEADBEEF);
    if (add != 1) {
        printf("ADDFD-FAILED add=%d\n", add);
        return 5;
    }
    if (write(p[1], "x", 1) != 1) {
        printf("WRITE-FAILED\n");
        return 6;
    }
    int fd = 0, ev = 0;
    void* data = nullptr;
    int r = ALooper_pollOnce(1000, &fd, &ev, &data);
    printf("POLL r=0x%x fd=%d data=%p ev=0x%x\n", r, fd, data, ev);
    int rc = (r == 0x1234 && fd == p[0] && data == (void*)0xDEADBEEF) ? 0 : 2;
    int rm = ALooper_removeFd(lp, p[0]);
    printf("REMOVE rm=%d\n", rm);
    ALooper_wake(lp);
    int r2 = ALooper_pollOnce(1000, &fd, &ev, &data);
    printf("WAKE-POLL r=0x%x (expect -0x1)\n", r2);
    if (r2 != -1) {
        rc = 7;
    }
    printf("RESULT rc=%d\n", rc);
    return rc;
}
