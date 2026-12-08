#!/usr/bin/env bash
# Phase 3.8: sysconf constant translation regression test.
#
# Verifies that the bionic libc provider's sysconf() correctly translates
# bionic _SC_* constants to glibc _SC_* constants before forwarding to the
# host glibc. Without this translation, bionic _SC_PAGESIZE (index 39) would
# be forwarded to glibc as _SC_BC_STRING_MAX (returns 1000) instead of
# _SC_PAGESIZE (returns 4096), causing allocator alignment failures in
# libroblox.so constructor init.
#
# Links against build/android_stubs/libc.so which exports sysconf@@LIBC.
#
# Bionic -> glibc constant mappings (from bionic/libc/include/bits/sysconf.h
# and glibc/bits/confname.h):
#   _SC_PAGESIZE       39 -> 30   (page size, should return 4096)
#   _SC_PAGE_SIZE      30 -> 30   (same value, different name)
#   _SC_OPEN_MAX        4 -> 4    (same)
#   _SC_NPROCESSORS_CONF 96 -> 83
#   _SC_NPROCESSORS_ONLN  97 -> 84
#   _SC_PHYS_PAGES      98 -> 85
#   _SC_AVPHYS_PAGES    99 -> 86
#
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD="${ROOT}/build"

# Compile a test program that links against the libc provider.
TEST_C="${BUILD}/test_sysconf.c"
TEST_EXE="${BUILD}/test_sysconf"
LIBC="${BUILD}/android_stubs/libc.so"

if [ ! -f "${LIBC}" ]; then
    echo "error: ${LIBC} not found; build first" >&2
    exit 1
fi

cat > "${TEST_C}" <<'CEEOF'
#include <stdio.h>
#include <unistd.h>
#include <limits.h>
#include <dlfcn.h>

int main(void) {
    int failures = 0;

    /* Load sysconf from the libc provider (not the host glibc directly) */
    void *h = dlopen("LIBC_PATH", RTLD_NOW | RTLD_LOCAL);
    if (h == NULL) {
        fprintf(stderr, "FAIL: dlopen(libc.so): %s\n", dlerror());
        return 1;
    }

    long (*my_sysconf)(int) = (long (*)(int))dlsym(h, "sysconf");
    if (my_sysconf == NULL) {
        fprintf(stderr, "FAIL: dlsym(sysconf): %s\n", dlerror());
        dlclose(h);
        return 1;
    }

    /* Test _SC_PAGESIZE: bionic 39 should translate to glibc 30 (4096) */
    long pagesize = my_sysconf(39);
    printf("sysconf(39) [bionic _SC_PAGESIZE] = %ld (expected 4096)\n", pagesize);
    if (pagesize != 4096) {
        fprintf(stderr, "FAIL: sysconf(39) returned %ld, expected 4096\n", pagesize);
        failures++;
    }

    /* Test _SC_PAGE_SIZE: bionic 40 should translate to glibc 30 (4096) */
    long page_size = my_sysconf(40);
    printf("sysconf(40) [bionic _SC_PAGE_SIZE] = %ld (expected 4096)\n", page_size);
    if (page_size != 4096) {
        fprintf(stderr, "FAIL: sysconf(40) returned %ld, expected 4096\n", page_size);
        failures++;
    }

    /* Test _SC_OPEN_MAX: bionic 4 should map to glibc 4 */
    long open_max = my_sysconf(4);
    printf("sysconf(4) [_SC_OPEN_MAX] = %ld\n", open_max);
    if (open_max <= 0) {
        fprintf(stderr, "FAIL: sysconf(4) returned %ld, expected positive\n", open_max);
        failures++;
    }

    /* Test _SC_NPROCESSORS_CONF: bionic 96 should translate to glibc 83 */
    long nproc_conf = my_sysconf(96);
    printf("sysconf(96) [_SC_NPROCESSORS_CONF] = %ld\n", nproc_conf);
    if (nproc_conf <= 0) {
        fprintf(stderr, "FAIL: sysconf(96) returned %ld, expected positive\n", nproc_conf);
        failures++;
    }

    /* Test _SC_NPROCESSORS_ONLN: bionic 97 should translate to glibc 84 */
    long nproc_onln = my_sysconf(97);
    printf("sysconf(97) [_SC_NPROCESSORS_ONLN] = %ld\n", nproc_onln);
    if (nproc_onln <= 0) {
        fprintf(stderr, "FAIL: sysconf(97) returned %ld, expected positive\n", nproc_onln);
        failures++;
    }

    /* Test _SC_PHYS_PAGES: bionic 98 should translate to glibc 85 */
    long phys_pages = my_sysconf(98);
    printf("sysconf(98) [_SC_PHYS_PAGES] = %ld\n", phys_pages);
    if (phys_pages <= 0) {
        fprintf(stderr, "FAIL: sysconf(98) returned %ld, expected positive\n", phys_pages);
        failures++;
    }

    /* Test _SC_AVPHYS_PAGES: bionic 99 should translate to glibc 86 */
    long avphys_pages = my_sysconf(99);
    printf("sysconf(99) [_SC_AVPHYS_PAGES] = %ld\n", avphys_pages);
    if (avphys_pages <= 0) {
        fprintf(stderr, "FAIL: sysconf(99) returned %ld, expected positive\n", avphys_pages);
        failures++;
    }

    /* Test that an unknown constant returns -1 with EINVAL */
    long unknown = my_sysconf(99999);
    printf("sysconf(99999) [unknown] = %ld (expected -1)\n", unknown);
    if (unknown != -1) {
        fprintf(stderr, "FAIL: sysconf(99999) returned %ld, expected -1\n", unknown);
        failures++;
    }

    dlclose(h);

    if (failures == 0) {
        printf("PASS: sysconf translation regression test\n");
        return 0;
    } else {
        printf("FAIL: %d test(s) failed\n", failures);
        return 1;
    }
}
CEEOF

# Substitute the libc path into the C source.
sed "s|LIBC_PATH|${LIBC}|" "${TEST_C}" > "${TEST_C}.sub"
mv "${TEST_C}.sub" "${TEST_C}"

# Compile the test program linking against the libc provider.
cd "${ROOT}"
gcc -std=c99 -Wall -Wextra -o "${TEST_EXE}" "${TEST_C}" -ldl 2>&1
if [ $? -ne 0 ]; then
    echo "FAIL: compilation of sysconf test failed" >&2
    exit 1
fi

# Run from the project root.
set +e
"${TEST_EXE}"
TEST_RC=$?
set -e

if [ "${TEST_RC}" -ne 0 ]; then
    echo "FAIL: sysconf regression test exited ${TEST_RC}" >&2
    exit 1
fi

echo "PASS: sysconf translation regression test"
exit 0
