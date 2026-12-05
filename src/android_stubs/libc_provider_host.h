// Phase 1.8q - host-symbol resolution and bionic FILE* translation shared by
// the two libc provider translation units.
//
// The provider is both (a) the object that satisfies libroblox.so's
// `symbol@LIBC` imports and (b) a normal object in the process image.  A
// forwarder must therefore resolve the *host* glibc/libm implementation, never
// a bionic stub (including this one).  resolve_real() performs that lookup and
// rejects any candidate attributed to a module under build/android_stubs/.
//
// This header intentionally does not include <stdio.h>: libc_provider_extra.cpp
// must stay free of standard headers that would clash with its deliberately
// loose bionic prototypes.  It only needs the opaque FILE typedef and the
// translate_bionic_file() declaration.
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

// glibc's FILE is `struct _IO_FILE` (bits/types/FILE.h).  Declaring the same
// forward type here is identical and lets the header-free TU name FILE*.
struct _IO_FILE;
typedef struct _IO_FILE FILE;

// Map a bionic __sF[] standard-stream FILE* (stdin/stdout/stderr) onto the
// corresponding host glibc stream.  Any other pointer is returned unchanged.
FILE* translate_bionic_file(FILE* f);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
#include <dlfcn.h>

namespace rbx_stub_detail {

// Substring search without pulling in <string.h> (libc_provider_extra.cpp
// relies on staying header-free for its memchr/strchr definitions).
inline int contains(const char* haystack, const char* needle) {
    if (haystack == 0 || needle == 0) return 0;
    for (; *haystack != '\0'; ++haystack) {
        const char* h = haystack;
        const char* n = needle;
        while (*h != '\0' && *n != '\0' && *h == *n) {
            ++h;
            ++n;
        }
        if (*n == '\0') return 1;
    }
    return 0;
}

// A module loaded by the launcher from build/android_stubs is a bionic shim,
// never the host implementation we want to call.
inline int is_stub_module(const char* fname) {
    return contains(fname, "android_stubs");
}

}  // namespace rbx_stub_detail

// Resolve a host libc/libm symbol.  RTLD_NEXT starts the search after this
// shared object (no self-binding); the RTLD_DEFAULT fallback (spelled with its
// raw zero handle so the old pattern is gone) covers symbols that live in an
// object loaded before the provider.  Both candidates are filtered through
// dladdr() so a bionic shim can never be selected, even when it is the only
// object exporting the name.
static inline void* resolve_real(const char* name) {
    Dl_info self_info;
    void* self_base = 0;
    if (dladdr(reinterpret_cast<void*>(&resolve_real), &self_info)) {
        self_base = self_info.dli_fbase;
    }

    void* p = dlsym(RTLD_NEXT, name);
    if (p != 0) {
        Dl_info hit;
        if (dladdr(p, &hit) &&
            (hit.dli_fbase == self_base ||
             rbx_stub_detail::is_stub_module(hit.dli_fname))) {
            p = 0;
        }
        if (p != 0) return p;
    }

    p = dlsym(reinterpret_cast<void*>(0), name);  // RTLD_DEFAULT
    if (p != 0) {
        Dl_info hit;
        if (dladdr(p, &hit) &&
            (hit.dli_fbase == self_base ||
             rbx_stub_detail::is_stub_module(hit.dli_fname))) {
            p = 0;
        }
        if (p != 0) return p;
    }
    return 0;
}
#endif
