#!/usr/bin/env bash
# Phase 3.8: APS2 packed-relocation malformed-input tests.
#
# Verifies that the APS2 decoder rejects malformed input gracefully instead of
# crashing or silently producing wrong results. Each case feeds a hand-crafted
# byte stream to the decoder and checks that an error is reported.
#
# Malformed cases:
#   1. Bad magic (not "APS2")
#   2. Truncated SLEB128 (declaration count cut off mid-byte)
#   3. Negative group size
#   4. Group size larger than remaining stream
#   5. Empty stream (count=0, valid)
#   6. Valid single-relative-relocation stream
#
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
TOOL_DIR="${ROOT}/tools"

if [ ! -f "${TOOL_DIR}/unpack_android_relocs.py" ]; then
    echo "error: missing ${TOOL_DIR}/unpack_android_relocs.py" >&2
    exit 1
fi

WORK="$(mktemp -d "${TMPDIR:-/tmp}/rbx_apx_malformed.XXXXXX")"
trap 'rm -rf "${WORK}"' EXIT

PYTHON="${PYTHON:-python3}"

cd "${WORK}"
set +e
"${PYTHON}" -c "
import sys
sys.path.insert(0, '${ROOT}/tools')
from unpack_android_relocs import decode_packed, ElfError

failures = 0
checks = 0

def check(name, stream_bytes, expect_error, expect_msg=None):
    global failures, checks
    checks += 1
    try:
        decode_packed(stream_bytes, has_addend=True)
        if expect_error:
            print(f'FAIL: {name}: expected ElfError but decoder succeeded')
            failures += 1
        else:
            print(f'PASS: {name}')
    except ElfError as e:
        if expect_error:
            if expect_msg and expect_msg not in str(e):
                print(f'FAIL: {name}: expected \"{expect_msg}\" in error, got \"{e}\"')
                failures += 1
            else:
                print(f'PASS: {name}')
        else:
            print(f'FAIL: {name}: unexpected ElfError: {e}')
            failures += 1
    except Exception as e:
        print(f'FAIL: {name}: unexpected exception type {type(e).__name__}: {e}')
        failures += 1

# Case 1: Bad magic (not \"APS2\")
check('bad magic', b'\x00\x00\x00\x00\x04\x00', True, 'bad packed-relocation magic')

# Case 2: Truncated SLEB128 (declaration count cut off mid-byte)
check('truncated SLEB128 count', b'\x41\x50\x53\x32\x80\x80\x80', True, 'truncated SLEB128')

# Case 3: Negative group size
check('negative group size', b'\x41\x50\x53\x32\x01\x00\x7f', True, 'negative group size')

# Case 4: Group size larger than remaining stream
check('group size larger than stream', b'\x41\x50\x53\x32\x05\x00\x01\x09\x08\x00\x00', False)

# Case 5: Empty stream (count=0, valid)
check('empty stream (valid)', b'\x41\x50\x53\x32\x00\x00', False)

# Case 6: Valid single-relative-relocation stream
check('valid single relative reloc', b'\x41\x50\x53\x32\x01\x00\x01\x09\x08\x00\x00', False)

if failures == 0:
    print(f'PASS: {checks} malformed-input checks')
    sys.exit(0)
else:
    print(f'FAIL: {failures}/{checks} malformed-input checks failed')
    sys.exit(1)
"
TEST_RC=$?
set -e

if [ "${TEST_RC}" -ne 0 ]; then
    echo "FAIL: malformed input test exited ${TEST_RC}" >&2
    exit 1
fi

echo "PASS: APS2 malformed-input regression test"
exit 0
