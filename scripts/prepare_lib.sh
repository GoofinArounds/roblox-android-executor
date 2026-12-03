#!/usr/bin/env bash
# Phase 1.7: produce a host-loadable library by unpacking Android APS2 packed
# relocations into standard ELF64 .rela.dyn entries.
#
#   scripts/prepare_lib.sh [x86_64]
#
# The original APK library is never modified. The derived image is written next
# to it as libroblox.unpacked.so.
#
# Exits non-zero on any mismatch: histogram drift, non-identical repack, missing
# dynamic tags, or a unreadable relocation table.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
ABI="${1:-x86_64}"
LIB_DIR="${ROOT}/recon/tmp/lib/${ABI}"
SRC="${LIB_DIR}/libroblox.so"
OUT="${LIB_DIR}/libroblox.unpacked.so"
TOOL="${ROOT}/tools/unpack_android_relocs.py"
PYTHON="${PYTHON:-python3}"

for f in "${SRC}" "${TOOL}"; do
    if [ ! -e "${f}" ]; then
        echo "error: missing ${f}" >&2
        exit 1
    fi
done

echo "=== 1. verify the packed stream (original, untouched) ==="
"${PYTHON}" "${TOOL}" --verify "${SRC}"

echo
echo "=== 2. repack oracle: pack(unpack(x)) must equal the original APK stream ==="
"${PYTHON}" "${TOOL}" --repack "${SRC}"

echo
echo "=== 3. write derived image ==="
"${PYTHON}" "${TOOL}" --unpack "${SRC}" --out "${OUT}"

echo
echo "=== 4. dynamic tags in the derived image ==="
for tag in "(RELA)" "RELASZ" "RELAENT"; do
    if ! readelf -dW "${OUT}" | grep -q "${tag}"; then
        echo "error: derived image has no ${tag} dynamic tag" >&2
        exit 1
    fi
done
readelf -dW "${OUT}" | grep -E "\(RELA\)|RELASZ|RELAENT"

echo
echo "=== 5. readelf relocation histogram (must match the APS2 decode) ==="
HIST="$(readelf -rW "${OUT}" 2>/dev/null | awk '$3 ~ /^R_X86_64/ {print $3}' | sort | uniq -c | sort -rn)"
echo "${HIST}"

check_count() {
    local name="$1" want="$2"
    local got
    got="$(echo "${HIST}" | awk -v n="${name}" '$2==n {print $1}')"
    if [ "${got:-0}" != "${want}" ]; then
        echo "error: ${name} count is ${got:-0}, expected ${want}" >&2
        exit 1
    fi
}
check_count R_X86_64_RELATIVE 584551
check_count R_X86_64_GLOB_DAT 65
check_count R_X86_64_64 22
check_count R_X86_64_JUMP_SLOT 559

if readelf -rW "${OUT}" 2>&1 | grep -qE "R_X86_64_[0-9]+"; then
    echo "error: readelf reports a numeric (unrecognised) relocation type" >&2
    exit 1
fi

echo
echo "=== 6. standard RELA present (Android tags intentionally retained) ==="
if readelf -dW "${OUT}" | grep -q "60000011"; then
    echo "note: DT_ANDROID_RELA is intentionally still present (glibc ignores it)"
fi
if ! readelf -dW "${OUT}" | grep -qF "0x0000000000000007 (RELA)"; then
    echo "error: DT_RELA is not present" >&2
    exit 1
fi

echo
echo "PHASE 1.7 PREPARE: PASS"
echo "derived library: ${OUT}"
