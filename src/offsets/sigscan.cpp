// Phase 2a: byte-pattern scanner with wildcard mask.
//
// Reads the whole ELF file image (already loaded by load_elf) and returns the
// FILE OFFSET of the first match. The vaddr is derived through PT_LOAD so the
// runtime consumer never has to guess. Empty patterns are a clean miss.
#include "offsets.h"

#include <cctype>
#include <cstring>

namespace rbx::offsets {
namespace {

struct BytePat {
    uint8_t value = 0;
    bool wildcard = false;
};

bool parse_pattern(const std::string& pattern, std::vector<BytePat>& out) {
    out.clear();
    size_t i = 0;
    const size_t n = pattern.size();
    while (i < n) {
        // Skip separators.
        while (i < n && std::isspace((unsigned char)pattern[i])) ++i;
        if (i >= n) break;

        auto hexval = [](char c) -> int {
            if (c >= '0' && c <= '9') return c - '0';
            if (c >= 'a' && c <= 'f') return c - 'a' + 10;
            if (c >= 'A' && c <= 'F') return c - 'A' + 10;
            return -1;
        };

        if (pattern[i] == '?') {
            if (i + 1 < n && pattern[i + 1] != '?') {
                // Single '?' is not a full byte.
                return false;
            }
            out.push_back({0, true});
            i += (i + 1 < n && pattern[i + 1] == '?') ? 2 : 1;
            continue;
        }

        int hi = hexval(pattern[i]);
        int lo = (i + 1 < n) ? hexval(pattern[i + 1]) : -1;
        if (hi < 0 || lo < 0) return false;
        out.push_back({(uint8_t)((hi << 4) | lo), false});
        i += 2;
    }
    return !out.empty();
}

} // namespace

SigResult scan_pattern(const ElfInfo& info, const std::string& pattern) {
    SigResult r;
    if (pattern.empty() || !info.ok || info.data.empty()) return r;

    std::vector<BytePat> pat;
    if (!parse_pattern(pattern, pat) || pat.empty()) return r;

    const uint8_t* d = info.data.data();
    const size_t n = info.data.size();
    const size_t m = pat.size();
    if (m > n) return r;

    for (size_t i = 0; i + m <= n; ++i) {
        bool hit = true;
        for (size_t j = 0; j < m; ++j) {
            if (!pat[j].wildcard && d[i + j] != pat[j].value) {
                hit = false;
                break;
            }
        }
        if (!hit) continue;
        r.found = true;
        r.file_off = i;
        uint64_t v = 0;
        if (offset_to_vaddr(info, i, v)) r.vaddr = v;
        return r;
    }
    return r;
}

} // namespace rbx::offsets
