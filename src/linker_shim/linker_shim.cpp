#include "linker_shim.h"

#include <cstring>
#include <string>

namespace ls {

bool init(const std::string& lib_dir) {
    // Phase 1: record the bionic-style flat lib dir (informational on host;
    //   glibc dlopen performs the real DT_NEEDED search).
    // UNVERIFIED: bionic resolver integration differs from glibc dlopen.
    (void)lib_dir;
    return true;
}

extern "C" int rbx_system_property_get(const char* name, char* value) {
    // Phase 1 host stand-in for the bionic __system_property_get entry point.
    // Required at startup; returns 0 on hit, -1 when not found. UNVERIFIED: the
    //   bionic property backend differs from the Linux host property store; the
    //   key/value table below is a Phase 1 stand-in.
    if (name == nullptr || value == nullptr) {
        return -1;
    }
    static const struct {
        const char* key;
        const char* value;
    } kProps[] = {
        {"ro.build.version.sdk", "34"},
        {"ro.build.version.release", "2.748.1527"},
    };
    for (const auto& p : kProps) {
        if (std::strcmp(name, p.key) == 0) {
            size_t len = std::strlen(p.value);
            if (len > 255) {
                len = 255;
            }
            std::memcpy(value, p.value, len);
            value[len] = '\0';
            return 0;
        }
    }
    value[0] = '\0';
    return -1;
}

// Launcher-side entry point. Kept as a thin wrapper over the canonical table
// so the exported symbol and the versioned provider agree.
extern "C" int __system_property_get(const char* name, char* value) {
    return rbx_system_property_get(name, value);
}

}  // namespace ls
