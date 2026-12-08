#!/usr/bin/env bash
# Phase 3.5: Synthetic native library JNI_OnLoad test.
#
# Loads a synthetic shared library (src/phase3/synthetic_lib.so) that exports
# JNI_OnLoad, through the project's JNI shim. Verifies that the shim's
# JavaVM/JNIEnv stand-in tables can correctly host a real shared library's
# JNI_OnLoad entry point.
#
# No libroblox.so dependency - runs entirely against the JNI shim and a
# synthetically controlled native library.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD="${ROOT}/build"

TEST_EXE="${BUILD}/src/phase3/test_synthetic_lib_jni"
SYNTH_LIB="${BUILD}/src/phase3/libsynthetic_lib.so"

if [ ! -f "${TEST_EXE}" ]; then
    echo "error: ${TEST_EXE} not built; run cmake --build build first" >&2
    exit 1
fi

if [ ! -f "${SYNTH_LIB}" ]; then
    echo "error: ${SYNTH_LIB} not built; run cmake --build build first" >&2
    exit 1
fi

# Run from the build directory so the relative lib path in the test works.
cd "${BUILD}"

set +e
"${TEST_EXE}" 2> "${TMPDIR:-/tmp}/phase35_synthetic_lib_jni.log"
TEST_RC=$?
set -e

cat "${TMPDIR:-/tmp}/phase35_synthetic_lib_jni.log"

if [ "${TEST_RC}" -ne 0 ]; then
    echo "FAIL: phase35_synthetic_lib_jni exited ${TEST_RC}" >&2
    exit 1
fi

echo "PASS: phase35_synthetic_lib_jni"
exit 0
