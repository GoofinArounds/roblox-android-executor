#!/usr/bin/env bash
# Phase 3D: JNI interoperability test.
#
# Exercises JNI contracts using the project's JNI shim independently of
# libroblox.so:
#   - JNI_OnLoad contract (GetVersion, GetJavaVM roundtrip)
#   - JavaVM thread attachment/detachment
#   - JNIEnv thread-local ownership
#   - Object lifetime (class tokens, string interning)
#   - Reference management (weak global refs)
#   - Exception handling (Throw/ExceptionCheck/ExceptionClear)
#   - Object identity (IsSameObject)
#   - Member token interning (GetMethodID/GetFieldID)
#   - JNI function table completeness (all 229 slots)
#   - Luau + JNI coexistence
#
# No libroblox.so dependency — runs entirely against the JNI shim and Luau
# static libraries.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD="${ROOT}/build"

TEST_EXE="${BUILD}/src/phase3/test_jni_interop"
JNI_LIB="${BUILD}/src/jni_shim/libjni_shim.a"

if [ ! -f "${TEST_EXE}" ]; then
    echo "error: ${TEST_EXE} not built; run cmake --build build first" >&2
    exit 1
fi

if [ ! -f "${JNI_LIB}" ]; then
    echo "error: ${JNI_LIB} not built; run cmake --build build first" >&2
    exit 1
fi

set +e
"${TEST_EXE}" 2> "${TMPDIR:-/tmp}/phase3_jni_interop.log"
TEST_RC=$?
set -e

cat "${TMPDIR:-/tmp}/phase3_jni_interop.log"

if [ "${TEST_RC}" -ne 0 ]; then
    echo "FAIL: phase3_jni_interop exited ${TEST_RC}" >&2
    exit 1
fi

echo "PASS: phase3_jni_interop"
exit 0
