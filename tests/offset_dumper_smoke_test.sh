#!/usr/bin/env bash
# Phase 2a: offset-dumper smoke test.
#
# Builds a synthetic shared object from a fixture C file containing real
# __start_/__stop_ pairs with non-empty sections, runs the dumper on it, and
# asserts the emitted FILE OFFSETS equal the fixture's link-time section
# offsets (independently read from the fixture's section headers).
#
# This proves vaddr -> file-offset conversion, not just symbol presence.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
DUMPER="${ROOT}/build/src/offsets/dump_offsets"
WORK="$(mktemp -d "${TMPDIR:-/tmp}/rbx_offset_test.XXXXXX")"
trap 'rm -rf "${WORK}"' EXIT

if [ ! -x "${DUMPER}" ]; then
    echo "error: ${DUMPER} not built; run scripts/build.sh first" >&2
    exit 1
fi

FIXTURE="${WORK}/fixture.c"
cat > "${FIXTURE}" <<'EOF'
/* Non-empty sections + explicit references so GNU ld emits the auto
   __start_SECTION / __stop_SECTION boundary symbols. The real libroblox.so
   is linked the same way. */
#define BLOB(sec, ident, n) \
    __attribute__((section(sec))) char ident##_blob[n] = {1};

BLOB("ls_rbx_fflags",   fflags,   64)
BLOB("ls_rbx_fstates",  fstates,  32)
BLOB("ls_rbx_fvers",    fvers,    48)
BLOB("ls_rbx_dyninit2", dyninit2, 8)
BLOB("ls_rbx_dyninit3", dyninit3, 16)
BLOB("ls_rbx_dyninit5", dyninit5, 8)
BLOB("ls_rbx_dyninit6", dyninit6, 24)
BLOB("ls_rbx_cls_meta", cls_meta, 40)
BLOB("ls_rbx_mem_meta", mem_meta, 24)
BLOB("pb_defaults",     pb,       16)

extern char __start_ls_rbx_fflags[],   __stop_ls_rbx_fflags[];
extern char __start_ls_rbx_fstates[],  __stop_ls_rbx_fstates[];
extern char __start_ls_rbx_fvers[],    __stop_ls_rbx_fvers[];
extern char __start_ls_rbx_dyninit2[], __stop_ls_rbx_dyninit2[];
extern char __start_ls_rbx_dyninit3[], __stop_ls_rbx_dyninit3[];
extern char __start_ls_rbx_dyninit5[], __stop_ls_rbx_dyninit5[];
extern char __start_ls_rbx_dyninit6[], __stop_ls_rbx_dyninit6[];
extern char __start_ls_rbx_cls_meta[], __stop_ls_rbx_cls_meta[];
extern char __start_ls_rbx_mem_meta[], __stop_ls_rbx_mem_meta[];
extern char __start_pb_defaults[],     __stop_pb_defaults[];

long total_span(void) {
    return (__stop_ls_rbx_fflags   - __start_ls_rbx_fflags)
         + (__stop_ls_rbx_fstates  - __start_ls_rbx_fstates)
         + (__stop_ls_rbx_fvers    - __start_ls_rbx_fvers)
         + (__stop_ls_rbx_dyninit2 - __start_ls_rbx_dyninit2)
         + (__stop_ls_rbx_dyninit3 - __start_ls_rbx_dyninit3)
         + (__stop_ls_rbx_dyninit5 - __start_ls_rbx_dyninit5)
         + (__stop_ls_rbx_dyninit6 - __start_ls_rbx_dyninit6)
         + (__stop_ls_rbx_cls_meta - __start_ls_rbx_cls_meta)
         + (__stop_ls_rbx_mem_meta - __start_ls_rbx_mem_meta)
         + (__stop_pb_defaults     - __start_pb_defaults);
}
EOF

SO="${WORK}/fixture.so"
gcc -shared -fPIC -o "${SO}" "${FIXTURE}"

OUT="${WORK}/versions"
CACHE="${WORK}/cache"
"${DUMPER}" --lib "${SO}" --out "${OUT}" --cache "${CACHE}" \
    --build-hash "fixture" --version-name "fixture" --version-code 1 > "${WORK}/dump.txt"

SHA="$(sha256sum "${SO}" | awk '{print $1}')"
MANIFEST="${OUT}/${SHA}.json"
if [ ! -f "${MANIFEST}" ]; then
    echo "FAIL: manifest not written (${MANIFEST})" >&2
    cat "${WORK}/dump.txt" >&2
    exit 1
fi

cat "${WORK}/dump.txt"

# Independently derive expected file offsets from the fixture section headers.
python3 - "${MANIFEST}" "${SO}" <<'PY'
import json, re, subprocess, sys

manifest_path, so_path = sys.argv[1], sys.argv[2]
with open(manifest_path, encoding="utf-8") as f:
    m = json.load(f)

out = subprocess.check_output(["readelf", "-SW", so_path], text=True)
# [Nr] Name Type Address Off Size ...
pat = re.compile(r"\[\s*\d+\]\s+(\S+)\s+\S+\s+([0-9a-fA-F]+)\s+([0-9a-fA-F]+)\s+([0-9a-fA-F]+)")
sec = {}
for line in out.splitlines():
    mt = pat.match(line.strip())
    if mt:
        name = mt.group(1)
        sec[name] = (int(mt.group(3), 16), int(mt.group(4), 16))  # (off, size)

families = {
    "fflags": "ls_rbx_fflags",
    "fstates": "ls_rbx_fstates",
    "fvers": "ls_rbx_fvers",
    "dyninit2": "ls_rbx_dyninit2",
    "dyninit3": "ls_rbx_dyninit3",
    "dyninit5": "ls_rbx_dyninit5",
    "dyninit6": "ls_rbx_dyninit6",
    "cls_meta": "ls_rbx_cls_meta",
    "mem_meta": "ls_rbx_mem_meta",
    "pb_defaults": "pb_defaults",
}

errors = []
for fam, sname in families.items():
    if sname not in sec:
        errors.append(f"fixture section {sname} missing")
        continue
    off, size = sec[sname]
    e = m.get("markers", {}).get(fam)
    if not e or not e.get("found"):
        errors.append(f"{fam}: not found in manifest")
        continue
    if e["start"] != off:
        errors.append(f"{fam}: start {e['start']} != section off {off}")
    if e["stop"] != off + size:
        errors.append(f"{fam}: stop {e['stop']} != section off+size {off+size}")
    if e["size"] != size:
        errors.append(f"{fam}: size {e['size']} != {size}")

if errors:
    print("FAIL: fixture offset mismatch")
    for e in errors:
        print("  - " + e)
    sys.exit(1)

print(f"PASS: fixture offsets match for {len(families)} marker families")
PY
