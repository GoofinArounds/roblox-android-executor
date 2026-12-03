// Phase 2a: manifest management keyed by the libroblox.so sha256.
//
// Keyed by content hash, not version name: Roblox hotpatches rebuild the same
// version with different bytes, so a version-name key would silently serve
// stale offsets. Unknown sha256 -> a fresh entry is written with markers
// extracted and signatures recorded as null/UNVERIFIED.
#include "offsets.h"

#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>

namespace rbx::offsets {
namespace {

// ---- SHA-256 (FIPS 180-4) ----
constexpr uint32_t K256[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1,
    0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3,
    0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786,
    0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147,
    0x06ca6351, 0x14292967, 0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13,
    0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b,
    0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a,
    0x5b9cca4f, 0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208,
    0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};

inline uint32_t rotr(uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }

void sha256_block(uint32_t h[8], const uint8_t block[64]) {
    uint32_t w[64];
    for (int i = 0; i < 16; ++i) {
        w[i] = ((uint32_t)block[i * 4] << 24) | ((uint32_t)block[i * 4 + 1] << 16) |
               ((uint32_t)block[i * 4 + 2] << 8) | (uint32_t)block[i * 4 + 3];
    }
    for (int i = 16; i < 64; ++i) {
        uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
        uint32_t s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    uint32_t a = h[0], b = h[1], c = h[2], d = h[3];
    uint32_t e = h[4], f = h[5], g = h[6], hh = h[7];
    for (int i = 0; i < 64; ++i) {
        uint32_t S1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
        uint32_t ch = (e & f) ^ (~e & g);
        uint32_t t1 = hh + S1 + ch + K256[i] + w[i];
        uint32_t S0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
        uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
        uint32_t t2 = S0 + maj;
        hh = g;
        g = f;
        f = e;
        e = d + t1;
        d = c;
        c = b;
        b = a;
        a = t1 + t2;
    }
    h[0] += a; h[1] += b; h[2] += c; h[3] += d;
    h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
}

std::string hex64(uint64_t v) {
    char buf[17];
    std::snprintf(buf, sizeof(buf), "%016llx", (unsigned long long)v);
    return buf;
}

std::string hex32(uint32_t v) {
    char buf[9];
    std::snprintf(buf, sizeof(buf), "%08x", v);
    return buf;
}

std::string num(uint64_t v) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%llu", (unsigned long long)v);
    return buf;
}

std::string bool_str(bool b) { return b ? "true" : "false"; }

} // namespace

std::string sha256_hex(const void* data, size_t len) {
    uint32_t h[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
                     0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    const uint8_t* p = static_cast<const uint8_t*>(data);
    size_t remaining = len;

    while (remaining >= 64) {
        sha256_block(h, p);
        p += 64;
        remaining -= 64;
    }

    // Padding.
    uint8_t tail[128];
    size_t tail_len = remaining;
    std::memcpy(tail, p, remaining);
    tail[tail_len++] = 0x80;
    size_t total_blocks = (tail_len + 8 + 63) / 64;
    size_t pad_len = total_blocks * 64;
    std::memset(tail + tail_len, 0, pad_len - tail_len);
    uint64_t bitlen = (uint64_t)len * 8;
    for (int i = 0; i < 8; ++i) {
        tail[pad_len - 1 - i] = (uint8_t)(bitlen >> (8 * i));
    }
    for (size_t off = 0; off < pad_len; off += 64) {
        sha256_block(h, tail + off);
    }

    std::string out;
    for (int i = 0; i < 8; ++i) out += hex32(h[i]);
    return out;
}

std::string json_escape(const std::string& s) {
    std::string o;
    o.reserve(s.size() + 8);
    for (char c : s) {
        switch (c) {
        case '"': o += "\\\""; break;
        case '\\': o += "\\\\"; break;
        case '\n': o += "\\n"; break;
        case '\r': o += "\\r"; break;
        case '\t': o += "\\t"; break;
        default:
            if ((unsigned char)c < 0x20) {
                char buf[8];
                std::snprintf(buf, sizeof(buf), "\\u%04x", (unsigned char)c);
                o += buf;
            } else {
                o += c;
            }
        }
    }
    return o;
}

bool write_manifest(const std::string& versions_dir, const ManifestInputs& in,
                    std::string& out_path, std::string& err) {
    if (in.sha256.empty()) {
        err = "empty sha256";
        return false;
    }
    std::string path = versions_dir + "/" + in.sha256 + ".json";
    out_path = path;

    std::ostringstream j;
    j << "{\n";
    j << "  \"hash\": \"" << json_escape(in.build_hash) << "\",\n";
    j << "  \"manifest_version_name\": \"" << json_escape(in.version_name)
      << "\",\n";
    j << "  \"manifest_version_code\": " << in.version_code << ",\n";
    j << "  \"libroblox_sha256\": \"" << json_escape(in.sha256) << "\",\n";

    // Markers.
    j << "  \"markers\": {\n";
    for (size_t i = 0; i < in.markers.size(); ++i) {
        const MarkerPair& m = in.markers[i];
        j << "    \"" << json_escape(m.family) << "\": {";
        if (m.found) {
            j << "\"start\": " << num(m.start_file)
              << ", \"stop\": " << num(m.stop_file)
              << ", \"size\": " << num(m.size)
              << ", \"start_vaddr\": " << num(m.start_vaddr)
              << ", \"stop_vaddr\": " << num(m.stop_vaddr)
              << ", \"start_vaddr_hex\": \"" << hex64(m.start_vaddr) << "\""
              << ", \"stop_vaddr_hex\": \"" << hex64(m.stop_vaddr) << "\"";
        } else {
            j << "\"start\": null, \"stop\": null, \"size\": null";
        }
        j << ", \"found\": " << bool_str(m.found)
          << ", \"unverified\": " << bool_str(m.unverified);
        if (!m.note.empty()) j << ", \"note\": \"" << json_escape(m.note) << "\"";
        j << "}";
        if (i + 1 < in.markers.size()) j << ",";
        j << "\n";
    }
    j << "  },\n";

    // Signatures.
    j << "  \"signatures\": {\n";
    std::vector<std::string> unverified;
    for (size_t i = 0; i < in.signatures.size(); ++i) {
        const SignatureDef& s = in.signatures[i];
        const SigResult& r = (i < in.results.size()) ? in.results[i] : SigResult{};
        j << "    \"" << json_escape(s.name) << "\": ";
        if (r.found) {
            j << "{\"found_at\": " << num(r.file_off)
              << ", \"vaddr\": " << num(r.vaddr)
              << ", \"vaddr_hex\": \"" << hex64(r.vaddr) << "\""
              << ", \"pattern\": \"" << json_escape(s.pattern) << "\"}";
        } else {
            j << "null";
            unverified.push_back(s.name);
        }
        if (i + 1 < in.signatures.size()) j << ",";
        j << "\n";
    }
    j << "  },\n";

    // Unverified list.
    j << "  \"unverified\": [";
    for (size_t i = 0; i < unverified.size(); ++i) {
        if (i) j << ", ";
        j << "\"" << json_escape(unverified[i]) << "\"";
    }
    j << "],\n";

    // Cross-reference object body (pre-serialized by the client).
    j << "  \"cross_reference\": ";
    if (in.cross_reference_json.empty()) {
        j << "{\"status\": \"unreachable\", \"cached\": false}";
    } else {
        j << in.cross_reference_json;
    }
    j << "\n}\n";

    std::ofstream f(path, std::ios::binary | std::ios::trunc);
    if (!f) {
        err = "cannot write " + path;
        return false;
    }
    f << j.str();
    if (!f.good()) {
        err = "write error on " + path;
        return false;
    }
    return true;
}

} // namespace rbx::offsets
