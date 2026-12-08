#!/usr/bin/env bash
# Phase 3B: Luau VM lifecycle test.
#
# Exercises the public Luau C API (https://luau.org/api/) using an
# independently controlled Luau runtime:
#   - VM creation and destruction (lua_newstate / lua_close)
#   - Memory allocation tracking (custom allocator)
#   - Error handling (lua_pcall, lua_error)
#   - Thread lifecycle (lua_newthread, lua_resume, lua_resetthread)
#   - Repeated VM creation and destruction
#   - Allocator failure injection
#
# No libroblox.so dependency — runs entirely against the Luau static libraries.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD="${ROOT}/build"

# Locate the test executable.
TEST_EXE="${BUILD}/src/phase3/test_luau_vm_lifecycle"

if [ ! -f "${TEST_EXE}" ]; then
    echo "error: ${TEST_EXE} not built; run cmake --build build first" >&2
    exit 1
fi

set +e
"${TEST_EXE}" 2> "${TMPDIR:-/tmp}/phase3_vm_lifecycle.log"
TEST_RC=$?
set -e

cat "${TMPDIR:-/tmp}/phase3_vm_lifecycle.log"

if [ "${TEST_RC}" -ne 0 ]; then
    echo "FAIL: phase3_luau_vm_lifecycle exited ${TEST_RC}" >&2
    exit 1
fi

echo "PASS: phase3_luau_vm_lifecycle"
exit 0
