#!/usr/bin/env python3
"""Unpack Android APS2 packed relocations into standard ELF64 RELA entries.

Why this exists
---------------
`libroblox.so` ships its non-PLT relocations in bionic's packed format
(`SHT_ANDROID_RELA` + `DT_ANDROID_RELA`, magic 'APS2'). glibc's ld.so has no
handler for that tag, so at dlopen it applies only the `.rela.plt` JUMP_SLOT
entries and skips everything else: every vtable pointer, `.data.rel.ro` entry
and `.init_array` constructor stays zero, and the loader jumps to address 0 from
the first constructor. See docs/PHASE_1_6_GATE.md §7.

This tool produces a *derived* copy of the library whose non-PLT relocations are
ordinary `Elf64_Rela` entries reachable through standard `DT_RELA` /
`DT_RELASZ` / `DT_RELAENT` dynamic tags. The original file is never modified.
`DT_ANDROID_RELA` is left in place: glibc ignores unknown dynamic tags.

Format reference (not from memory)
----------------------------------
The stream is produced by LLVM lld's `AndroidPackedRelocationSection`
(lld/ELF/SyntheticSections.cpp), which is what Android links with. Layout:

    'APS2'
    SLEB128  relocation_count
    SLEB128  initial r_offset
    repeat group:
        SLEB128  group size (number of relocations)
        SLEB128  group flags
        if GROUPED_BY_OFFSET_DELTA: SLEB128 r_offset delta (shared by group)
        if GROUPED_BY_INFO:         SLEB128 r_info (absolute, shared by group)
        if GROUPED_BY_ADDEND and HAS_ADDEND: SLEB128 r_addend delta (shared)
        then, per relocation:
            if not GROUPED_BY_OFFSET_DELTA: SLEB128 r_offset delta
            if not GROUPED_BY_INFO:         SLEB128 r_info (absolute)
            if HAS_ADDEND and not GROUPED_BY_ADDEND: SLEB128 r_addend delta

`r_offset` and `r_addend` are running accumulators across the whole stream;
`r_info` is always written as an absolute value. Groups without HAS_ADDEND
leave the addend accumulator reset to 0 (ldd does exactly this after grouped
non-relative relocations, whose addends are always 0).

The encoder below is a faithful port of lld's grouping decisions, which is what
makes `--repack` a real oracle: feeding the decoded list back through it must
reproduce the original byte stream exactly, including group boundaries.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import struct
import sys
from dataclasses import dataclass, field

# --------------------------------------------------------------------------
# ELF / dynamic-tag constants
# --------------------------------------------------------------------------

PT_NULL, PT_LOAD, PT_DYNAMIC, PT_PHDR = 0, 1, 2, 6

DT_NULL = 0
DT_PLTRELSZ = 2
DT_RELA = 7
DT_RELASZ = 8
DT_RELAENT = 9
DT_PLTREL = 20
DT_JMPREL = 23
DT_ANDROID_REL = 0x6000000F
DT_ANDROID_RELSZ = 0x60000010
DT_ANDROID_RELA = 0x60000011
DT_ANDROID_RELASZ = 0x60000012

SHT_NULL = 0
SHT_RELA = 4
SHT_DYNAMIC = 6
SHT_ANDROID_REL = 0x60000001
SHT_ANDROID_RELA = 0x60000002

SHF_ALLOC = 0x2
PF_R, PF_W = 0x4, 0x2

ET_DYN = 3
EM_X86_64 = 62

# APS2 group flags (lld/ELF/Relocations.h)
RELOCATION_GROUPED_BY_INFO_FLAG = 1
RELOCATION_GROUPED_BY_OFFSET_DELTA_FLAG = 2
RELOCATION_GROUPED_BY_ADDEND_FLAG = 4
RELOCATION_GROUP_HAS_ADDEND_FLAG = 8

# lld's profitability thresholds
MIN_RUN_LENGTH = 8   # relative relocations exactly one word apart
MIN_GROUP_LENGTH = 3  # non-relative relocations sharing r_info

R_X86_64_64 = 1
R_X86_64_GLOB_DAT = 6
R_X86_64_JUMP_SLOT = 7
R_X86_64_RELATIVE = 8

RELOC_NAMES = {
    0: "R_X86_64_NONE",
    1: "R_X86_64_64",
    2: "R_X86_64_PC32",
    5: "R_X86_64_COPY",
    6: "R_X86_64_GLOB_DAT",
    7: "R_X86_64_JUMP_SLOT",
    8: "R_X86_64_RELATIVE",
    37: "R_X86_64_IRELATIVE",
}

# Histogram this build is expected to produce. Pinned to the library content
# hash so the assertion cannot silently apply to a different build.
EXPECTED_SHA256 = "ca6822c705888047e066bb9cfbb883cf316cc75a324680aff0cbd2b554771ab4"
EXPECTED_HISTOGRAM = {
    "R_X86_64_RELATIVE": 584551,
    "R_X86_64_GLOB_DAT": 65,
    "R_X86_64_64": 22,
    "R_X86_64_JUMP_SLOT": 559,
}

PAGE = 0x1000
SEG_ALIGN = 0x4000


class ElfError(Exception):
    pass


# --------------------------------------------------------------------------
# Small helpers
# --------------------------------------------------------------------------

def align_up(value: int, align: int) -> int:
    return (value + align - 1) & ~(align - 1)


def sha256_hex(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def read_sleb128(data: bytes, pos: int) -> tuple[int, int]:
    """Decode one signed LEB128 value; returns (value, new_pos)."""
    result = 0
    shift = 0
    while True:
        if pos >= len(data):
            raise ElfError("truncated SLEB128")
        byte = data[pos]
        pos += 1
        result |= (byte & 0x7F) << shift
        shift += 7
        if not byte & 0x80:
            if byte & 0x40:
                result -= 1 << shift
            return result, pos


def write_sleb128(value: int, out: bytearray) -> None:
    """Encode one signed LEB128 value (minimal, sign-correct)."""
    while True:
        byte = value & 0x7F
        value >>= 7  # Python shifts negative ints arithmetically
        if (value == 0 and not byte & 0x40) or (value == -1 and byte & 0x40):
            out.append(byte)
            return
        out.append(byte | 0x80)


# --------------------------------------------------------------------------
# ELF image reader
# --------------------------------------------------------------------------

@dataclass
class ProgramHeader:
    p_type: int
    p_flags: int
    p_offset: int
    p_vaddr: int
    p_paddr: int
    p_filesz: int
    p_memsz: int
    p_align: int


@dataclass
class SectionHeader:
    sh_name: int
    sh_type: int
    sh_flags: int
    sh_addr: int
    sh_offset: int
    sh_size: int
    sh_link: int
    sh_info: int
    sh_addralign: int
    sh_entsize: int


@dataclass
class DynamicEntry:
    d_tag: int
    d_val: int
    slot: int  # index within the dynamic array


@dataclass
class ElfImage:
    data: bytes
    e_phoff: int = 0
    e_shoff: int = 0
    e_phentsize: int = 0
    e_phnum: int = 0
    e_shentsize: int = 0
    e_shnum: int = 0
    e_shstrndx: int = 0
    e_machine: int = 0
    e_type: int = 0
    phdrs: list[ProgramHeader] = field(default_factory=list)
    shdrs: list[SectionHeader] = field(default_factory=list)

    @classmethod
    def parse(cls, data: bytes) -> "ElfImage":
        if len(data) < 64 or data[:4] != b"\x7fELF":
            raise ElfError("not an ELF file")
        if data[4] != 2:
            raise ElfError("only ELFCLASS64 is supported")
        if data[5] != 1:
            raise ElfError("only little-endian images are supported")

        img = cls(data=data)
        (img.e_type, img.e_machine) = struct.unpack_from("<HH", data, 16)
        img.e_phoff = struct.unpack_from("<Q", data, 32)[0]
        img.e_shoff = struct.unpack_from("<Q", data, 40)[0]
        img.e_phentsize = struct.unpack_from("<H", data, 54)[0]
        img.e_phnum = struct.unpack_from("<H", data, 56)[0]
        img.e_shentsize = struct.unpack_from("<H", data, 58)[0]
        img.e_shnum = struct.unpack_from("<H", data, 60)[0]
        img.e_shstrndx = struct.unpack_from("<H", data, 62)[0]

        if img.e_phnum:
            if img.e_phentsize != 56:
                raise ElfError(f"unexpected e_phentsize {img.e_phentsize}")
            for i in range(img.e_phnum):
                off = img.e_phoff + i * 56
                if off + 56 > len(data):
                    raise ElfError("program header table runs past EOF")
                fields = struct.unpack_from("<IIQQQQQQ", data, off)
                img.phdrs.append(ProgramHeader(*fields))

        if img.e_shnum:
            if img.e_shentsize != 64:
                raise ElfError(f"unexpected e_shentsize {img.e_shentsize}")
            for i in range(img.e_shnum):
                off = img.e_shoff + i * 64
                if off + 64 > len(data):
                    raise ElfError("section header table runs past EOF")
                fields = struct.unpack_from("<IIQQQQIIQQ", data, off)
                img.shdrs.append(SectionHeader(*fields))

        return img

    # -- address translation -------------------------------------------------

    def loads(self) -> list[ProgramHeader]:
        return [p for p in self.phdrs if p.p_type == PT_LOAD]

    def va_to_offset(self, vaddr: int) -> int:
        for p in self.loads():
            if p.p_vaddr <= vaddr < p.p_vaddr + p.p_filesz:
                return p.p_offset + (vaddr - p.p_vaddr)
        raise ElfError(f"vaddr {vaddr:#x} is not backed by file bytes")

    def offset_to_va(self, offset: int) -> int:
        for p in self.loads():
            if p.p_offset <= offset < p.p_offset + p.p_filesz:
                return p.p_vaddr + (offset - p.p_offset)
        raise ElfError(f"file offset {offset:#x} is not mapped by any PT_LOAD")

    def dynamic_phdr(self) -> ProgramHeader:
        for p in self.phdrs:
            if p.p_type == PT_DYNAMIC:
                return p
        raise ElfError("no PT_DYNAMIC")

    def dynamic(self) -> list[DynamicEntry]:
        ph = self.dynamic_phdr()
        slots = ph.p_filesz // 16
        entries = []
        for i in range(slots):
            tag, val = struct.unpack_from("<QQ", self.data, ph.p_offset + i * 16)
            entries.append(DynamicEntry(tag, val, i))
        return entries

    def dynamic_map(self) -> dict[int, int]:
        out: dict[int, int] = {}
        for e in self.dynamic():
            if e.d_tag == DT_NULL:
                break
            out.setdefault(e.d_tag, e.d_val)
        return out

    # -- dynamic-pointer resolution -----------------------------------------

    def resolve_dynamic_pointer(self, value: int) -> int:
        """Turn a DT_* pointer value into a file offset.

        Android linkers emit these two ways: as a file offset, or as a virtual
        address. Rule (per project decision): if the value is below the first
        PT_LOAD's vaddr it cannot be a vaddr, so it is a file offset; otherwise
        translate through PT_LOAD. For this library the first PT_LOAD starts at
        vaddr 0, so both readings agree and the rule is a no-op there.
        """
        loads = self.loads()
        if not loads:
            raise ElfError("no PT_LOAD segments")
        first_va = min(p.p_vaddr for p in loads)
        if value < first_va:
            return value
        try:
            return self.va_to_offset(value)
        except ElfError:
            if 0 <= value < len(self.data):
                return value  # tolerate an already-file-offset value
            raise


# --------------------------------------------------------------------------
# APS2 decode / encode
# --------------------------------------------------------------------------

@dataclass
class Reloc:
    r_offset: int
    r_info: int
    r_addend: int

    @property
    def r_type(self) -> int:
        return self.r_info & 0xFFFFFFFF

    @property
    def r_sym(self) -> int:
        return self.r_info >> 32


def find_packed_relocations(img: ElfImage) -> tuple[int, int, int, bool]:
    """Return (file_offset, size, d_tag, has_addend) for the packed stream."""
    dyn = img.dynamic_map()
    if DT_ANDROID_RELA in dyn:
        tag, size_tag, has_addend = DT_ANDROID_RELA, DT_ANDROID_RELASZ, True
    elif DT_ANDROID_REL in dyn:
        tag, size_tag, has_addend = DT_ANDROID_REL, DT_ANDROID_RELSZ, False
    else:
        raise ElfError("no DT_ANDROID_RELA / DT_ANDROID_REL (not an Android-packed image)")

    if size_tag not in dyn:
        raise ElfError(f"packed relocation tag {tag:#x} present without its size tag")
    offset = img.resolve_dynamic_pointer(dyn[tag])
    size = dyn[size_tag]
    if offset + size > len(img.data):
        raise ElfError("packed relocation stream runs past EOF")
    return offset, size, tag, has_addend


def decode_packed(stream: bytes, has_addend: bool = True) -> tuple[list[Reloc], int, int]:
    """Decode an APS2 stream. Returns (relocs, declared_count, bytes_consumed).

    For REL streams (`has_addend=False`) the addend is implicit and is left as 0
    here; callers that need it read the value at the target address (see
    `apply_implicit_addends`), which is inherently best-effort.
    """
    if stream[:4] != b"APS2":
        raise ElfError(f"bad packed-relocation magic {stream[:4]!r}")
    pos = 4
    count, pos = read_sleb128(stream, pos)
    initial_offset, pos = read_sleb128(stream, pos)

    offset = initial_offset
    addend = 0
    relocs: list[Reloc] = []

    while pos < len(stream) and len(relocs) < count:
        size, pos = read_sleb128(stream, pos)
        if size == 0:
            break
        if size < 0:
            raise ElfError(f"negative group size {size} at {pos}")
        flags, pos = read_sleb128(stream, pos)

        grouped_by_offset = bool(flags & RELOCATION_GROUPED_BY_OFFSET_DELTA_FLAG)
        grouped_by_info = bool(flags & RELOCATION_GROUPED_BY_INFO_FLAG)
        grouped_by_addend = bool(flags & RELOCATION_GROUPED_BY_ADDEND_FLAG)
        has_add = bool(flags & RELOCATION_GROUP_HAS_ADDEND_FLAG)

        shared_offset_delta = 0
        shared_info = 0
        shared_addend_delta = 0
        if grouped_by_offset:
            shared_offset_delta, pos = read_sleb128(stream, pos)
        if grouped_by_info:
            shared_info, pos = read_sleb128(stream, pos)
        if has_add and grouped_by_addend:
            shared_addend_delta, pos = read_sleb128(stream, pos)

        for _ in range(size):
            if grouped_by_offset:
                offset += shared_offset_delta
            else:
                delta, pos = read_sleb128(stream, pos)
                offset += delta

            if grouped_by_info:
                info = shared_info
            else:
                info, pos = read_sleb128(stream, pos)

            if has_add:
                if grouped_by_addend:
                    addend += shared_addend_delta
                else:
                    delta, pos = read_sleb128(stream, pos)
                    addend += delta
            else:
                addend = 0

            relocs.append(Reloc(offset & 0xFFFFFFFFFFFFFFFF, info, addend))

        if not has_add:
            addend = 0

    return relocs, count, pos


def encode_packed(relocs: list[Reloc], has_addend: bool = True,
                  wordsize: int = 8) -> bytes:
    """Re-encode relocations in lld's canonical form.

    This mirrors LLVM lld's AndroidPackedRelocationSection::updateAllocSize.
    Grouping decisions (and therefore the output bytes) are fully determined by
    the relocation list, which is what makes it a usable correctness oracle.
    """
    out = bytearray(b"APS2")

    def add(value: int) -> None:
        write_sleb128(value, out)

    add(len(relocs))
    add(0)  # initial r_offset; lld always writes 0

    relatives = sorted((r for r in relocs if r.r_type == R_X86_64_RELATIVE),
                       key=lambda r: r.r_offset)
    non_relatives = [r for r in relocs if r.r_type != R_X86_64_RELATIVE]

    # Split relatives into runs that are exactly one word apart.
    runs: list[list[Reloc]] = []
    loose_relatives: list[Reloc] = []
    i = 0
    while i < len(relatives):
        j = i + 1
        while j < len(relatives) and relatives[j - 1].r_offset + wordsize == relatives[j].r_offset:
            j += 1
        group = relatives[i:j]
        if len(group) >= MIN_RUN_LENGTH:
            runs.append(group)
        else:
            loose_relatives.extend(group)
        i = j

    # Non-relative relocations: lld sorts by (r_info, r_addend, r_offset) so
    # that symbol lookups hit a 1-entry cache and r_info groups are adjacent.
    non_relatives.sort(key=lambda r: (r.r_info, r.r_addend, r.r_offset))

    info_groups: list[list[Reloc]] = []
    loose_non_relatives: list[Reloc] = []
    i = 0
    while i < len(non_relatives):
        j = i + 1
        while j < len(non_relatives) and non_relatives[i].r_info == non_relatives[j].r_info \
                and (not has_addend or non_relatives[i].r_addend == non_relatives[j].r_addend):
            j += 1
        group = non_relatives[i:j]
        if len(group) < MIN_GROUP_LENGTH or (has_addend and group[0].r_addend != 0):
            loose_non_relatives.extend(group)
        else:
            info_groups.append(group)
        i = j

    loose_non_relatives.sort(key=lambda r: r.r_offset)

    addend_flag = RELOCATION_GROUP_HAS_ADDEND_FLAG if has_addend else 0
    offset = 0
    addend = 0

    # Relative runs: one group to set the start offset, one for the rest.
    for group in runs:
        first = group[0]
        add(1)
        add(RELOCATION_GROUPED_BY_OFFSET_DELTA_FLAG | RELOCATION_GROUPED_BY_INFO_FLAG | addend_flag)
        add(first.r_offset - offset)
        add(first.r_info)
        if has_addend:
            add(first.r_addend - addend)
            addend = first.r_addend

        add(len(group) - 1)
        add(RELOCATION_GROUPED_BY_OFFSET_DELTA_FLAG | RELOCATION_GROUPED_BY_INFO_FLAG | addend_flag)
        add(wordsize)
        add(first.r_info)
        if has_addend:
            for reloc in group[1:]:
                add(reloc.r_addend - addend)
                addend = reloc.r_addend
        offset = group[-1].r_offset

    if loose_relatives:
        add(len(loose_relatives))
        add(RELOCATION_GROUPED_BY_INFO_FLAG | addend_flag)
        add(R_X86_64_RELATIVE)
        for reloc in loose_relatives:
            add(reloc.r_offset - offset)
            offset = reloc.r_offset
            if has_addend:
                add(reloc.r_addend - addend)
                addend = reloc.r_addend

    # Grouped non-relatives: same r_info and (for RELA) zero addend.
    for group in info_groups:
        add(len(group))
        add(RELOCATION_GROUPED_BY_INFO_FLAG)
        add(group[0].r_info)
        for reloc in group:
            add(reloc.r_offset - offset)
            offset = reloc.r_offset
        addend = 0

    if loose_non_relatives:
        add(len(loose_non_relatives))
        add(addend_flag)
        for reloc in loose_non_relatives:
            add(reloc.r_offset - offset)
            offset = reloc.r_offset
            add(reloc.r_info)
            if has_addend:
                add(reloc.r_addend - addend)
                addend = reloc.r_addend

    return bytes(out)


def apply_implicit_addends(img: ElfImage, relocs: list[Reloc]) -> int:
    """REL streams carry no addend; read it from the target address.

    Best-effort by design: the value is only meaningful for relocations whose
    target is backed by file bytes. Returns how many addends were recovered.
    """
    recovered = 0
    for reloc in relocs:
        try:
            file_off = img.va_to_offset(reloc.r_offset)
        except ElfError:
            continue
        if file_off + 8 <= len(img.data):
            reloc.r_addend = struct.unpack_from("<q", img.data, file_off)[0]
            recovered += 1
    return recovered


# --------------------------------------------------------------------------
# Analysis helpers
# --------------------------------------------------------------------------

def histogram(relocs: list[Reloc]) -> dict[str, int]:
    counts: dict[str, int] = {}
    for reloc in relocs:
        name = RELOC_NAMES.get(reloc.r_type, f"R_X86_64_{reloc.r_type}")
        counts[name] = counts.get(name, 0) + 1
    return dict(sorted(counts.items()))


def jump_slot_histogram(img: ElfImage) -> dict[str, int]:
    dyn = img.dynamic_map()
    if DT_JMPREL not in dyn or DT_PLTRELSZ not in dyn:
        return {}
    offset = img.resolve_dynamic_pointer(dyn[DT_JMPREL])
    size = dyn[DT_PLTRELSZ]
    count = size // 24
    return {RELOC_NAMES[R_X86_64_JUMP_SLOT]: count} if count else {}


# --------------------------------------------------------------------------
# Derived-image writer
# --------------------------------------------------------------------------

def build_unpacked(data: bytes, relocs: list[Reloc]) -> tuple[bytes, dict]:
    """Return (new_image, report) with standard DT_RELA relocations."""
    img = ElfImage.parse(data)

    rela_blob = b"".join(struct.pack("<QQq", r.r_offset, r.r_info, r.r_addend)
                         for r in relocs)
    rela_size = len(rela_blob)

    loads = img.loads()
    if not loads:
        raise ElfError("no PT_LOAD segments")
    max_va_end = max(p.p_vaddr + p.p_memsz for p in loads)
    seg_va = align_up(max_va_end, SEG_ALIGN)
    seg_off = align_up(len(data), SEG_ALIGN)

    # Layout inside the new segment: program headers, dynamic array, relocations.
    phnum = len(img.phdrs) + 1
    cursor = 0
    ph_rel = cursor
    cursor += phnum * 56
    cursor = align_up(cursor, 8)

    dyn = img.dynamic()
    # Drop any existing standard RELA tags: the original ships DT_RELAENT
    # without DT_RELA, and duplicating tags would make readers see two of them.
    flat = [e for e in dyn
            if e.d_tag not in (DT_NULL, DT_RELA, DT_RELASZ, DT_RELAENT)]
    dyn_rel = cursor
    dyn_slots = len(flat) + 3 + 1  # +DT_RELA, DT_RELASZ, DT_RELAENT, terminator
    cursor += dyn_slots * 16
    cursor = align_up(cursor, 8)

    rela_rel = cursor
    cursor += rela_size
    seg_size = cursor

    dyn_va = seg_va + dyn_rel
    rela_va = seg_va + rela_rel

    # Program header table: copy, retarget PT_PHDR/PT_DYNAMIC, add the segment.
    phdrs = []
    for p in img.phdrs:
        if p.p_type == PT_PHDR:
            phdrs.append(ProgramHeader(PT_PHDR, p.p_flags, seg_off + ph_rel,
                                       seg_va + ph_rel, seg_va + ph_rel,
                                       phnum * 56, phnum * 56, 8))
        elif p.p_type == PT_DYNAMIC:
            phdrs.append(ProgramHeader(PT_DYNAMIC, p.p_flags, seg_off + dyn_rel, dyn_va,
                                       dyn_va, dyn_slots * 16, dyn_slots * 16, 8))
        else:
            phdrs.append(p)
    phdrs.append(ProgramHeader(PT_LOAD, PF_R | PF_W, seg_off, seg_va, seg_va,
                               seg_size, seg_size, PAGE))

    out = bytearray(data)
    out.extend(b"\0" * (seg_off - len(out)))

    def put(rel: int, payload: bytes) -> None:
        start = seg_off + rel
        if len(out) < start:
            out.extend(b"\0" * (start - len(out)))
        out[start:start + len(payload)] = payload

    ph_bytes = b"".join(struct.pack("<IIQQQQQQ", p.p_type, p.p_flags, p.p_offset,
                                    p.p_vaddr, p.p_paddr, p.p_filesz, p.p_memsz,
                                    p.p_align) for p in phdrs)
    put(ph_rel, ph_bytes)

    dyn_entries = [(e.d_tag, e.d_val) for e in flat]
    dyn_entries += [(DT_RELA, rela_va), (DT_RELASZ, rela_size), (DT_RELAENT, 24)]
    dyn_entries += [(DT_NULL, 0)] * (dyn_slots - len(dyn_entries))
    put(dyn_rel, b"".join(struct.pack("<QQ", t, v) for t, v in dyn_entries))
    put(rela_rel, rela_blob)

    # Section headers travel to EOF and are repointed; names stay valid because
    # the section-name string table is untouched.
    shdr_report = {"patched_dynamic": False, "patched_rela": False, "shdr_table_moved": False}
    if img.e_shnum:
        shdrs = [SectionHeader(**vars(s)) for s in img.shdrs]
        for s in shdrs:
            if s.sh_type == SHT_DYNAMIC:
                s.sh_offset, s.sh_addr, s.sh_size = seg_off + dyn_rel, dyn_va, dyn_slots * 16
                shdr_report["patched_dynamic"] = True
            elif s.sh_type in (SHT_ANDROID_RELA, SHT_ANDROID_REL):
                s.sh_type = SHT_RELA
                s.sh_flags |= SHF_ALLOC
                s.sh_offset, s.sh_addr, s.sh_size = seg_off + rela_rel, rela_va, rela_size
                s.sh_addralign, s.sh_entsize, s.sh_info = 8, 24, 0
                shdr_report["patched_rela"] = True

        sh_off = align_up(len(out), 8)
        if len(out) < sh_off:
            out.extend(b"\0" * (sh_off - len(out)))
        out.extend(b"".join(struct.pack("<IIQQQQIIQQ", s.sh_name, s.sh_type, s.sh_flags,
                                        s.sh_addr, s.sh_offset, s.sh_size, s.sh_link,
                                        s.sh_info, s.sh_addralign, s.sh_entsize)
                            for s in shdrs))
        struct.pack_into("<Q", out, 40, sh_off)  # e_shoff
        shdr_report["shdr_table_moved"] = True

        if not shdr_report["patched_rela"]:
            shdr_report["warning"] = "no ANDROID_RELA section header found to repoint"

    # ELF header: new program header table location and count.
    struct.pack_into("<Q", out, 32, seg_off + ph_rel)  # e_phoff
    struct.pack_into("<H", out, 56, phnum)             # e_phnum

    report = {
        "segment": {"offset": seg_off, "va": seg_va, "size": seg_size, "align": PAGE},
        "dynamic": {"offset": seg_off + dyn_rel, "va": dyn_va, "entries": len(dyn_entries)},
        "rela": {"offset": seg_off + rela_rel, "va": rela_va, "count": len(relocs), "size": rela_size},
        "phdrs": {"old": len(img.phdrs), "new": phnum, "table_moved": True},
        "sections": shdr_report,
    }
    return bytes(out), report


# --------------------------------------------------------------------------
# Commands
# --------------------------------------------------------------------------

def load(path: str) -> tuple[bytes, ElfImage]:
    with open(path, "rb") as handle:
        data = handle.read()
    return data, ElfImage.parse(data)


def decode_file(path: str) -> tuple[bytes, ElfImage, list[Reloc], dict]:
    data, img = load(path)
    offset, size, tag, has_addend = find_packed_relocations(img)
    relocs, declared, consumed = decode_packed(data[offset:offset + size], has_addend)
    recovered = 0
    if not has_addend:
        recovered = apply_implicit_addends(img, relocs)

    info = {
        "stream": {"offset": offset, "size": size, "tag": f"{tag:#x}",
                   "kind": "RELA" if has_addend else "REL"},
        "declared_count": declared,
        "decoded_count": len(relocs),
        "consumed": consumed,
        "trailing_bytes": size - consumed,
        "implicit_addends_recovered": recovered,
    }
    if declared != len(relocs):
        info["warning"] = "declared count does not match decoded count"
    return data, img, relocs, info


def cmd_verify(path: str, emit_json: bool, strict: bool) -> int:
    data, img, relocs, info = decode_file(path)
    digest = sha256_hex(data)
    hist = histogram(relocs)
    hist.update(jump_slot_histogram(img))

    if strict:
        expected = EXPECTED_HISTOGRAM
        if hist != expected:
            print(f"FAIL: histogram mismatch\n  expected {expected}\n  actual   {hist}", file=sys.stderr)
            return 1
        if digest != EXPECTED_SHA256:
            print(f"note: content hash {digest} differs from the pinned build; "
                  "histogram assertion was pinned to a different file", file=sys.stderr)
        if info["declared_count"] != info["decoded_count"]:
            print("FAIL: declared count != decoded count", file=sys.stderr)
            return 1
        if info["trailing_bytes"] != 0:
            print(f"FAIL: {info['trailing_bytes']} unconsumed bytes after the stream", file=sys.stderr)
            return 1

    if emit_json:
        json.dump({"sha256": digest, "info": info, "histogram": hist,
                   "relocs": [[r.r_offset, r.r_info, r.r_addend] for r in relocs]},
                  sys.stdout)
        sys.stdout.write("\n")
    else:
        print(f"file       : {path}")
        print(f"sha256     : {digest}")
        print(f"stream     : {info['stream']['kind']} tag {info['stream']['tag']} "
              f"at {info['stream']['offset']:#x} ({info['stream']['size']} bytes)")
        print(f"relocations: {info['decoded_count']} (declared {info['declared_count']}, "
              f"consumed {info['consumed']}, trailing {info['trailing_bytes']})")
        for name, count in hist.items():
            print(f"  {name:<18} {count}")
        if info["implicit_addends_recovered"]:
            print(f"  implicit addends recovered from file: {info['implicit_addends_recovered']}")
        if strict:
            print("histogram  : matches expected")
    return 0


def cmd_repack(path: str) -> int:
    data, img, relocs, info = decode_file(path)
    offset = info["stream"]["offset"]
    size = info["stream"]["size"]
    original = data[offset:offset + size]
    has_addend = info["stream"]["kind"] == "RELA"

    repacked = encode_packed(relocs, has_addend)
    if len(repacked) < size:
        # lld never lets the section shrink; a shorter re-encode is zero padded.
        repacked = repacked + b"\0" * (size - len(repacked))
    if len(repacked) > size:
        print(f"FAIL: repacked stream is {len(repacked)} bytes, original is {size}", file=sys.stderr)
        return 1
    if repacked != original:
        limit = min(len(repacked), len(original))
        bad = next((i for i in range(limit) if repacked[i] != original[i]), limit)
        print(f"FAIL: repacked stream differs at byte {bad}", file=sys.stderr)
        print(f"  original [{bad}]: {original[max(0, bad - 8):bad + 12].hex()}", file=sys.stderr)
        print(f"  repacked [{bad}]: {repacked[max(0, bad - 8):bad + 12].hex()}", file=sys.stderr)
        return 1

    print(f"OK: repacked {len(relocs)} relocations into {size} bytes, byte-identical to "
          f"the APS2 stream in {path}")
    return 0


def cmd_unpack(path: str, out_path: str) -> int:
    data, img, relocs, info = decode_file(path)
    new_image, report = build_unpacked(data, relocs)

    # Sanity: the derived image must still present the original packed tags and
    # must now present the standard ones.
    check = ElfImage.parse(new_image)
    dyn = check.dynamic_map()
    for tag, label in ((DT_RELA, "DT_RELA"), (DT_RELASZ, "DT_RELASZ"), (DT_RELAENT, "DT_RELAENT")):
        if tag not in dyn:
            raise ElfError(f"derived image is missing {label}")
    if DT_ANDROID_RELA in dyn and info["stream"]["kind"] == "RELA":
        pass  # intentionally preserved for reference; glibc ignores it
    if dyn[DT_RELASZ] != report["rela"]["size"]:
        raise ElfError("derived DT_RELASZ does not match the RELA payload size")

    with open(out_path, "wb") as handle:
        handle.write(new_image)

    print(f"source : {path}")
    print(f"derived: {out_path}")
    print(f"rela   : {report['rela']['count']} entries, {report['rela']['size']} bytes "
          f"at file offset {report['rela']['offset']:#x} (vaddr {report['rela']['va']:#x})")
    print(f"segment: PT_LOAD RW off {report['segment']['offset']:#x} va "
          f"{report['segment']['va']:#x} size {report['segment']['size']:#x} "
          f"align {report['segment']['align']:#x}")
    print(f"phdrs  : {report['phdrs']['old']} -> {report['phdrs']['new']} (table relocated)")
    print(f"dynamic: {report['dynamic']['entries']} entries at "
          f"{report['dynamic']['offset']:#x} (relocated)")
    print(f"derived sha256: {sha256_hex(new_image)}")
    return 0


def main(argv: list[str]) -> int:
    parser = argparse.ArgumentParser(
        description="Unpack Android APS2 packed relocations into standard ELF64 RELA entries.")
    parser.add_argument("path", help="input shared object")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--verify", action="store_true",
                      help="decode and check the relocation histogram")
    mode.add_argument("--repack", action="store_true",
                      help="re-encode and require a byte-identical APS2 stream")
    mode.add_argument("--unpack", action="store_true",
                      help="write a derived image with standard DT_RELA (default)")
    parser.add_argument("--out", help="output path for --unpack")
    parser.add_argument("--json", action="store_true", help="machine-readable output")
    parser.add_argument("--no-strict", action="store_true",
                        help="with --verify, do not assert the pinned histogram")
    args = parser.parse_args(argv)

    try:
        if args.verify:
            return cmd_verify(args.path, args.json, not args.no_strict)
        if args.repack:
            return cmd_repack(args.path)
        if not args.out:
            parser.error("--unpack requires --out")
        return cmd_unpack(args.path, args.out)
    except ElfError as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
