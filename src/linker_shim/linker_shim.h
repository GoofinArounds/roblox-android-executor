#pragma once

#include <string>

namespace ls {

// Bionic-compatible linker path resolution and TLS setup shim (Phase 1).
// UNVERIFIED: bionic linker namespace APIs differ from Linux glibc linker
//   facilities; implementation here is a Phase 1 host-side stand-in.

bool init(const std::string& lib_dir);

// Bionic libc shim: __system_property_get. Required at startup.
// UNVERIFIED: bionic property backend differs from the Linux host store; the
//   key/value table is a Phase 1 stand-in.
//
// `rbx_system_property_get` is the ONE canonical table. The launcher exports it
// via -rdynamic; the versioned libc.so provider forwards to it through a weak
// reference so the launcher and libroblox.so can never disagree.
extern "C" int rbx_system_property_get(const char* name, char* value);
extern "C" int __system_property_get(const char* name, char* value);

}  // namespace ls
