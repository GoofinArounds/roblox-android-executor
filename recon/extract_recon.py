#!/usr/bin/env python3
"""Roblox Android APK reconnaissance extractor (Phase 0 deliverable).

Unpacks a Roblox Android APK, enumerates its native library dependency
chain, captures exported dynamic symbols of interest, parses the binary
AndroidManifest.xml, resolves the Roblox build hash, and emits
owner/collision/summary data.

Usage:
    python3 recon/extract_recon.py --apk /path/to/Roblox.apk --out-dir recon/output
    python3 recon/extract_recon.py --apk /path/to/Roblox.apk --full --out-dir recon/output
    python3 recon/extract_recon.py --self-test
"""

from __future__ import annotations

import argparse
import base64
import hashlib
import json
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import urllib.request
import zipfile
from pathlib import Path

SYMBOLS_OF_INTEREST: list[str] = [
    "JNI_OnLoad",
    "Java_com_roblox_",
]

RBOX_OFFSETS_URL = "https://www.rbxoffsets.com/api/v1/android/offsets"

ABI_LIB_RE = re.compile(r"^lib/([^/]+)/(.+\.so.*)$")

JNI_ONLOAD_SYMBOL = "JNI_OnLoad"
JAVA_ROBLOX_PREFIX = "Java_com_roblox_"
START_LSRBX_PATTERN = "__start_ls_rbx"
STOP_LSRBX_PATTERN = "__stop_ls_rbx"

RES_XML_TYPE = 0x0003
RES_STRING_POOL_TYPE = 0x0001
RES_XML_START_NAMESPACE_TYPE = 0x0100
RES_XML_END_NAMESPACE_TYPE = 0x0101
RES_XML_START_ELEMENT_TYPE = 0x0102
RES_XML_END_ELEMENT_TYPE = 0x0103
RES_XML_CDATA_TYPE = 0x0104
RES_XML_RESOURCE_MAP_TYPE = 0x0180

ATTR_VALUE_TYPE_STRING = 0x03
ATTR_VALUE_TYPE_INT_DEC = 0x10
ATTR_VALUE_TYPE_INT_HEX = 0x11
UTF8_FLAG = 1 << 8

MANIFEST_ENTRY = "AndroidManifest.xml"


def run_capture(cmd: list[str]) -> str:
    """Run a subprocess and return stdout, or empty string on failure."""
    try:
        proc = subprocess.run(cmd, capture_output=True, text=True, check=False)
    except (FileNotFoundError, OSError):
        return ""
    if proc.returncode != 0:
        return ""
    return proc.stdout


def sha256_of(path: Path) -> str:
    digest = hashlib.sha256()
    with open(path, "rb") as handle:
        for chunk in iter(lambda: handle.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def elf_needed(path: Path) -> list[str]:
    out = run_capture(["readelf", "-d", str(path)])
    return re.findall(r"\(NEEDED\).*\[(.+?)\]", out)


def elf_exports(path: Path) -> list[str]:
    out = run_capture(["nm", "-D", "--defined-only", str(path)])
    names: list[str] = []
    for line in out.splitlines():
        parts = line.split()
        if len(parts) >= 2 and re.fullmatch(r"[0-9a-fA-F]+", parts[0]):
            names.append(parts[-1])
    return names


# ---------------------------------------------------------------------------
# Minimal AXML (binary Android XML) parser.
#
# Chunk format reference (androguard axml / AOSP ResourceTypes.h):
#   ResChunk_header: type (uint16), headerSize (uint16), size (uint32)
#   RES_XML_TYPE = 0x0003 (container holding the string pool + XML chunks)
#   RES_STRING_POOL_TYPE = 0x0001, chunk headerSize = 28 (chunk header 8 + fields)
#   RES_XML_START_ELEMENT_TYPE = 0x0102, chunk headerSize = 16
#       content: namespaceUri (u32), name (u32), atStart/atSize (u16/u16),
#                attributeCount (u32, high half = id-1, low half = count),
#                classAttribute (u32, high half = style-1, low half = class-1)
#   RES_XML_END_ELEMENT_TYPE = 0x0103, content: namespaceUri (u32), name (u32)
#   Attribute entries are 5 x uint32: ns, name, valueString/index, valueType, valueData
#   String pool: stringCount, styleCount, flags, stringsStart, stylesStart,
#                offsets[stringCount], char data (UTF-8 if flags & 0x100, else UTF-16)
# ---------------------------------------------------------------------------


def _axml_u16(data: bytes, off: int) -> int:
    return int.from_bytes(data[off:off + 2], "little")


def _axml_u32(data: bytes, off: int) -> int:
    return int.from_bytes(data[off:off + 4], "little")


def _axml_read_length(charbuf: bytes, offset: int, width: int) -> tuple[int, int]:
    """Return (length, bytes_consumed) for a string at `offset`."""
    if width == 1:
        b1 = charbuf[offset] if offset < len(charbuf) else 0
        b2 = charbuf[offset + 1] if offset + 1 < len(charbuf) else 0
        if b1 & 0x80:
            return ((b1 & 0x7F) << 8) | b2, 2
        return b1, 1
    b1 = int.from_bytes(charbuf[offset:offset + 2], "little")
    b2 = int.from_bytes(charbuf[offset + 2:offset + 4], "little")
    if b1 & 0x8000:
        return ((b1 & 0x7FFF) << 16) | b2, 4
    return b1, 2


def _axml_read_string(charbuf: bytes, offset: int, utf16: bool) -> str:
    if utf16:
        length, skip = _axml_read_length(charbuf, offset, 2)
        nbytes = length * 2
        raw = charbuf[offset + skip:offset + skip + nbytes]
        return raw.decode("utf-16-le", "replace")
    # UTF-8 layout: [utf16_char_len varint][utf8_byte_len varint][utf8 bytes][0x00]
    str_len, skip = _axml_read_length(charbuf, offset, 1)
    byte_len, skip2 = _axml_read_length(charbuf, offset + skip, 1)
    raw = charbuf[offset + skip + skip2:offset + skip + skip2 + byte_len]
    return raw.decode("utf-8", "replace")


def _axml_string_pool(data: bytes, chunk_start: int) -> list[str]:
    string_count = _axml_u32(data, chunk_start + 8)
    style_count = _axml_u32(data, chunk_start + 12)
    flags = _axml_u32(data, chunk_start + 16)
    strings_start = _axml_u32(data, chunk_start + 20)
    chunk_size = _axml_u32(data, chunk_start + 4)
    utf16 = not bool(flags & UTF8_FLAG)
    offsets_start = chunk_start + 28
    string_offsets = [
        _axml_u32(data, offsets_start + 4 * i) for i in range(string_count)
    ]
    charbuf_start = offsets_start + 4 * (string_count + style_count)
    charbuf = data[charbuf_start:charbuf_start + (chunk_size - strings_start)]
    strings: list[str] = []
    for i in range(string_count):
        try:
            strings.append(_axml_read_string(charbuf, string_offsets[i], utf16))
        except Exception:
            strings.append("")
    return strings


def parse_android_manifest(data: bytes) -> dict:
    """Parse a binary AndroidManifest.xml (AXML) and return version fields.

    Returns {"version_name": str | None, "version_code": int | None}.
    """
    result: dict = {"version_name": None, "version_code": None}
    if len(data) < 8:
        return result

    pos = 8
    pool_start = -1
    pool_size = 0
    for _ in range(8):
        c_type = _axml_u16(data, pos)
        c_size = _axml_u32(data, pos + 4)
        if c_type == RES_STRING_POOL_TYPE:
            pool_start = pos
            pool_size = c_size
            break
        pos += c_size
    if pool_start < 0:
        return result

    strings = _axml_string_pool(data, pool_start)
    xml_pos = pool_start + pool_size
    end_limit = _axml_u32(data, 4)
    elements: list[tuple[int, list[list[int]]]] = []
    p = xml_pos
    while p + 8 <= end_limit and p + _axml_u16(data, p + 2) <= len(data):
        c_type = _axml_u16(data, p)
        c_header = _axml_u16(data, p + 2)
        c_size = _axml_u32(data, p + 4)
        content = p + c_header
        if c_type == RES_XML_START_ELEMENT_TYPE:
            ns_id = _axml_u32(data, content)
            name_id = _axml_u32(data, content + 4)
            attribute_count = _axml_u32(data, content + 12)
            class_attribute = _axml_u32(data, content + 16)
            count = attribute_count & 0xFFFF
            attrs: list[list[int]] = []
            base = content + 20
            for i in range(count):
                fields: list[int] = []
                for j in range(5):
                    fields.append(_axml_u32(data, base + 20 * i + 4 * j))
                attrs.append(fields)
            elements.append((name_id, attrs))
            p = p + c_size
        elif c_type == RES_XML_END_ELEMENT_TYPE:
            break
        elif c_type in (
            RES_XML_START_NAMESPACE_TYPE,
            RES_XML_END_NAMESPACE_TYPE,
            RES_XML_CDATA_TYPE,
            RES_XML_RESOURCE_MAP_TYPE,
        ):
            p = p + c_size
        else:
            break

    version_name: str | None = None
    version_code: int | None = None
    for name_id, attrs in elements:
        tag = strings[name_id] if 0 <= name_id < len(strings) else ""
        if tag != "manifest":
            continue
        for f in attrs:
            ns_id, attr_name_id, value_idx, raw_type, value_data = f
            attr_type = raw_type >> 24
            attr_name = strings[attr_name_id] if 0 <= attr_name_id < len(strings) else ""
            short = attr_name.split(":", 1)[1] if ":" in attr_name else attr_name
            if short == "versionName" and version_name is None and attr_type == ATTR_VALUE_TYPE_STRING:
                version_name = strings[value_idx] if 0 <= value_idx < len(strings) else None
            if short == "versionCode" and version_code is None and attr_type in (ATTR_VALUE_TYPE_INT_DEC, ATTR_VALUE_TYPE_INT_HEX):
                version_code = value_data if attr_type == ATTR_VALUE_TYPE_INT_DEC else int(str(value_data), 16)

    result["version_name"] = version_name
    result["version_code"] = version_code
    return result


def fetch_rbx_build_hash(version_name: str | None) -> str | None:
    """Best-effort lookup of the Roblox build hash for a manifest version name."""
    if not version_name:
        return None
    candidates: list[str] = []

    def walk(node: object) -> None:
        if isinstance(node, dict):
            v = (
                node.get("version")
                or node.get("version_name")
                or node.get("rbx_build_id")
                or node.get("build_id")
                or node.get("hash")
            )
            if isinstance(v, str) and v:
                candidates.append(v)
            for child in node.values():
                walk(child)
        elif isinstance(node, list):
            for child in node:
                walk(child)

    try:
        with urllib.request.urlopen(RBOX_OFFSETS_URL, timeout=15) as resp:
            payload = json.loads(resp.read().decode("utf-8"))
        walk(payload)
    except Exception:
        return None

    for candidate in candidates:
        if candidate == version_name or candidate.split("-")[-1] == version_name:
            return candidate
    return None


# ---------------------------------------------------------------------------
# Inventory assembly
# ---------------------------------------------------------------------------


def analyze_lib(path: Path, abi: str, mode: str) -> dict:
    exports = elf_exports(path)
    lib: dict = {
        "abi": abi,
        "soname": path.name.split(".", 1)[0],
        "file_name": path.name,
        "needed": elf_needed(path),
        "sha256": sha256_of(path),
        "size_bytes": path.stat().st_size,
        "export_count": len(exports),
        "exports_of_interest": [
            e for e in exports
            if any(e == s or e.startswith(s) for s in SYMBOLS_OF_INTEREST)
        ],
    }
    if mode == "full":
        lib["exports"] = exports
    return lib


def compute_symbol_owners(libs: list[dict]) -> dict:
    jni_owners: set[str] = set()
    java_owners: set[str] = set()
    start_owners: set[str] = set()
    stop_owners: set[str] = set()
    for lib in libs:
        exports = lib.get("exports", [])
        if any(e.split("@", 1)[0] == JNI_ONLOAD_SYMBOL for e in exports):
            jni_owners.add(lib["file_name"])
        if any(e.startswith(JAVA_ROBLOX_PREFIX) for e in exports):
            java_owners.add(lib["file_name"])
        if any(e.split("@", 1)[0].startswith(START_LSRBX_PATTERN) for e in exports):
            start_owners.add(lib["file_name"])
        if any(e.split("@", 1)[0].startswith(STOP_LSRBX_PATTERN) for e in exports):
            stop_owners.add(lib["file_name"])
    return {
        "jni_on_load_owners": sorted(jni_owners),
        "java_com_roblox_owners": sorted(java_owners),
        "start_ls_rbx_owners": sorted(start_owners),
        "stop_ls_rbx_owners": sorted(stop_owners),
    }


def compute_symbol_collisions(libs: list[dict]) -> list[str]:
    seen: dict[str, set[str]] = {}
    for lib in libs:
        for exp in lib.get("exports", []):
            bare = exp.split("@", 1)[0]
            if bare.startswith("JNI_") or bare.startswith("__start_") or bare.startswith("__stop_"):
                continue
            if bare.startswith("_Z"):
                continue
            if bare.startswith("_"):
                continue
            if bare.startswith(JAVA_ROBLOX_PREFIX):
                continue
            if not bare:
                continue
            seen.setdefault(bare, set()).add(lib["file_name"])
    return sorted(name for name, files in seen.items() if len(files) > 1)


def build_inventory(
    apk: Path,
    extract_root: Path,
    mode: str,
    rbx_hash_override: str | None,
) -> dict:
    inventory: dict = {
        "apk": str(apk),
        "sdk": {"abis": []},
        "manifest_version_name": None,
        "manifest_version_code": None,
        "build_hash": None,
        "rbx_build_hash": None,
        "native_libraries": [],
        "symbols_of_interest": {
            "jni_on_load_owners": [],
            "java_com_roblox_owners": [],
            "start_ls_rbx_owners": [],
            "stop_ls_rbx_owners": [],
        },
        "symbol_collisions": [],
    }

    manifest_data: bytes | None = None
    abi_map: dict[str, set[str]] = {}
    with zipfile.ZipFile(apk, "r") as zf:
        for info in zf.infolist():
            if info.filename == MANIFEST_ENTRY:
                manifest_data = zf.read(info)
            if ABI_LIB_RE.match(info.filename):
                abi = ABI_LIB_RE.match(info.filename).group(1)
                abi_map.setdefault(abi, set()).add(info.filename)
        inventory["sdk"]["abis"] = sorted(abi_map)

        full_libs: list[dict] = []
        for abi in sorted(abi_map):
            for name in sorted(abi_map[abi]):
                zf.extract(name, extract_root)
                lib_path = extract_root / name
                full_lib = {
                    "abi": abi,
                    "soname": lib_path.name.split(".", 1)[0],
                    "file_name": lib_path.name,
                    "needed": elf_needed(lib_path),
                    "exports": elf_exports(lib_path),
                    "sha256": sha256_of(lib_path),
                    "size_bytes": lib_path.stat().st_size,
                }
                full_libs.append(full_lib)
                entry = analyze_lib(lib_path, abi, mode)
                entry.pop("exports", None)
                entry["abi"] = full_lib["abi"]
                entry["soname"] = full_lib["soname"]
                entry["file_name"] = full_lib["file_name"]
                entry["needed"] = full_lib["needed"]
                entry["sha256"] = full_lib["sha256"]
                entry["size_bytes"] = full_lib["size_bytes"]
                entry["export_count"] = len(full_lib["exports"])
                entry["exports_of_interest"] = [
                    e for e in full_lib["exports"]
                    if any(e == s or e.startswith(s) for s in SYMBOLS_OF_INTEREST)
                ]
                if mode == "full":
                    entry["exports"] = full_lib["exports"]
                inventory["native_libraries"].append(entry)

    parsed = parse_android_manifest(manifest_data) if manifest_data is not None else {"version_name": None, "version_code": None}
    inventory["manifest_version_name"] = parsed["version_name"]
    inventory["manifest_version_code"] = parsed["version_code"]

    if rbx_hash_override is not None:
        inventory["rbx_build_hash"] = rbx_hash_override
    else:
        inventory["rbx_build_hash"] = fetch_rbx_build_hash(inventory["manifest_version_name"])
    inventory["build_hash"] = inventory["rbx_build_hash"]

    inventory["symbols_of_interest"] = compute_symbol_owners(full_libs)
    inventory["symbol_collisions"] = compute_symbol_collisions(full_libs)

    return inventory


# ---------------------------------------------------------------------------
# Self-test
# ---------------------------------------------------------------------------


def _build_synthetic_manifest(
    version_name: str,
    version_code: int,
    use_utf8: bool = True,
    use_resource_map: bool = False,
) -> bytes:
    """Build a minimal valid binary AndroidManifest.xml (AXML).

    Layout: RES_XML container (type 0x0003, headerSize 8) holding a string
    pool chunk (type 0x0001, headerSize 28), optionally a resource map chunk
    (type 0x0180), and one <manifest> start/end pair.

    String entries: UTF-8 -> [utf16_char_len][utf8_byte_len][utf8 bytes][0x00];
    UTF-16 -> [u16 char_len][utf16 bytes][u16 null].
    """
    strings = ["", "manifest", "versionName", "versionCode", version_name]
    string_count = len(strings)
    offsets: list[int] = []
    pos = 0
    charbuf = bytearray()
    for s in strings:
        b = s.encode("utf-8")
        offsets.append(pos)
        if use_utf8:
            charbuf.append(len(s))
            charbuf.append(len(b))
            charbuf += b
            charbuf.append(0)
            pos += len(b) + 3
        else:
            charbuf += struct.pack("<H", len(s))
            charbuf += s.encode("utf-16-le")
            charbuf += b"\x00\x00"
            pos += 2 * len(s) + 4
    offsets_bytes = struct.pack(f"<{string_count}I", *offsets)
    strings_start = 28 + 4 * (string_count + 0)
    flags = UTF8_FLAG if use_utf8 else 0
    pool_size = 28 + len(offsets_bytes) + len(charbuf)
    string_pool_chunk = (
        struct.pack("<HHI", 0x0001, 28, pool_size)
        + struct.pack("<IIIII", string_count, 0, flags, strings_start, 0)
        + offsets_bytes
        + bytes(charbuf)
    )

    version_str_idx = 4
    version_name_attr = struct.pack("<IIIII", 0xFFFFFFFF, 2, version_str_idx, ATTR_VALUE_TYPE_STRING << 24, version_str_idx)
    version_code_attr = struct.pack("<IIIII", 0xFFFFFFFF, 3, 0, ATTR_VALUE_TYPE_INT_DEC << 24, version_code)
    start_body = struct.pack("<IIHHII", 0xFFFFFFFF, 1, 0, 20, (0 << 16) | 2, 0) + version_name_attr + version_code_attr
    start_size = 16 + len(start_body)
    start_chunk = struct.pack("<HHI", 0x0102, 16, start_size) + b"\x00" * 8 + start_body
    end_body = struct.pack("<II", 0xFFFFFFFF, 1)
    end_size = 16 + len(end_body)
    end_chunk = struct.pack("<HHI", 0x0103, 16, end_size) + b"\x00" * 8 + end_body

    container_body = string_pool_chunk
    if use_resource_map:
        container_body += struct.pack("<HHI", RES_XML_RESOURCE_MAP_TYPE, 8, 12) + struct.pack("<I", 0x7F040001)
    container_body += start_chunk + end_chunk
    container_size = 8 + len(container_body)
    return struct.pack("<HHI", 0x0003, 8, container_size) + container_body


def test_manifest_utf8_with_resource_map() -> bool:
    """UTF-8 string entries (two varints) + resource map chunk -> version fields."""
    data = _build_synthetic_manifest("2.748.1527", 22294, use_utf8=True, use_resource_map=True)
    parsed = parse_android_manifest(data)
    return parsed.get("version_name") == "2.748.1527" and parsed.get("version_code") == 22294


def test_manifest_utf16_no_resource_map() -> bool:
    """UTF-16 string entries, no resource map -> version fields."""
    data = _build_synthetic_manifest("2.748.1527", 22294, use_utf8=False, use_resource_map=False)
    parsed = parse_android_manifest(data)
    return parsed.get("version_name") == "2.748.1527" and parsed.get("version_code") == 22294


def test_manifest_known_good_fixture() -> bool:
    """Parse a real-world known-good AXML manifest from a committed fixture."""
    fixture_path = Path(__file__).resolve().parent / "fixtures" / "android_manifest_known_good.b64"
    if not fixture_path.is_file():
        return False
    blob = base64.b64decode(fixture_path.read_text(encoding="utf-8").strip())
    parsed = parse_android_manifest(blob)
    return parsed.get("version_name") is not None and parsed.get("version_code") is not None


def run_self_test() -> bool:
    if not test_manifest_utf8_with_resource_map():
        return False
    if not test_manifest_utf16_no_resource_map():
        return False
    if not test_manifest_known_good_fixture():
        return False
    with tempfile.TemporaryDirectory(prefix="rbx-selftest-") as tmp:
        tmp_path = Path(tmp)
        source_path = tmp_path / "fake.c"
        so_path = tmp_path / "libroblox.so"
        zip_path = tmp_path / "synthetic.apk"
        source_path.write_text(
            "void JNI_OnLoad() {}\nvoid Java_com_roblox_fake_Init() {}\n",
            encoding="utf-8",
        )
        compile_result = subprocess.run(
            ["gcc", "-shared", "-fPIC", "-o", str(so_path), str(source_path)],
            capture_output=True,
            text=True,
            check=False,
        )
        if compile_result.returncode != 0:
            return False
        manifest_bytes = _build_synthetic_manifest("2.748.1527", 22294)
        with zipfile.ZipFile(zip_path, "w") as zf:
            zf.write(so_path, arcname="lib/arm64-v8a/libroblox.so")
            zf.writestr("AndroidManifest.xml", manifest_bytes)

        inventory = build_inventory(zip_path, tmp_path, "summary", "deadbeefcafe")
        if inventory["manifest_version_name"] != "2.748.1527":
            return False
        if inventory["manifest_version_code"] != 22294:
            return False
        if inventory["rbx_build_hash"] != "deadbeefcafe":
            return False
        owners = inventory["symbols_of_interest"]
        if owners["jni_on_load_owners"] != ["libroblox.so"]:
            return False
        if owners["java_com_roblox_owners"] != ["libroblox.so"]:
            return False
        if owners["start_ls_rbx_owners"] != []:
            return False
        if owners["stop_ls_rbx_owners"] != []:
            return False
        if inventory["symbol_collisions"] != []:
            return False
        lib0 = inventory["native_libraries"][0]
        if lib0["export_count"] < 2:
            return False
        if "exports" in lib0:
            return False
        if "JNI_OnLoad" not in lib0["exports_of_interest"]:
            return False
        if not any(
            e.startswith("Java_com_roblox_") for e in lib0["exports_of_interest"]
        ):
            return False
        return True


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Roblox Android APK recon extractor.")
    parser.add_argument("--apk", default=None, help="Path to the Roblox Android APK.")
    parser.add_argument("--out-dir", default="recon/output")
    parser.add_argument("--extract-dir", default=None)
    parser.add_argument("--self-test", action="store_true", help="Run the synthetic recon self-test.")
    parser.add_argument("--full", action="store_true", help="Emit full export lists (default: --summary).")
    parser.add_argument("--rbx-hash", default=None, help="Override the Roblox build hash (rbx_build_hash).")
    args = parser.parse_args(argv)

    if args.self_test:
        return 0 if run_self_test() else 1

    if not args.apk:
        print("error: --apk is required unless --self-test is used.", file=sys.stderr)
        return 2
    apk = Path(args.apk).resolve()
    if not apk.is_file():
        print(f"error: APK not found: {apk}", file=sys.stderr)
        return 2

    own_temp = args.extract_dir is None
    extract_root = (
        Path(args.extract_dir).resolve()
        if args.extract_dir
        else Path(tempfile.mkdtemp(prefix="rbx-recon-"))
    )
    try:
        extract_root.mkdir(parents=True, exist_ok=True)
        inventory = build_inventory(
            apk,
            extract_root,
            "full" if args.full else "summary",
            args.rbx_hash,
        )
    finally:
        if own_temp:
            shutil.rmtree(extract_root, ignore_errors=True)

    out_dir = Path(args.out_dir)
    out_dir.mkdir(parents=True, exist_ok=True)
    out_file = out_dir / "inventory.json"
    out_file.write_text(json.dumps(inventory, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(inventory, indent=2))
    return 0


if __name__ == "__main__":
    sys.exit(main())
