// Phase 2a: rbxoffsets.com cross-reference client.
//
// Queries the published Android offsets endpoint with a real-browser
// User-Agent. Behaviour is deliberately strict about success:
//   - HTTP 200            -> status "ok", response cached to cache_dir
//   - anything else       -> fall back to cache_dir snapshot if present
//                            (status "cached"), else status "unreachable"
// It never claims success without a 200. If the build has no libcurl, status
// is "disabled" and the manifest records that explicitly.
#include "offsets.h"

#include <cstdio>
#include <fstream>
#include <sys/stat.h>

#if defined(RBX_HAVE_CURL)
#include <curl/curl.h>
#endif

namespace rbx::offsets {
namespace {

const char* kUrl = "https://www.rbxoffsets.com/api/v1/android/offsets";
const char* kUserAgent =
    "Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 "
    "(KHTML, like Gecko) Chrome/122.0.0.0 Safari/537.36";

bool read_file(const std::string& path, std::string& out) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return false;
    std::string s((std::istreambuf_iterator<char>(f)),
                  std::istreambuf_iterator<char>());
    out.swap(s);
    return true;
}

bool write_file(const std::string& path, const std::string& data) {
    std::ofstream f(path, std::ios::binary | std::ios::trunc);
    if (!f) return false;
    f << data;
    return f.good();
}

void ensure_dir(const std::string& dir) {
#if defined(_WIN32)
    (void)dir;
#else
    ::mkdir(dir.c_str(), 0755);
#endif
}

#if defined(RBX_HAVE_CURL)
size_t write_cb(char* ptr, size_t size, size_t nmemb, void* userdata) {
    size_t n = size * nmemb;
    static_cast<std::string*>(userdata)->append(ptr, n);
    return n;
}
#endif

} // namespace

CrossRef cross_reference(const std::string& cache_dir) {
    CrossRef out;
    out.status = "unreachable";
    out.cached = false;

    const std::string cache_path = cache_dir + "/android_offsets.json";

#if defined(RBX_HAVE_CURL)
    curl_global_init(CURL_GLOBAL_DEFAULT);
    CURL* c = curl_easy_init();
    if (c) {
        std::string body;
        curl_easy_setopt(c, CURLOPT_URL, kUrl);
        curl_easy_setopt(c, CURLOPT_USERAGENT, kUserAgent);
        curl_easy_setopt(c, CURLOPT_FOLLOWLOCATION, 1L);
        curl_easy_setopt(c, CURLOPT_TIMEOUT, 15L);
        curl_easy_setopt(c, CURLOPT_CONNECTTIMEOUT, 8L);
        curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, write_cb);
        curl_easy_setopt(c, CURLOPT_WRITEDATA, &body);
        curl_easy_setopt(c, CURLOPT_ACCEPT_ENCODING, "");
        CURLcode rc = curl_easy_perform(c);
        long code = 0;
        curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &code);
        out.http_code = (int)code;
        curl_easy_cleanup(c);

        if (rc == CURLE_OK && code == 200 && !body.empty()) {
            out.status = "ok";
            out.cached = false;
            out.detail = "HTTP 200 from rbxoffsets.com";
            out.raw = body;
            ensure_dir(cache_dir);
            write_file(cache_path, body);
            return out;
        }
        out.detail = "HTTP " + std::to_string(out.http_code) + " (curl rc=" +
                     std::to_string((int)rc) + ")";
    } else {
        out.detail = "curl_easy_init failed";
    }
#else
    out.status = "disabled";
    out.detail = "built without libcurl";
#endif

    // Fallback: cached snapshot.
    std::string cached_body;
    if (read_file(cache_path, cached_body) && !cached_body.empty()) {
        out.status = "cached";
        out.cached = true;
        out.raw = cached_body;
        out.detail += "; using cached snapshot " + cache_path;
        return out;
    }

    if (out.status != "disabled") out.status = "unreachable";
    out.detail += "; no cached snapshot at " + cache_path;
    return out;
}

} // namespace rbx::offsets
