#!/usr/bin/env bash
# Phase 1 launch smoke test: build the Phase 1 launcher + Android stub chain,
# run the launcher against a stub libroblox.so that exercises the gap shims,
# and assert the load + JNI_OnLoad contract.
#
# UNVERIFIED: this smoke test is pending live validation against the real
#   libroblox.so; it must be run from a Linux x86-64 host with cmake/g++/jni.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${ROOT}/build"
cmake -S "$ROOT" -B "${BUILD_DIR}"
cmake --build "${BUILD_DIR}"
STUB_LIB="${BUILD_DIR}/android_stubs/libroblox.so"

set +e
SMOKE_OUT="$("${BUILD_DIR}/src/rbx_launcher" --lib "${STUB_LIB}" 2>&1)"
SMOKE_RC=$?
set -e

echo "${SMOKE_OUT}"

if [ "${SMOKE_RC}" -ne 0 ]; then
    echo "launcher smoke test FAILED: launcher exited ${SMOKE_RC}" >&2
    exit 1
fi

# Every bracket pattern is escaped (\[stub\]) and matches literally.
assert_contains() {
    local needle="$1"
    if ! grep -q -- "${needle}" <<<"${SMOKE_OUT}"; then
        echo "launcher smoke test FAILED: missing '${needle}'" >&2
        exit 1
    fi
}

assert_contains "\[liblog\] D rbx_stub: stub log call"
assert_contains "\[stub\] libEGL: eglInitialize called"
assert_contains "\[stub\] libandroid: AAssetManager_create called"
assert_contains "JNI_OnLoad"

exit 0
