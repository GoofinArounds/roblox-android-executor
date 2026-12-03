#!/usr/bin/env bash
# Phase 1 real-binary probe: run the launcher against an extracted libroblox.so.
#
#   scripts/try_real.sh x86_64                          # original APK library
#   scripts/try_real.sh x86_64 --lib /path/to/libfoo.so # explicit target
#
# Default target is the untouched APK library. The default is never switched
# silently: pass --lib to probe the derived (.unpacked.so) image produced by
# scripts/prepare_lib.sh.
#
# Expected outcome: dlopen/dlsym fails with a specific missing-library or
#   missing-symbol error. That error IS the gate - it must be precise and
#   actionable, naming the exact .so or symbol that needs stubbing next.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${ROOT}/build"

ABI=""
REAL_LIB=""

while [ $# -gt 0 ]; do
    case "$1" in
        --lib)
            if [ $# -lt 2 ]; then
                echo "--lib requires a path" >&2
                exit 2
            fi
            REAL_LIB="$2"
            shift 2
            ;;
        --lib=*)
            REAL_LIB="${1#--lib=}"
            shift
            ;;
        -h|--help)
            sed -n '2,12p' "${BASH_SOURCE[0]}"
            exit 0
            ;;
        *)
            if [ -n "${ABI}" ]; then
                echo "unexpected argument: $1" >&2
                exit 2
            fi
            ABI="$1"
            shift
            ;;
    esac
done

ABI="${ABI:-x86_64}"
if [ -z "${REAL_LIB}" ]; then
    REAL_LIB="${ROOT}/recon/tmp/lib/${ABI}/libroblox.so"
fi

if [ ! -f "${REAL_LIB}" ]; then
    echo "library not found at ${REAL_LIB}" >&2
    exit 1
fi

echo "try_real target: ${REAL_LIB}"

set +e
LD_LIBRARY_PATH="${BUILD_DIR}/android_stubs${LD_LIBRARY_PATH:+:${LD_LIBRARY_PATH}}" \
    "${BUILD_DIR}/src/rbx_launcher" --lib "${REAL_LIB}"
REAL_RC=$?
set -e

echo "try_real launcher exit=${REAL_RC}"
exit ${REAL_RC}
