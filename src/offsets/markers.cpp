// Phase 2a: ELF parsing + __start_/__stop_ marker extraction.
//
// Parsed directly from the ELF64 little-endian image. No libelf. The only
// thing this file knows how to do is: read headers/sections/symbols and map
// vaddrs to file offsets through PT_LOAD. That mapping is the contract the
// runtime offset consumer relies on.
#include "offsets.h"

#include <cstdio>
#include <cstring>
#include <fstream>

namespace rbx::offsets {
namespace {

constexpr uint16_t ET_DYN = 3;
constexpr uint32_t PT_LOAD = 1;
constexpr uint32_t SHT_SYMTAB = 2;
constexpr uint32_t SHT_DYNSYM = 11;

uint16_t rd16(const uint8_t* p) { return (uint16_t)(p[0] | (p[1] << 8)); }
uint32_t rd32(const uint8_t* p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}
uint64_t rd64(const uint8_t* p) {
    return (uint64_t)rd32(p) | ((uint64_t)rd32(p + 4) << 32);
}

bool in_range(uint64_t off, uint64_t len, uint64_t total) {
    return off <= total && len <= total - off;
}

// ElF64 section header field positions (from the start of the section header).
struct Shdr {
    uint32_t name = 0;
    uint32_t type = 0;
    uint64_t flags = 0;
    uint64_t addr = 0;
    uint64_t offset = 0;
    uint64_t size = 0;
    uint32_t link = 0;
    uint32_t info = 0;
    uint64_t addralign = 0;
    uint64_t entsize = 0;
};

bool read_shdr(const std::vector<uint8_t>& d, uint64_t base, Shdr& s) {
    if (!in_range(base, 64, d.size())) return false;
    const uint8_t* p = d.data() + base;
    s.name = rd32(p + 0);
    s.type = rd32(p + 4);
    s.flags = rd64(p + 8);
    s.addr = rd64(p + 16);
    s.offset = rd64(p + 24);
    s.size = rd64(p + 32);
    s.link = rd32(p + 40);
    s.info = rd32(p + 44);
    s.addralign = rd64(p + 48);
    s.entsize = rd64(p + 56);
    return true;
}

const char* cstr_at(const std::vector<uint8_t>& d, uint64_t strtab_off,
                    uint64_t strtab_size, uint32_t name_off) {
    if (strtab_off > d.size() || name_off >= strtab_size) return nullptr;
    uint64_t pos = strtab_off + name_off;
    if (pos >= d.size()) return nullptr;
    const char* s = reinterpret_cast<const char*>(d.data() + pos);
    // Bounded by the string table length and the file buffer.
    uint64_t maxlen = strtab_size - name_off;
    if (maxlen > d.size() - pos) maxlen = d.size() - pos;
    for (uint64_t i = 0; i < maxlen; ++i) {
        if (s[i] == '\0') return s;
    }
    return nullptr;
}

} // namespace

bool load_elf(const std::string& path, ElfInfo& info) {
    info = ElfInfo{};
    info.path = path;

    std::ifstream f(path, std::ios::binary | std::ios::ate);
    if (!f) {
        info.error = "cannot open " + path;
        return false;
    }
    std::streamoff sz = f.tellg();
    if (sz < 64) {
        info.error = "file too small to be ELF64";
        return false;
    }
    info.data.resize((size_t)sz);
    f.seekg(0);
    if (!f.read(reinterpret_cast<char*>(info.data.data()), sz)) {
        info.error = "short read";
        return false;
    }

    const uint8_t* e = info.data.data();
    if (e[0] != 0x7f || e[1] != 'E' || e[2] != 'L' || e[3] != 'F') {
        info.error = "bad ELF magic";
        return false;
    }
    if (e[4] != 2) {
        info.error = "not ELFCLASS64";
        return false;
    }
    if (e[5] != 1) {
        info.error = "not little-endian";
        return false;
    }
    if (rd16(e + 16) != ET_DYN) {
        info.error = "not ET_DYN (shared object)";
        return false;
    }

    const uint64_t phoff = rd64(e + 32);
    const uint64_t shoff = rd64(e + 40);
    const uint16_t phentsize = rd16(e + 54);
    const uint16_t phnum = rd16(e + 56);
    const uint16_t shentsize = rd16(e + 58);
    const uint16_t shnum = rd16(e + 60);
    const uint16_t shstrndx = rd16(e + 62);

    // Program headers -> PT_LOAD segments.
    for (uint16_t i = 0; i < phnum; ++i) {
        uint64_t base = phoff + (uint64_t)i * phentsize;
        if (!in_range(base, 56, info.data.size())) break;
        const uint8_t* p = info.data.data() + base;
        uint32_t type = rd32(p + 0);
        if (type != PT_LOAD) continue;
        LoadSegment ls;
        ls.offset = rd64(p + 8);
        ls.vaddr = rd64(p + 16);
        ls.filesz = rd64(p + 32);
        ls.memsz = rd64(p + 40);
        info.loads.push_back(ls);
    }

    // Section headers + names.
    std::vector<Shdr> shdrs;
    shdrs.reserve(shnum);
    for (uint16_t i = 0; i < shnum; ++i) {
        uint64_t base = shoff + (uint64_t)i * shentsize;
        Shdr s;
        if (!read_shdr(info.data, base, s)) break;
        shdrs.push_back(s);
    }

    uint64_t shstr_off = 0, shstr_size = 0;
    if (shstrndx < shdrs.size()) {
        shstr_off = shdrs[shstrndx].offset;
        shstr_size = shdrs[shstrndx].size;
    }

    for (const Shdr& s : shdrs) {
        ElfInfo::Section sec;
        const char* nm = cstr_at(info.data, shstr_off, shstr_size, s.name);
        sec.name = nm ? nm : "";
        sec.addr = s.addr;
        sec.offset = s.offset;
        sec.size = s.size;
        sec.type = s.type;
        info.sections.push_back(sec);

        if (s.type != SHT_SYMTAB && s.type != SHT_DYNSYM) continue;
        if (s.link >= shdrs.size()) continue;
        const Shdr& str = shdrs[s.link];
        const uint64_t entsize = s.entsize ? s.entsize : 24;
        for (uint64_t off = 0; off + entsize <= s.size; off += entsize) {
            uint64_t symbase = s.offset + off;
            if (!in_range(symbase, 24, info.data.size())) break;
            const uint8_t* p = info.data.data() + symbase;
            uint32_t name_off = rd32(p + 0);
            unsigned char info_b = p[4];
            unsigned char other = p[5];
            uint16_t shndx = rd16(p + 6);
            uint64_t value = rd64(p + 8);
            uint64_t size = rd64(p + 16);
            const char* nm = cstr_at(info.data, str.offset, str.size, name_off);
            if (name_off == 0 || !nm) continue;
            ElfSymbol sym;
            sym.name = nm;
            sym.value = value;
            sym.size = size;
            sym.shndx = shndx;
            sym.type = info_b & 0xf;
            sym.bind = info_b >> 4;
            sym.visibility = other & 0x3;
            info.symbols.push_back(std::move(sym));
        }
    }

    if (info.loads.empty()) {
        info.error = "no PT_LOAD segments";
        return false;
    }
    info.ok = true;
    return true;
}

bool vaddr_to_offset(const ElfInfo& info, uint64_t vaddr, uint64_t& file_off) {
    // Strict containment first.
    for (const LoadSegment& s : info.loads) {
        if (vaddr >= s.vaddr && vaddr < s.vaddr + s.filesz) {
            file_off = s.offset + (vaddr - s.vaddr);
            return true;
        }
    }
    // A __stop_* boundary can sit exactly at the file-end of a PT_LOAD (one
    // past the last file byte). That is a valid end marker, so map it to
    // p_offset + p_filesz rather than failing.
    for (const LoadSegment& s : info.loads) {
        if (vaddr == s.vaddr + s.filesz) {
            file_off = s.offset + s.filesz;
            return true;
        }
    }
    return false;
}

bool offset_to_vaddr(const ElfInfo& info, uint64_t file_off, uint64_t& vaddr) {
    for (const LoadSegment& s : info.loads) {
        if (file_off >= s.offset && file_off < s.offset + s.filesz) {
            vaddr = s.vaddr + (file_off - s.offset);
            return true;
        }
    }
    return false;
}

const ElfSymbol* find_symbol(const ElfInfo& info, const std::string& name) {
    for (const ElfSymbol& s : info.symbols) {
        if (s.name == name) return &s;
    }
    return nullptr;
}

std::vector<MarkerPair> extract_markers(const ElfInfo& info) {
    // The required families. pb_defaults is the one family whose boundary
    // symbols are NOT prefixed with ls_rbx_ (verified: __start_pb_defaults).
    struct Fam {
        const char* family;
        const char* start;
        const char* stop;
    };
    static const Fam kFams[] = {
        {"fflags", "__start_ls_rbx_fflags", "__stop_ls_rbx_fflags"},
        {"fstates", "__start_ls_rbx_fstates", "__stop_ls_rbx_fstates"},
        {"fvers", "__start_ls_rbx_fvers", "__stop_ls_rbx_fvers"},
        {"dyninit2", "__start_ls_rbx_dyninit2", "__stop_ls_rbx_dyninit2"},
        {"dyninit3", "__start_ls_rbx_dyninit3", "__stop_ls_rbx_dyninit3"},
        {"dyninit5", "__start_ls_rbx_dyninit5", "__stop_ls_rbx_dyninit5"},
        {"dyninit6", "__start_ls_rbx_dyninit6", "__stop_ls_rbx_dyninit6"},
        {"cls_meta", "__start_ls_rbx_cls_meta", "__stop_ls_rbx_cls_meta"},
        {"mem_meta", "__start_ls_rbx_mem_meta", "__stop_ls_rbx_mem_meta"},
        {"pb_defaults", "__start_pb_defaults", "__stop_pb_defaults"},
    };

    std::vector<MarkerPair> out;
    for (const Fam& f : kFams) {
        MarkerPair m;
        m.family = f.family;
        m.start_sym = f.start;
        m.stop_sym = f.stop;
        const ElfSymbol* a = find_symbol(info, f.start);
        const ElfSymbol* b = find_symbol(info, f.stop);
        if (!a || !b || a->value == 0 || b->value == 0) {
            m.found = false;
            m.note = "boundary symbol(s) not defined in this ELF";
            out.push_back(std::move(m));
            continue;
        }
        m.found = true;
        m.start_vaddr = a->value;
        m.stop_vaddr = b->value;
        if (!vaddr_to_offset(info, m.start_vaddr, m.start_file) ||
            !vaddr_to_offset(info, m.stop_vaddr, m.stop_file)) {
            m.found = false;
            m.note = "boundary vaddr not backed by a PT_LOAD file range";
            out.push_back(std::move(m));
            continue;
        }
        m.size = (m.stop_vaddr >= m.start_vaddr) ? (m.stop_vaddr - m.start_vaddr) : 0;
        if (m.size == 0) {
            // cls_meta is legitimately empty in some builds; do not fail.
            m.unverified = true;
            m.note = "empty section (start == stop)";
        }
        out.push_back(std::move(m));
    }
    return out;
}

} // namespace rbx::offsets
