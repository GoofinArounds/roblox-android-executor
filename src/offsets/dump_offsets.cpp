// Phase 2a: dump_offsets CLI.
//
// Static-only: parses the target ELF on disk. No process attach, no launch,
// no injection. Emits a sha256-keyed manifest under versions/ and prints a
// human summary.
//
// Usage:
//   dump_offsets --lib <path/to/libroblox.so> [--out <dir|file.json>]
//                [--cache <dir>] [--build-hash <str>]
//                [--version-name <str>] [--version-code <int>]
#include "offsets.h"

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using namespace rbx::offsets;

namespace {

constexpr const char* kDefaultBuildHash = "com.roblox.client 2.748.1527/22294";
constexpr const char* kDefaultVersionName = "2.748.1527";
constexpr int kDefaultVersionCode = 22294;

std::string hexs(uint64_t v) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "0x%llx", (unsigned long long)v);
    return buf;
}

std::vector<std::string> extract_published_versions(const std::string& raw) {
    // Minimal, schema-tolerant scan for `"version": "X"` strings.
    std::vector<std::string> out;
    const std::string key = "\"version\"";
    size_t pos = 0;
    while ((pos = raw.find(key, pos)) != std::string::npos) {
        size_t colon = raw.find(':', pos + key.size());
        if (colon == std::string::npos) break;
        size_t q1 = raw.find('"', colon + 1);
        if (q1 == std::string::npos) break;
        size_t q2 = raw.find('"', q1 + 1);
        if (q2 == std::string::npos) break;
        std::string v = raw.substr(q1 + 1, q2 - q1 - 1);
        bool dup = false;
        for (const auto& e : out) if (e == v) dup = true;
        if (!dup) out.push_back(v);
        pos = q2 + 1;
    }
    return out;
}

std::string extract_published_latest(const std::string& raw) {
    const std::string key = "\"latest\"";
    size_t pos = raw.find(key);
    if (pos == std::string::npos) return "";
    size_t colon = raw.find(':', pos + key.size());
    if (colon == std::string::npos) return "";
    size_t q1 = raw.find('"', colon + 1);
    if (q1 == std::string::npos) return "";
    size_t q2 = raw.find('"', q1 + 1);
    if (q2 == std::string::npos) return "";
    return raw.substr(q1 + 1, q2 - q1 - 1);
}

std::string cross_ref_json(const CrossRef& c, const std::vector<MarkerPair>& markers,
                           const std::string& local_version) {
    std::vector<std::string> mentions;
    if (!c.raw.empty()) {
        for (const auto& m : markers) {
            if (c.raw.find(m.family) != std::string::npos) mentions.push_back(m.family);
        }
    }
    std::vector<std::string> published = extract_published_versions(c.raw);
    std::string latest = extract_published_latest(c.raw);
    bool present = false;
    for (const auto& v : published) if (v == local_version) present = true;

    std::string j = "{";
    j += "\"status\": \"" + json_escape(c.status) + "\"";
    j += ", \"cached\": ";
    j += c.cached ? "true" : "false";
    j += ", \"http_code\": " + std::to_string(c.http_code);
    j += ", \"detail\": \"" + json_escape(c.detail) + "\"";
    j += ", \"raw_bytes\": " + std::to_string(c.raw.size());
    if (!c.raw.empty()) {
        j += ", \"raw_sha256\": \"" + sha256_hex(c.raw.data(), c.raw.size()) + "\"";
    }
    j += ", \"local_version\": \"" + json_escape(local_version) + "\"";
    j += ", \"local_version_published\": ";
    j += present ? "true" : "false";
    j += ", \"published_latest\": \"" + json_escape(latest) + "\"";
    j += ", \"published_versions\": [";
    for (size_t i = 0; i < published.size(); ++i) {
        if (i) j += ", ";
        j += "\"" + json_escape(published[i]) + "\"";
    }
    j += "]";
    j += ", \"mention_check\": \"heuristic\"";
    j += ", \"mentions\": [";
    for (size_t i = 0; i < mentions.size(); ++i) {
        if (i) j += ", ";
        j += "\"" + json_escape(mentions[i]) + "\"";
    }
    j += "]}";
    return j;
}

bool copy_file(const std::string& from, const std::string& to) {
    std::error_code ec;
    fs::copy_file(from, to, fs::copy_options::overwrite_existing, ec);
    if (ec) return false;
    return true;
}

void usage() {
    std::fprintf(stderr,
                 "usage: dump_offsets --lib <libroblox.so> [--out <dir|file.json>]\n"
                 "                    [--cache <dir>] [--build-hash <str>]\n"
                 "                    [--version-name <str>] [--version-code <int>]\n");
}

} // namespace

int main(int argc, char** argv) {
    std::string lib_path;
    std::string out_arg = "versions";
    std::string cache_dir = "recon/rbxoffsets_cache";
    std::string build_hash = kDefaultBuildHash;
    std::string version_name = kDefaultVersionName;
    int version_code = kDefaultVersionCode;

    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        auto next = [&](const char* what) -> std::string {
            if (i + 1 >= argc) {
                std::fprintf(stderr, "missing value for %s\n", what);
                std::exit(2);
            }
            return argv[++i];
        };
        if (a == "--lib") lib_path = next("--lib");
        else if (a == "--out") out_arg = next("--out");
        else if (a == "--cache") cache_dir = next("--cache");
        else if (a == "--build-hash") build_hash = next("--build-hash");
        else if (a == "--version-name") version_name = next("--version-name");
        else if (a == "--version-code") version_code = std::stoi(next("--version-code"));
        else if (a == "-h" || a == "--help") { usage(); return 0; }
        else {
            std::fprintf(stderr, "unknown arg: %s\n", a.c_str());
            usage();
            return 2;
        }
    }

    if (lib_path.empty()) {
        usage();
        return 2;
    }

    ElfInfo elf;
    if (!load_elf(lib_path, elf)) {
        std::fprintf(stderr, "error: %s\n", elf.error.c_str());
        return 3;
    }

    const std::string digest = sha256_hex(elf.data.data(), elf.data.size());

    // Resolve output target.
    std::string versions_dir;
    std::string explicit_json;
    if (out_arg.size() >= 5 && out_arg.substr(out_arg.size() - 5) == ".json") {
        explicit_json = out_arg;
        versions_dir = fs::path(out_arg).parent_path().string();
        if (versions_dir.empty()) versions_dir = ".";
    } else {
        versions_dir = out_arg;
    }
    std::error_code ec;
    fs::create_directories(versions_dir, ec);
    if (ec) {
        std::fprintf(stderr, "error: cannot create %s: %s\n", versions_dir.c_str(),
                     ec.message().c_str());
        return 3;
    }

    std::vector<MarkerPair> markers = extract_markers(elf);
    std::vector<SignatureDef> sigs = known_signatures();
    std::vector<SigResult> results;
    results.reserve(sigs.size());
    for (const auto& s : sigs) results.push_back(scan_pattern(elf, s.pattern));

    CrossRef cross = cross_reference(cache_dir);

    ManifestInputs in;
    in.build_hash = build_hash;
    in.version_name = version_name;
    in.version_code = version_code;
    in.sha256 = digest;
    in.markers = markers;
    in.signatures = sigs;
    in.results = results;
    in.cross_reference_json = cross_ref_json(cross, markers, version_name);

    std::string written;
    std::string err;
    if (!write_manifest(versions_dir, in, written, err)) {
        std::fprintf(stderr, "error: %s\n", err.c_str());
        return 3;
    }
    if (!explicit_json.empty() && explicit_json != written) {
        if (!copy_file(written, explicit_json)) {
            std::fprintf(stderr, "error: cannot copy manifest to %s\n",
                         explicit_json.c_str());
            return 3;
        }
        written = explicit_json;
    }

    // ---- summary ----
    std::printf("dump_offsets: %s\n", lib_path.c_str());
    std::printf("  sha256: %s\n", digest.c_str());
    std::printf("  manifest: %s\n", written.c_str());
    std::printf("  markers:\n");
    int found = 0, unverified = 0, total = 0;
    for (const auto& m : markers) {
        ++total;
        if (m.found) {
            ++found;
            std::printf("    %-12s start(off)=%s stop(off)=%s size=%llu\n",
                        m.family.c_str(), hexs(m.start_file).c_str(),
                        hexs(m.stop_file).c_str(),
                        (unsigned long long)m.size);
            if (m.unverified) {
                ++unverified;
                std::printf("      NOTE: %s\n", m.note.c_str());
            }
        } else {
            std::printf("    %-12s MISSING (%s)\n", m.family.c_str(), m.note.c_str());
        }
    }
    std::printf("  markers found: %d/%d", found, total);
    if (unverified) std::printf(" (%d empty/unverified)", unverified);
    std::printf("\n");

    std::printf("  signatures:\n");
    int sig_found = 0;
    for (size_t i = 0; i < sigs.size(); ++i) {
        if (results[i].found) {
            ++sig_found;
            std::printf("    %-16s found_at(off)=%s vaddr=%s\n", sigs[i].name.c_str(),
                        hexs(results[i].file_off).c_str(),
                        hexs(results[i].vaddr).c_str());
        } else {
            std::printf("    %-16s no match (UNVERIFIED)\n", sigs[i].name.c_str());
        }
    }
    std::printf("  signatures matched: %d/%zu\n", sig_found, sigs.size());

    std::printf("  cross_reference: status=%s cached=%s http=%d\n",
                cross.status.c_str(), cross.cached ? "true" : "false",
                cross.http_code);
    std::printf("    %s\n", cross.detail.c_str());
    if (!cross.raw.empty()) {
        std::vector<std::string> published = extract_published_versions(cross.raw);
        std::string latest = extract_published_latest(cross.raw);
        bool present = false;
        for (const auto& v : published) if (v == version_name) present = true;
        std::printf("    published latest=%s, local %s present=%s\n",
                    latest.empty() ? "(unknown)" : latest.c_str(),
                    version_name.c_str(), present ? "yes" : "no");
        if (!present) {
            std::printf(
                "    drift: local version not published (latest=%s); numeric diff not "
                "comparable\n",
                latest.empty() ? "unknown" : latest.c_str());
        }
    }

    if (sig_found == 0) {
        std::printf(
            "  NOTE: zero signatures matched. Every attempted signature is recorded\n"
            "        in the manifest with found_at: null; locating them needs manual\n"
            "        IDA/Ghidra work for 2.748.1527 (Phase 2b input).\n");
    }

    return 0;
}
