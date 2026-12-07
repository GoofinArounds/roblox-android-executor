#ifndef CURL_CURL_H_STUB
#define CURL_CURL_H_STUB

// Stub header for curl/curl.h — provides minimal types and declarations
// so the rbxoffsets.com cross-reference client compiles without libcurl dev.
// Note: this path is only compiled when RBX_HAVE_CURL is defined, which
// requires curl to actually be available at link time. On this system we
// provide a benign stub so the object file compiles; the client runtime
// reports "disabled" and falls back to cache.

typedef void CURL;

typedef enum {
    CURLE_OK = 0,
    CURLE_UNSUPPORTED_PROTOCOL = 1,
    CURLE_FAILED_INIT = 2,
    CURLE_OUT_OF_MEMORY = 3,
    CURLE_URL_MALFORMAT = 4,
    CURLE_OK_STUB = 999
} CURLcode;

typedef enum {
    CURLINFO_RESPONSE_CODE = 2097
} CURLINFO;

#define CURLOPT_URL        10002
#define CURLOPT_USERAGENT  10016
#define CURLOPT_WRITEFUNCTION  20011
#define CURLOPT_WRITEDATA  10001
#define CURLOPT_FOLLOWLOCATION  52
#define CURLOPT_TIMEOUT        13
#define CURLOPT_CONNECTTIMEOUT  78
#define CURLOPT_ACCEPT_ENCODING  10102
#define CURL_GLOBAL_DEFAULT  0

#ifdef __cplusplus
extern "C" {
#endif

CURL* curl_easy_init(void);
CURLcode curl_easy_setopt(CURL* curl, long option, ...);
CURLcode curl_easy_perform(CURL* curl);
void curl_easy_cleanup(CURL* curl);
CURLcode curl_global_init(long flags);
CURLcode curl_easy_getinfo(CURL* curl, CURLINFO info, ...);
const char* curl_easy_strerror(CURLcode code);

#ifdef __cplusplus
}
#endif

#endif // CURL_CURL_H_STUB
