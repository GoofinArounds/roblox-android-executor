#!/usr/bin/env bash
# Phase 1.7: Android packed relocation unpacker test.
#
# Three independent checks, none of which can pass by "loading and exiting 0":
#
#   1. Fixture decode. A minimal ELF carrying a tiny APS2 stream that was
#      hand-encoded from the format spec (see the hex literal below, field by
#      field) must decode to exactly the relocations that stream describes.
#      The encoder is not used to build it.
#   2. Repack oracle on the fixture. Re-encoding must reproduce the hand-built
#      bytes exactly, which pins field order, flags and grouping rules.
#   3. Repack oracle on the real library. lld produced that stream, so a
#      byte-identical re-encode proves the decoder/encoder pair understands the
#      real format, not just our own output.
#
# The final assertion count is fixed: if a check is removed or skipped, the test
# fails rather than quietly shrinking.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
TOOL="${ROOT}/tools/unpack_android_relocs.py"
REAL="${ROOT}/recon/tmp/lib/x86_64/libroblox.so"
PYTHON="${PYTHON:-python3}"

for f in "${TOOL}" "${REAL}"; do
    if [ ! -e "${f}" ]; then
        echo "error: missing ${f}" >&2
        exit 1
    fi
done

WORK="$(mktemp -d "${TMPDIR:-/tmp}/rbx_reloc_test.XXXXXX")"
trap 'rm -rf "${WORK}"' EXIT

# ---------------------------------------------------------------------------
# Fixture: minimal ELF64 + one APS2 stream, hand-encoded from the spec.
#
# Relocations the stream describes:
#   1. R_X86_64_RELATIVE  offset 0x1000  addend 0x2000
#   2. R_X86_64_RELATIVE  offset 0x1008  addend 0x2008
#   3. R_X86_64_RELATIVE  offset 0x1010  addend 0x2010
#   4. R_X86_64_GLOB_DAT  offset 0x2000  addend 0
#
# Byte-by-byte derivation (SLEB128, minimal encoding):
#   41 50 53 32              'APS2' magic
#   04                       relocation count = 4
#   00                       initial r_offset = 0
#   -- group 1: relatives, 3 of them (a run of 3 < lld's 8, so ungrouped) --
#   03                       group size = 3
#   09                       flags = GROUPED_BY_INFO(1) | HAS_ADDEND(8)
#   08                       r_info = 8 (R_X86_64_RELATIVE)
#   80 20                    r_offset delta 0x1000 - 0 = 0x1000
#   80 c0 00                 r_addend delta 0x2000 - 0 = 0x2000
#   08                       r_offset delta 0x1008 - 0x1000 = 8
#   08                       r_addend delta 0x2008 - 0x2000 = 8
#   08                       r_offset delta 0x1010 - 0x1008 = 8
#   08                       r_addend delta 0x2010 - 0x2008 = 8
#   -- group 2: the non-relative, alone (size 1 < lld's 3, so ungrouped) --
#   01                       group size = 1
#   08                       flags = HAS_ADDEND(8), no grouping
#   f0 1f                    r_offset delta 0x2000 - 0x1010 = 0xff0
#   06                       r_info = 6 (R_X86_64_GLOB_DAT)
#   f0 bf 7f                 r_addend delta 0 - 0x2010 = -0x2010
# ---------------------------------------------------------------------------
FIXTURE_HEX="415053320400030908802080c000080808080108f01f06f0bf7f"

"${PYTHON}" - "${WORK}/fixture.so" "${FIXTURE_HEX}" <<'PY'
import struct, sys

out_path, hex_stream = sys.argv[1], sys.argv[2]
stream = bytes.fromhex(hex_stream)

EHDR_SIZE = 64
PHDR_SIZE = 56
PHNUM = 2
LOAD_OFF, LOAD_SIZE, LOAD_FLAGS, LOAD_ALIGN = 0, 0, 0x4, 0x1000
DYN_OFF = EHDR_SIZE + PHNUM * PHDR_SIZE

def align(v, a):
    return (v + a - 1) & ~(a - 1)

dyn_entries = [
    (0x60000011, 0),   # DT_ANDROID_RELA (patched below with the stream offset)
    (0x60000012, len(stream)),  # DT_ANDROID_RELASZ
    (0, 0),            # DT_NULL
]
DYN_SIZE = len(dyn_entries) * 16
STREAM_OFF = DYN_OFF + DYN_SIZE
TOTAL = STREAM_OFF + len(stream)

dyn_entries[0] = (0x60000011, STREAM_OFF)

buf = bytearray(TOTAL)

# ELF header: ET_DYN, EM_X86_64, little-endian, ELFCLASS64.
buf[0:4] = b"\x7fELF"
buf[4] = 2   # ELFCLASS64
buf[5] = 1   # ELFDATA2LSB
buf[6] = 1   # EV_CURRENT
struct.pack_into("<HHI", buf, 16, 3, 62, 1)          # e_type, e_machine, e_version
struct.pack_into("<QQQ", buf, 24, 0, EHDR_SIZE, 0)   # e_entry, e_phoff, e_shoff
struct.pack_into("<IHHHHHH", buf, 48,
                 0,        # e_flags
                 EHDR_SIZE, PHDR_SIZE, PHNUM,
                 64, 0, 0)  # e_ehsize, e_phentsize, e_phnum, e_shentsize, e_shnum, e_shstrndx

# PT_LOAD covering the whole (tiny) file, then PT_DYNAMIC.
struct.pack_into("<IIQQQQQQ", buf, EHDR_SIZE,
                 1, 0x4, 0, 0, 0, TOTAL, TOTAL, 0x1000)              # PT_LOAD R
struct.pack_into("<IIQQQQQQ", buf, EHDR_SIZE + PHDR_SIZE,
                 2, 0x4, DYN_OFF, DYN_OFF, DYN_OFF, DYN_SIZE, DYN_SIZE, 8)  # PT_DYNAMIC

for i, (tag, val) in enumerate(dyn_entries):
    struct.pack_into("<QQ", buf, DYN_OFF + i * 16, tag, val)

buf[STREAM_OFF:STREAM_OFF + len(stream)] = stream

with open(out_path, "wb") as fh:
    fh.write(buf)
PY

# ---------------------------------------------------------------------------
# Assertions
# ---------------------------------------------------------------------------
"${PYTHON}" - "${ROOT}" "${TOOL}" "${WORK}" "${REAL}" "${FIXTURE_HEX}" <<'PY'
import json, struct, subprocess, sys

root, tool, work, real, fixture_hex = sys.argv[1:6]
python = sys.executable
checks = 0
failures = []

def check(condition, message):
    global checks
    checks += 1
    if not condition:
        failures.append(message)

def run(*args):
    proc = subprocess.run([python, tool, *args], capture_output=True, text=True)
    return proc

# ---- 1. fixture decodes to exactly the relocations its bytes describe -------
proc = run("--verify", "--no-strict", "--json", f"{work}/fixture.so")
check(proc.returncode == 0, f"fixture --verify exited {proc.returncode}: {proc.stderr.strip()}")
data = json.loads(proc.stdout) if proc.returncode == 0 else {}

expected_fixture = [
    [0x1000, 8, 0x2000],
    [0x1008, 8, 0x2008],
    [0x1010, 8, 0x2010],
    [0x2000, 6, 0x0000],
]
check(data.get("relocs") == expected_fixture,
      f"fixture relocations mismatch:\n  expected {expected_fixture}\n  actual   {data.get('relocs')}")
check(data.get("info", {}).get("declared_count") == 4,
      "fixture declared count is not 4")
check(data.get("info", {}).get("trailing_bytes") == 0,
      "fixture stream was not consumed exactly")
stream_len = len(bytes.fromhex(fixture_hex))
check(data.get("info", {}).get("stream", {}).get("size") == stream_len,
      "fixture stream size does not match the hand-written bytes")

# ---- 2. repack oracle on the fixture ---------------------------------------
proc = run("--repack", f"{work}/fixture.so")
check(proc.returncode == 0 and "byte-identical" in proc.stdout,
      f"fixture --repack not byte-identical: {proc.stdout.strip()} {proc.stderr.strip()}")

# ---- 3. real library: decode ----------------------------------------------
proc = run("--verify", "--json", real)
check(proc.returncode == 0, f"real --verify exited {proc.returncode}: {proc.stderr.strip()}")
real_data = json.loads(proc.stdout) if proc.returncode == 0 else {}

check(real_data.get("info", {}).get("decoded_count") == 584638,
      "real library decoded count is not 584638")
check(real_data.get("info", {}).get("stream", {}).get("kind") == "RELA",
      "real library is not a DT_ANDROID_RELA stream")

relocs = real_data.get("relocs", [])
check(relocs[:1] == [[0x6AC5E70, 8, 0x3D8EB2]],
      f"first real relocation is wrong: {relocs[:1]}")
check(relocs[-1:] == [[0x7009510, 1120986464257, 0]],
      f"last real relocation is wrong: {relocs[-1:]}")

check(real_data.get("histogram") == {
    "R_X86_64_64": 22,
    "R_X86_64_GLOB_DAT": 65,
    "R_X86_64_JUMP_SLOT": 559,
    "R_X86_64_RELATIVE": 584551,
}, f"real histogram mismatch: {real_data.get('histogram')}")

# ---- 4. repack oracle on the real library ---------------------------------
proc = run("--repack", real)
check(proc.returncode == 0 and "byte-identical" in proc.stdout,
      f"real --repack not byte-identical: {proc.stdout.strip()} {proc.stderr.strip()}")

# ---- 5. derived image carries standard RELA tags ---------------------------
derived = f"{work}/libroblox.unpacked.so"
proc = run("--unpack", real, "--out", derived)
check(proc.returncode == 0, f"--unpack exited {proc.returncode}: {proc.stderr.strip()}")

def read_dynamic(path):
    with open(path, "rb") as fh:
        data = fh.read()
    e_phoff = struct.unpack_from("<Q", data, 32)[0]
    e_phnum = struct.unpack_from("<H", data, 56)[0]
    dyn = None
    for i in range(e_phnum):
        t, _fl, off, _va, _pa, fs, _ms, _al = struct.unpack_from("<IIQQQQQQ", data, e_phoff + i * 56)
        if t == 2:
            dyn = (off, fs)
    entries = {}
    off, fs = dyn
    for i in range(fs // 16):
        tag, val = struct.unpack_from("<QQ", data, off + i * 16)
        if tag == 0:
            break
        entries.setdefault(tag, val)
    return entries

dyn = read_dynamic(derived)
# Independent of the tool: read the tags straight out of the derived image.
check(7 in dyn, "derived image has no DT_RELA")
check(8 in dyn, "derived image has no DT_RELASZ")
check(9 in dyn and dyn[9] == 24, "derived DT_RELAENT is missing or not 24")
check(dyn.get(8) == 584638 * 24,
      f"derived DT_RELASZ is {dyn.get(8)}, expected {584638 * 24}")
check(0x60000011 in dyn, "DT_ANDROID_RELA was dropped (should be preserved)")
check(0x60000012 in dyn, "DT_ANDROID_RELASZ was dropped (should be preserved)")

# ---- verdict --------------------------------------------------------------
EXPECTED_CHECKS = 20
if checks != EXPECTED_CHECKS:
    failures.append(f"assertion count is {checks}, expected {EXPECTED_CHECKS} "
                    "(a check was skipped or added)")

if failures:
    print(f"FAIL: {len(failures)} problem(s)", file=sys.stderr)
    for f in failures:
        print(f"  - {f}", file=sys.stderr)
    sys.exit(1)

print(f"PASS: {checks} assertions (fixture decode, fixture repack, real decode, "
      f"real repack, derived tags)")
PY
