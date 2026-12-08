#!/usr/bin/env bash
# Phase 3C: Luau compilation and execution test.
#
# Exercises Luau source compilation, bytecode handling, loading, and execution
# using the public Luau C API:
#   - Source compilation and execution (luau_load + lua_pcall)
#   - Bytecode loading
#   - Invalid input handling (syntax errors)
#   - Runtime error handling
#   - Multiple chunks in one VM
#   - Lazy compilation (luau_loadlazy)
#   - Environment parameter
#
# No libroblox.so dependency — runs entirely against the Luau static libraries.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD="${ROOT}/build"

TEST_EXE="${BUILD}/src/phase3/test_luau_compile_exec"

if [ ! -f "${TEST_EXE}" ]; then
    echo "error: ${TEST_EXE} not built; run cmake --build build first" >&2
    exit 1
fi

set +e
"${TEST_EXE}" 2> "${TMPDIR:-/tmp}/phase3_compile_exec.log"
TEST_RC=$?
set -e

cat "${TMPDIR:-/tmp}/phase3_compile_exec.log"

if [ "${TEST_RC}" -ne 0 ]; then
    echo "FAIL: phase3_luau_compile_exec exited ${TEST_RC}" >&2
    exit 1
fi

echo "PASS: phase3_luau_compile_exec"
exit 0
