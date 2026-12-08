# Mocktail Source Pin

**Repository:** https://github.com/komaruworld/mocktail
**Pinned commit:** `8423a4c43c4cfdce14510408c77b5239ebc49417`
**Commit subject:** "Fix overlay mutex use-after-free in Vulkan DestroyDevice and drop hardened_malloc limitation (#245)"
**License:** Apache-2.0
**Added as submodule:** `external/mocktail/`

**Reason for selection:** Mocktail is an Apache-2.0 licensed, C++17, CMake-based Android compatibility runtime that loads APKs natively on Linux with bionic linker, JNI implementation, SDL3 graphics, and WebKitGTK WebView. It is the primary runtime foundation for the Luau executor.

**License decision:** Apache-2.0 (permissive). No GPL code is copied into this repository. Cordial (GPL-3.0) is referenced only for architecture decision reasoning, not code.

**Build dependencies (Fedora 44+):**
gcc-c++ cmake git ninja-build pkgconf-pkg-config lld SDL3-devel SDL3_ttf-devel libcurl-devel openssl-devel nlohmann-json-devel libyaml-devel elfutils-libelf-devel minizip-ng-compat-devel capstone-devel gtk4-devel libadwaita-devel webkitgtk6.0-devel libsecret-devel utf8proc-devel fontconfig-devel libglvnd-devel vulkan-headers vulkan-loader-devel libplacebo-devel zlib-ng-compat-devel

**Hard rule:** Mocktail does not work with hardened_malloc. Do not enable it.
