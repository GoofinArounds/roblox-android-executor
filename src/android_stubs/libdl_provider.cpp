// Phase 1.5 - libdl.so provider (bionic version tag LIBC).
//
// Forwards the libdl surface libroblox.so requires to the Linux glibc runtime
// via dlvsym-resolved real implementations (dlvsym is not shadowed here).
//
// UNVERIFIED: provider implementation is a Phase 1 stand-in; live validation
//   against the real libroblox.so is pending.

#include <dlfcn.h>

extern "C" {

typedef void* (*dlopen_fn)(const char*, int);
typedef int (*dlclose_fn)(void*);
typedef void* (*dlsym_fn)(void*, const char*);
typedef char* (*dlerror_fn)(void);
typedef int (*dladdr_fn)(const void*, Dl_info*);
typedef int (*dliterate_fn)(int (*)(void*, const char*, void*, void*, void*), void*);

static dlopen_fn g_real_dlopen = (dlopen_fn)dlvsym(RTLD_NEXT, "dlopen", "GLIBC_2.34");
static dlclose_fn g_real_dlclose = (dlclose_fn)dlvsym(RTLD_NEXT, "dlclose", "GLIBC_2.34");
static dlsym_fn g_real_dlsym = (dlsym_fn)dlvsym(RTLD_NEXT, "dlsym", "GLIBC_2.34");
static dlerror_fn g_real_dlerror = (dlerror_fn)dlvsym(RTLD_NEXT, "dlerror", "GLIBC_2.34");
static dladdr_fn g_real_dladdr = (dladdr_fn)dlvsym(RTLD_NEXT, "dladdr", "GLIBC_2.34");
static dliterate_fn g_real_dlif = (dliterate_fn)dlvsym(RTLD_NEXT, "dl_iterate_phdr", "GLIBC_2.2.5");

void* dlopen(const char* f, int flags) { return g_real_dlopen(f, flags); }

int dlclose(void* h) { return g_real_dlclose(h); }

void* dlsym(void* h, const char* s) { return g_real_dlsym(h, s); }

char* dlerror(void) { return g_real_dlerror(); }

int dladdr(const void* a, Dl_info* i) { return g_real_dladdr(a, i); }

int dl_iterate_phdr(int (*f)(void*, const char*, void*, void*, void*), void* u) { return g_real_dlif(f, u); }

}  // extern "C"
