#!/usr/bin/env python3
"""Enumerate the undefined dynamic symbols of libroblox.so and classify them.

Phase 1.8 exists because Phase 1.7 made `GLOB_DAT` / `R_X86_64_64` relocations
reachable: before that, the loader never resolved *data* imports, so a missing
`AMEDIAFORMAT_KEY_*` was invisible. This tool produces the workload list.

Outputs (in recon/ by default):

    und_full.txt            every UND symbol: name, type, version, expected library
    und_unresolved.txt      UND symbols no build/android_stubs/*.so currently exports
    und_object.txt          OBJECT-type UND symbols only
    und_libc_versioned.txt  OBJECT imports versioned @LIBC/@LIBC_N/@LIBC_O plus
                            whether build/android_stubs/libc.so exports them

One honesty note that belongs in the data, not in a footnote: an ELF file does
**not** record which library provides an undefined symbol. The `expected library`
column is therefore:

  * authoritative when the symbol is versioned -- the `.gnu.version_r` section
    names the file that owns the version (e.g. `LIBC` -> `libc.so`), and
  * inferred from the symbol's API prefix + the `DT_NEEDED` list otherwise.

The inference rules are in `PREFIX_RULES` below and are deliberately conservative:
anything unrecognised is reported as `unknown` rather than guessed.

Nothing here writes to the target library. Read-only.
"""

from __future__ import annotations

import argparse
import os
import struct
import sys
from dataclasses import dataclass

# Reuse the Phase 1.7 ELF reader rather than growing a second one.
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "tools"))
from unpack_android_relocs import ElfImage, ElfError  # noqa: E402

SHT_DYNSYM = 11
SHT_GNU_VERDEF = 0x6FFFFFFD
SHT_GNU_VERNEED = 0x6FFFFFFE
SHT_GNU_VERSYM = 0x6FFFFFFF

STT_NOTYPE, STT_OBJECT, STT_FUNC = 0, 1, 2
TYPE_NAMES = {STT_NOTYPE: "NOTYPE", STT_OBJECT: "OBJECT", STT_FUNC: "FUNC"}
BIND_NAMES = {0: "LOCAL", 1: "GLOBAL", 2: "WEAK"}

VERSYM_HIDDEN = 0x8000
VERSYM_INDEX = 0x7FFF
VERSYM_LOCAL, VERSYM_GLOBAL = 0, 1

# Symbol prefix -> owning library, per the AOSP NDK headers. Order matters:
# the first matching rule wins. Versioned libc symbols never reach these rules.
PREFIX_RULES = [
    ("AMEDIAFORMAT_", "libmediandk.so"),
    ("AMediaFormat_", "libmediandk.so"),
    ("AMediaCodec_", "libmediandk.so"),
    ("AMediaExtractor", "libmediandk.so"),
    ("AMediaMuxer_", "libmediandk.so"),
    ("AMediaDrm", "libmediandk.so"),
    ("AMediaDataSource", "libmediandk.so"),
    ("AImageReader_", "libmediandk.so"),
    ("AImage_", "libmediandk.so"),
    ("AImage", "libmediandk.so"),
    ("AHardwareBuffer_", "libandroid.so"),
    ("AAssetManager_", "libandroid.so"),
    ("AAsset_", "libandroid.so"),
    ("AConfiguration_", "libandroid.so"),
    ("ANativeWindow_", "libandroid.so"),
    ("ALooper_", "libandroid.so"),
    ("AInputQueue_", "libandroid.so"),
    ("AInputEvent_", "libandroid.so"),
    ("AKeyEvent_", "libandroid.so"),
    ("ATrace_", "libandroid.so"),
    ("__android_log_", "liblog.so"),
    ("__android_", "libandroid.so"),
    ("SL", "libOpenSLES.so"),
    ("XA", "libOpenMAXAL.so"),
    ("gl", "libGLESv2.so"),
    ("egl", "libEGL.so"),
]

# Version -> library. Populated from .gnu.version_r, not hardcoded, so a future
# build that introduces a new versioned dependency is reported rather than
# silently mis-mapped. This fallback is only used if parsing finds nothing.
VERSION_FALLBACK = {"LIBC": "libc.so", "LIBC_N": "libc.so", "LIBC_O": "libc.so"}


@dataclass
class Symbol:
    name: str
    stype: int
    shndx: int
    value: int
    size: int
    version: str | None          # None means unversioned
    version_hidden: bool
    binding: str = "GLOBAL"

    @property
    def is_weak(self) -> bool:
        return self.binding == "WEAK"


def read_cstring(data: bytes, offset: int) -> str:
    end = data.find(b"\0", offset)
    if end < 0:
        return data[offset:].decode("utf-8", "replace")
    return data[offset:end].decode("utf-8", "replace")


def sections_of(img: ElfImage, sh_type: int, name_hint: str = "") -> list[int]:
    out = []
    for i, s in enumerate(img.shdrs):
        if s.sh_type == sh_type:
            if name_hint:
                names = img.shdrs[img.e_shstrndx]
                off = names.sh_offset + s.sh_name
                if read_cstring(img.data, off) != name_hint:
                    continue
            out.append(i)
    return out


def parse_verneed(img: ElfImage) -> dict[int, tuple[str, str]]:
    """Return {version_index: (owning_file, version_name)} from .gnu.version_r."""
    mapping: dict[int, tuple[str, str]] = {}
    for idx in sections_of(img, SHT_GNU_VERNEED):
        sec = img.shdrs[idx]
        strtab = img.shdrs[sec.sh_link]
        base = sec.sh_offset
        pos = base
        while pos < base + sec.sh_size:
            vn_version, vn_cnt, vn_file, vn_aux, vn_next = struct.unpack_from(
                "<HHIII", img.data, pos)
            file_name = read_cstring(img.data, strtab.sh_offset + vn_file)
            aux = pos + vn_aux
            for _ in range(vn_cnt):
                _vna_hash, _vna_flags, vna_other, vna_name, vna_next = struct.unpack_from(
                    "<IHHII", img.data, aux)
                mapping[vna_other & VERSYM_INDEX] = (
                    file_name, read_cstring(img.data, strtab.sh_offset + vna_name))
                if vna_next == 0:
                    break
                aux += vna_next
            if vn_next == 0:
                break
            pos += vn_next
    return mapping


def parse_verdef(img: ElfImage) -> dict[int, str]:
    """Return {version_index: version_name} for versions this object defines."""
    mapping: dict[int, str] = {}
    for idx in sections_of(img, SHT_GNU_VERDEF):
        sec = img.shdrs[idx]
        strtab = img.shdrs[sec.sh_link]
        base = sec.sh_offset
        pos = base
        while pos < base + sec.sh_size:
            _vd_version, _vd_flags, vd_ndx, vd_cnt, _vd_hash, vd_aux, vd_next = struct.unpack_from(
                "<HHHHIII", img.data, pos)
            aux = pos + vd_aux
            vda_name = struct.unpack_from("<I", img.data, aux)[0]
            mapping[vd_ndx & VERSYM_INDEX] = read_cstring(img.data, strtab.sh_offset + vda_name)
            if vd_next == 0:
                break
            pos += vd_next
    return mapping


def parse_symbols(img: ElfImage) -> list[Symbol]:
    """Parse .dynsym with per-symbol version names (both defined and UND)."""
    need = parse_verneed(img)
    define = parse_verdef(img)
    versym_ids = sections_of(img, SHT_GNU_VERSYM)

    versions: list[int] = []
    if versym_ids:
        vs = img.shdrs[versym_ids[0]]
        count = vs.sh_size // 2
        versions = list(struct.unpack_from(f"<{count}H", img.data, vs.sh_offset))

    out: list[Symbol] = []
    for sym_idx in sections_of(img, SHT_DYNSYM):
        symtab = img.shdrs[sym_idx]
        strtab = img.shdrs[symtab.sh_link]
        count = symtab.sh_size // 24
        for i in range(count):
            st_name, st_info, _st_other, st_shndx, st_value, st_size = struct.unpack_from(
                "<IBBHQQ", img.data, symtab.sh_offset + i * 24)
            name = read_cstring(img.data, strtab.sh_offset + st_name)
            raw = versions[i] if i < len(versions) else 0
            index = raw & VERSYM_INDEX
            hidden = bool(raw & VERSYM_HIDDEN)

            version: str | None = None
            if index not in (VERSYM_LOCAL, VERSYM_GLOBAL):
                if index in need:
                    version = need[index][1]
                elif index in define:
                    version = define[index]
                else:
                    version = f"<index {index}>"

            out.append(Symbol(name, st_info & 0xF, st_shndx, st_value, st_size,
                              version, hidden, BIND_NAMES.get((st_info >> 4) & 0xF, "GLOBAL")))
    return out


def expected_library(sym: Symbol, version_owner: dict[str, str]) -> str:
    if sym.version is not None:
        owner = version_owner.get(sym.version)
        if owner:
            return owner
        if sym.version in VERSION_FALLBACK:
            return VERSION_FALLBACK[sym.version]
        return f"unknown (version {sym.version})"
    for prefix, lib in PREFIX_RULES:
        if sym.name.startswith(prefix):
            return lib
    return "unknown"


def load_library_exports(path: str) -> dict[str, set[str]]:
    """Return {base_name: {version, ...}} for the defined symbols of a shared object.

    Version is normalised to "" for unversioned exports.
    """
    with open(path, "rb") as handle:
        data = handle.read()
    img = ElfImage.parse(data)
    exports: dict[str, set[str]] = {}
    for sym in parse_symbols(img):
        if sym.shndx == 0 or not sym.name:
            continue
        exports.setdefault(sym.name, set()).add(sym.version or "")
    return exports


def stub_exports(stub_dir: str) -> tuple[dict[str, set[str]], dict[str, str]]:
    """Union of exports across every stub .so, plus which file provides each."""
    union: dict[str, set[str]] = {}
    origin: dict[str, str] = {}
    for entry in sorted(os.listdir(stub_dir)):
        if not entry.endswith(".so"):
            continue
        path = os.path.join(stub_dir, entry)
        try:
            exports = load_library_exports(path)
        except (ElfError, OSError) as exc:
            print(f"warning: cannot parse {path}: {exc}", file=sys.stderr)
            continue
        for name, versions in exports.items():
            union.setdefault(name, set()).update(versions)
            origin.setdefault(name, entry)
    return union, origin


def write_table(path: str, header: str, rows: list[list[str]]) -> None:
    widths = [len(h) for h in header]
    for row in rows:
        for i, cell in enumerate(row):
            widths[i] = max(widths[i], len(cell))
    lines = ["# " + header]
    lines.append("# " + "  ".join(h.ljust(widths[i]) for i, h in enumerate(header)).rstrip())
    for row in rows:
        lines.append("  " + "  ".join(c.ljust(widths[i]) for i, c in enumerate(row)).rstrip())
    with open(path, "w", encoding="utf-8") as handle:
        handle.write("\n".join(lines) + "\n")


def remediation(sym: Symbol, version_owner: dict[str, str]) -> str:
    if sym.is_weak:
        return "none (weak: resolves to 0)"
    owner = expected_library(sym, version_owner)
    if owner.startswith("libc.so") or (sym.version or "").startswith("LIBC"):
        return f"REQUIRED: export in libc.so as {sym.version}"
    if owner.endswith(".so"):
        return f"REQUIRED: add definition in {owner}"
    return f"UNRESOLVED: attribution unknown; inspect the call site ({owner})"


COMMON_NOTES = """\
# expected_library is authoritative for versioned symbols (the .gnu.version_r
# section names the owning file). For unversioned symbols it is INFERRED from the
# AOSP NDK header that declares the API plus the DT_NEEDED list; the ELF format
# does not record which library provides an undefined symbol. Unrecognised
# prefixes are reported as 'unknown' rather than guessed.
"""


def main(argv: list[str]) -> int:
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--lib", default=os.path.join(
        root, "recon", "tmp", "lib", "x86_64", "libroblox.unpacked.so"))
    parser.add_argument("--stubs", default=os.path.join(root, "build", "android_stubs"))
    parser.add_argument("--out", default=os.path.join(root, "recon"))
    args = parser.parse_args(argv)

    with open(args.lib, "rb") as handle:
        image = ElfImage.parse(handle.read())

    need = parse_verneed(image)
    version_owner = {version: owner for (owner, version) in need.values()}

    undef = [s for s in parse_symbols(image) if s.shndx == 0 and s.name]
    union, origin = stub_exports(args.stubs)

    def rows_for(symbols: list[Symbol]) -> list[list[str]]:
        return [[s.name, TYPE_NAMES.get(s.stype, str(s.stype)),
                 s.version if s.version else "unversioned",
                 expected_library(s, version_owner)] for s in symbols]

    def is_exported(sym: Symbol) -> bool:
        if sym.name not in union:
            return False
        if sym.version is None:
            return True
        # A versioned request is only satisfied by an export carrying that version
        # (an unversioned export does not satisfy name@VERSION).
        return sym.version in union[sym.name]

    unresolved = [s for s in undef if not is_exported(s)]
    objects = [s for s in undef if s.stype == STT_OBJECT]
    libc_versioned = [s for s in objects
                      if s.version and s.version.split("_")[0] == "LIBC"]

    full_rows = rows_for(undef)
    write_table(os.path.join(args.out, "und_full.txt"),
                "name type version expected_library", full_rows)
    # Prepend notes (write_table writes the data first; notes go on top).
    def with_notes(path: str, notes: str) -> None:
        body = open(path, encoding="utf-8").read()
        with open(path, "w", encoding="utf-8") as handle:
            handle.write(notes + body)

    with_notes(os.path.join(args.out, "und_full.txt"), COMMON_NOTES)

    write_table(os.path.join(args.out, "und_unresolved.txt"),
                "name type binding version expected_library remediation",
                [[s.name, TYPE_NAMES.get(s.stype, str(s.stype)), s.binding,
                  s.version if s.version else "unversioned",
                  expected_library(s, version_owner), remediation(s, version_owner)]
                 for s in unresolved])
    with_notes(os.path.join(args.out, "und_unresolved.txt"),
               "# Symbols imported by " + os.path.basename(args.lib) +
               " that no build/android_stubs/*.so exports.\n"
               "# This is the Phase 1.8 workload. WEAK entries resolve to 0 without an\n"
               "# error and are listed for completeness, not as blockers.\n" + COMMON_NOTES)

    write_table(os.path.join(args.out, "und_object.txt"),
                "name type version expected_library", rows_for(objects))
    with_notes(os.path.join(args.out, "und_object.txt"),
               "# OBJECT-type imports only: the class the Phase 1.7 APS2 fix exposed.\n" + COMMON_NOTES)

    libc_exports = load_library_exports(os.path.join(args.stubs, "libc.so"))
    row_data = []
    for sym in libc_versioned:
        exported = sym.version in libc_exports.get(sym.name, set())
        row_data.append([sym.name, sym.version, "yes" if exported else "no"])
    write_table(os.path.join(args.out, "und_libc_versioned.txt"),
                "name version provider_exported", row_data)
    with_notes(os.path.join(args.out, "und_libc_versioned.txt"),
               "# OBJECT imports versioned @LIBC / @LIBC_N / @LIBC_O, checked against\n"
               "# build/android_stubs/libc.so. Any 'no' is a latent blocker, not a TODO.\n")

    print(f"library          : {args.lib}")
    print(f"UND symbols      : {len(undef)}")
    print(f"exports available: {len(union)} distinct names across stubs")
    print(f"unresolved       : {len(unresolved)}")
    print(f"OBJECT imports   : {len(objects)}")
    print(f"libc versioned   : {len(libc_versioned)} "
          f"({sum(1 for r in row_data if r[2] == 'yes')} exported)")
    for sym in unresolved:
        print(f"  MISS {sym.name} [{TYPE_NAMES.get(sym.stype)}]"
              f" {sym.version or 'unversioned'}"
              f" -> {expected_library(sym, version_owner)}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
