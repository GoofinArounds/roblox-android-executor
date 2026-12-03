// Phase 2a: static offset dumper — shared declarations.
//
// Pure static file analysis. Nothing here launches, attaches to, or executes
// the target process. The ELF is parsed directly (no libelf dependency) so the
// file-offset rule is explicit and auditable.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace rbx::offsets {

// ---------------------------------------------------------------------------
// ELF view
// ---------------------------------------------------------------------------

struct LoadSegment {
    uint64_t vaddr = 0;  // p_vaddr
    uint64_t offset = 0; // p_offset
    uint64_t filesz = 0; // p_filesz
    uint64_t memsz = 0;  // p_memsz
};

struct ElfSymbol {
    std::string name;
    uint64_t value = 0;    // st_value (vaddr for ET_DYN)
    uint64_t size = 0;     // st_size
    uint16_t shndx = 0;    // st_shndx
    unsigned char type = 0;
    unsigned char bind = 0;
    unsigned char visibility = 0;
};

struct ElfInfo {
    std::string path;
    std::vector<uint8_t> data; // whole file
    bool ok = false;
    std::string error;

    std::vector<LoadSegment> loads;
    std::vector<ElfSymbol> symbols; // .dynsym + .symtab (both, if present)

    // Section name -> [file offset, size, vaddr]. Used by the fixture test and
    // for reporting which section a marker belongs to.
    struct Section {
        std::string name;
        uint64_t addr = 0;
        uint64_t offset = 0;
        uint64_t size = 0;
        uint32_t type = 0;
    };
    std::vector<Section> sections;
};

// Loads and parses an ELF64 little-endian shared object. Returns false and sets
// `info.error` on any structural problem.
bool load_elf(const std::string& path, ElfInfo& info);

// Convert a vaddr to a file offset via PT_LOAD program headers. This is the
// hard requirement for markers: a vaddr is useless to a file-based loader.
bool vaddr_to_offset(const ElfInfo& info, uint64_t vaddr, uint64_t& file_off);
bool offset_to_vaddr(const ElfInfo& info, uint64_t file_off, uint64_t& vaddr);

const ElfSymbol* find_symbol(const ElfInfo& info, const std::string& name);

// ---------------------------------------------------------------------------
// Marker extraction (__start_* / __stop_* pairs)
// ---------------------------------------------------------------------------

struct MarkerPair {
    std::string family;    // "fflags"
    std::string start_sym; // "__start_ls_rbx_fflags"
    std::string stop_sym;  // "__stop_ls_rbx_fflags"
    bool found = false;
    bool unverified = false;
    std::string note;

    uint64_t start_vaddr = 0;
    uint64_t stop_vaddr = 0;
    uint64_t start_file = 0;
    uint64_t stop_file = 0;
    uint64_t size = 0; // stop_vaddr - start_vaddr (== stop_file - start_file)
};

// The 10 required marker families. `pb_defaults` uses the unprefixed
// __start_pb_defaults / __stop_pb_defaults pair (verified against the real lib).
std::vector<MarkerPair> extract_markers(const ElfInfo& info);

// ---------------------------------------------------------------------------
// Signature scanning
// ---------------------------------------------------------------------------

struct SigResult {
    bool found = false;
    uint64_t file_off = 0;
    uint64_t vaddr = 0;
};

// Pattern syntax: hex bytes separated by spaces, `??` matches any byte.
// Example: "55 48 89 e5 ?? ?? 89". Empty pattern -> not found.
SigResult scan_pattern(const ElfInfo& info, const std::string& pattern);

struct SignatureDef {
    std::string name;
    std::string pattern; // empty means "no published pattern"
    std::string note;
};

// Patterns for luau_load / TaskScheduler / DataModel / lua_State marker.
// Per the phase spec: do NOT invent bytes. If no published rbxoffsets.com
// pattern exists for this build, the pattern is left empty and the entry is
// reported as UNVERIFIED.
std::vector<SignatureDef> known_signatures();

// ---------------------------------------------------------------------------
// Manifest / version pin
// ---------------------------------------------------------------------------

struct ManifestInputs {
    std::string build_hash;          // e.g. "com.roblox.client 2.748.1527/22294"
    std::string version_name;        // "2.748.1527"
    int version_code = 0;            // 22294
    std::string sha256;              // sha256 of libroblox.so
    std::vector<MarkerPair> markers;
    std::vector<SignatureDef> signatures;
    std::vector<SigResult> results;  // parallel to signatures
    std::string cross_reference_json; // pre-serialized object body
};

// Writes versions/<sha256>.json. If an entry already exists it is replaced
// (markers are recomputed; signatures re-probed). Returns the path written.
bool write_manifest(const std::string& versions_dir, const ManifestInputs& in,
                    std::string& out_path, std::string& err);

std::string sha256_hex(const void* data, size_t len);

// ---------------------------------------------------------------------------
// rbxoffsets.com cross-reference
// ---------------------------------------------------------------------------

struct CrossRef {
    std::string status; // "ok" | "cached" | "unreachable" | "disabled"
    bool cached = false;
    std::string detail;
    int http_code = 0;
    std::string raw; // response body when fetched
};

// Queries https://www.rbxoffsets.com/api/v1/android/offsets with a real-browser
// User-Agent. On 403/Cloudflare or transport failure, falls back to the cached
// snapshot in cache_dir if present. Never reports success unless a 200 arrived.
CrossRef cross_reference(const std::string& cache_dir);

// Escapes a string for embedding in JSON.
std::string json_escape(const std::string& s);

} // namespace rbx::offsets
