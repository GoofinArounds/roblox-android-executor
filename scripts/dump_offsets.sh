#!/usr/bin/env bash
# Phase 2a: run the static offset dumper against the real libroblox.so.
#
#   bash scripts/dump_offsets.sh [abi]        # abi defaults to x86_64
#
# Writes:
#   versions/<sha256>.json          sha256-keyed manifest
#   recon/offsets/latest.json       symlink to the manifest above
#   recon/rbxoffsets_cache/         cross-reference snapshot (when reachable)
#
# Exits 0 only when the Phase 2a gate passes:
#   - all 10 marker pairs found with size >= 0 (cls_meta may be empty -> UNVERIFIED)
#   - at least one signature found, OR every signature is null with a note
#   - a cross_reference report is present (ok/cached/unreachable/disabled)
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
ABI="${1:-x86_64}"
LIB="${ROOT}/recon/tmp/lib/${ABI}/libroblox.so"
DUMPER="${ROOT}/build/src/offsets/dump_offsets"
VERSIONS="${ROOT}/versions"
CACHE="${ROOT}/recon/rbxoffsets_cache"
LATEST_DIR="${ROOT}/recon/offsets"

if [ ! -f "${LIB}" ]; then
    echo "error: missing ${LIB} (extract the APK first, see recon/)" >&2
    exit 1
fi
if [ ! -x "${DUMPER}" ]; then
    echo "error: missing ${DUMPER}; run scripts/build.sh first" >&2
    exit 1
fi

mkdir -p "${VERSIONS}" "${CACHE}" "${LATEST_DIR}"

echo "== dump_offsets (${ABI}) =="
"${DUMPER}" --lib "${LIB}" --out "${VERSIONS}" --cache "${CACHE}"

SHA="$(sha256sum "${LIB}" | awk '{print $1}')"
MANIFEST="${VERSIONS}/${SHA}.json"

if [ ! -f "${MANIFEST}" ]; then
    echo "error: expected manifest ${MANIFEST} was not written" >&2
    exit 1
fi

# Refresh the convenience symlink.
ln -sfn "../../versions/${SHA}.json" "${LATEST_DIR}/latest.json"
echo "== symlink: recon/offsets/latest.json -> versions/${SHA}.json =="

# ---- gate validation ----
python3 - "${MANIFEST}" <<'PY'
import json, sys

path = sys.argv[1]
with open(path, "r", encoding="utf-8") as f:
    m = json.load(f)

errors = []
REQUIRED = [
    "fflags", "fstates", "fvers", "dyninit2", "dyninit3",
    "dyninit5", "dyninit6", "cls_meta", "mem_meta", "pb_defaults",
]

markers = m.get("markers", {})
for fam in REQUIRED:
    e = markers.get(fam)
    if not e or not e.get("found"):
        errors.append(f"marker {fam}: not found")
        continue
    if e.get("start") is None or e.get("stop") is None or e.get("size") is None:
        errors.append(f"marker {fam}: missing start/stop/size")
        continue
    if e["size"] < 0:
        errors.append(f"marker {fam}: negative size")
    if e["size"] == 0 and not e.get("unverified"):
        errors.append(f"marker {fam}: empty but not marked unverified")

sigs = m.get("signatures", {})
any_found = any(v is not None for v in sigs.values())
if not any_found:
    # Allowed only if every attempted signature is null AND has a note.
    unverified = set(m.get("unverified", []))
    for name, v in sigs.items():
        if v is None and name not in unverified:
            errors.append(f"signature {name}: null but not listed in unverified[]")

if "cross_reference" not in m:
    errors.append("cross_reference: absent")
else:
    st = m["cross_reference"].get("status")
    if st not in ("ok", "cached", "unreachable", "disabled"):
        errors.append(f"cross_reference: unexpected status {st!r}")

if errors:
    print("PHASE 2a GATE: FAIL")
    for e in errors:
        print("  - " + e)
    sys.exit(1)

nz = sum(1 for f in REQUIRED if markers[f].get("size", 0) > 0)
print(f"PHASE 2a GATE: PASS  ({nz}/10 non-empty markers, "
      f"{sum(1 for v in sigs.values() if v is not None)}/{len(sigs)} signatures found, "
      f"cross-ref={m['cross_reference'].get('status')})")
PY
