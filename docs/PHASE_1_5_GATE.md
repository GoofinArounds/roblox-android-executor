# Phase 1.5 Gate Report — bionic libc/libm/libdl provider completeness

_Date: 2026-12-01. Build pin: `com.roblox.client 2.748.1527/22294`._
_ToS note: this project is against Roblox ToS and carries ban risk on any account used with it._

**Verdict: PASSED.** The real `libroblox.so` now links to completion against the
provider stubs: the loader no longer reports any `LIBC` / `LIBC_N` / `LIBC_O`
symbol. The first remaining failure is `glBindRenderbuffer`, a GLES entry point
that belongs to the stub-library layer, not the libc providers. This matches the
Phase 1.5 done criterion in the handoff (§5).

---

## 1. Tree of files touched by this phase

```
src/android_stubs/
├── libc_provider.cpp          # small single-symbol appends (4 forwarders)
├── libc_provider_extra.cpp    # NEW: remaining LIBC/LIBC_N surface (157 symbols)
├── libc_provider.map          # 7 entries added; 2 duplicate misplacements removed
└── CMakeLists.txt             # provider_libc now builds both TUs
recon/symbols/                 # NEW: auditable symbol snapshot (see §6)
docs/PHASE_1_5_GATE.md         # this report
```

## 2. Full sources (changes)

All sources are in-tree; this section records every behavioural change.

### 2.1 `src/android_stubs/libc_provider.cpp` (append-only)

Added `struct addrinfo;` as an opaque forward declaration (the TU must not
include `<netdb.h>`: doing so pulls in glibc prototypes that conflict with the
file's stand-in signatures — `getaddrinfo`, `herror`, `send` etc.).

Four forwarders appended at the end of `extern "C"`:

```cpp
void freeaddrinfo(struct addrinfo* ai) { ... dlsym(RTLD_DEFAULT, "freeaddrinfo") ... }
const char* gai_strerror(int e) { ... dlsym(RTLD_DEFAULT, "gai_strerror") ... }
int getnameinfo(const struct sockaddr* sa, unsigned int salen, char* host,
                unsigned int hostlen, char* serv, unsigned int servlen, int flags) { ... }
int close(int fd) { ... dlsym(RTLD_DEFAULT, "close") ... }
```

The first three shared the same failure class: present in `libc_provider.map`
but never implemented (the §4.4 map/impl drift). `close` was missing from both
map and source despite being in the real lib's UND set.

### 2.2 `src/android_stubs/libc_provider_extra.cpp` (new TU)

Supplies the rest of the bionic surface in one attributable batch, after the
per-symbol probe loop demonstrated the remaining set is mechanical:

- 133 ordinary forwarders over `dlsym(RTLD_DEFAULT, ...)` (host glibc + libm
  are already global because the launcher links them).
- Variadic wrappers using the `v*` form (`fscanf`→`vfscanf`, `sscanf`/`vsscanf`→
  `vsscanf`, `syslog`→`vsyslog`) and `va_arg` where no `v*` exists (`open`,
  `fcntl`, `mremap`).
- Math surface requested through the LIBC version chain (`erff`, `erfcf`,
  `expm1`, `fmal`, `ilogb`, `llroundl`, `powl`, `remainderf`, `remquof`,
  `roundl`, `scalbn`, `sincos`, `sincosf`, `finitef`).
- bionic-only entry points implemented directly (no glibc equivalent):
  `__FD_SET_chk` / `__FD_CLR_chk` / `__FD_ISSET_chk`, `__stack_chk_fail`,
  `android_set_abort_message`, `arc4random_buf` (with zero-fill fallback),
  `__system_property_get` (property table mirroring `linker_shim.cpp`).
- Data objects bionic exports directly: `environ`, `optarg`, `optind`,
  `timezone`, `daylight`, `tzname`, `__sF`, `stdin`, `stdout`, `stderr`,
  `__stack_chk_guard`, `in6addr_any`, `in6addr_loopback`.

### 2.3 `src/android_stubs/libc_provider.map`

- Added to the `LIBC` global list: `android_set_abort_message`, `arc4random_buf`,
  `__cmsg_nxthdr`, `__ctype_get_mb_cur_max`, `daylight`, `difftime`, `fmal`.
- Removed `__write_chk` from the `LIBC` list — it was listed in both `LIBC` and
  `LIBC_N`. The linker assigns a symbol to the first version node that claims
  it, so the `LIBC_N` request failed while `LIBC` matched.
- Removed `__sendto_chk` from the `LIBC` list for the same reason; it belongs to
  `LIBC_O` (handoff §4.3).

### 2.4 `src/android_stubs/CMakeLists.txt`

`add_library(provider_libc SHARED libc_provider.cpp libc_provider_extra.cpp)`
— one shared object, one version script, so the version tags apply uniformly.

## 3. Build system

```bash
cd /home/xvolfic/roblox-android-executor
bash scripts/build.sh          # cmake configure + build
```

The extra TU originally carried `-Wbuiltin-declaration-mismatch` warnings on
loose stand-in prototypes (`exit`, `strpbrk`, etc.). Those were not cosmetic:
they flagged real ABI bugs. The ABI-correctness pass (§10) includes the real
system headers in the provider TUs and fixes every definition they flag, so the
build is now **warning-free**.

## 4. Integration notes / root causes this phase exposed

1. **Map/impl drift was the dominant failure**, exactly as §4.4 warned:
   `freeaddrinfo`, `gai_strerror`, `getnameinfo` were map-only; `close` was in
   neither. `freeaddrinfo` and `gai_strerror` sit in the netdb batch that the
   handoff had recorded as "resolved" (`gethostbyname` + netdb batch) — the
   batch was only partially implemented.
2. **Double-listed versioned symbols silently break the later node.** A symbol
   in both `LIBC` and `LIBC_N`/`LIBC_O` is exported with the first node only.
   This caused the `__write_chk, version LIBC_N` and `__sendto_chk, version
   LIBC_O` failures *after* the entire base `LIBC` set had already resolved.
3. **Version lookup is scope-wide.** The libc stub can satisfy math symbols the
   real lib nominally asks `libm.so` for, because binding matches symbol name +
   version name across the dlopen scope, not the DT_NEEDED soname. The audit in
   §6 confirms the exported version sets line up either way.
4. **Do not include `<netdb.h>` in the provider TU.** The stand-in prototypes
   are looser than glibc's and the include turns into a wall of conflicting
   declarations. An opaque `struct addrinfo;` forward declaration is enough.

## 5. UNVERIFIED checklist

- `// ABI-RISK:` struct-taking forwarders are pass-throughs over
  ABI-compatible pointer shapes, not layout-correct adapters (bionic vs glibc
  `sigaction`, `termios`, `msghdr`, `sockaddr`, `locale_t`). They are safe for
  the link gate; they are **not** proven for runtime calls.
- `environ`, `stdin`, `stdout`, `stderr`, `__sF`, `tzname`, `timezone`,
  `daylight`, `optarg`, `optind` are link-phase stand-ins with no synchronisation
  to host values yet.
- `in6addr_any` / `in6addr_loopback` are raw 16-byte objects with the correct
  observable values; layout is identical to any sane `struct in6_addr`.
- `getauxval` is forwarded but its return is narrowed to `int` in the stand-in;
  callers wanting 64-bit AT_* values need a follow-up.
- `__cmsg_nxthdr` and math forwarders were verified to resolve (loader accepted
  them) but not executed.

## 6. Auditable symbol snapshot

`recon/symbols/` (pinned to build `com.roblox.client 2.748.1527/22294`):

| file | contents |
|---|---|
| `und_ver.txt` | 418 versioned UND symbols (`name@LIBC[_N|_O]`) |
| `und_plain.txt` | 176 unversioned UND symbols |
| `nm_dyn.txt` | full `nm -D` of the real lib |
| `readelf_version_info.txt` | VERNEED / version definitions |
| `libc_provider.map`, `libm_provider.map`, `libdl_provider.map` | map snapshot |
| `probe_result.txt` | probe output proving the GLES boundary |
| `audit_result.txt` | required-vs-provided diff (empty missing set) |

Audit method:

```bash
nm -D --undefined-only recon/tmp/lib/x86_64/libroblox.so \
  | awk '{print $2}' | grep -E '@(LIBC|LIBC_N|LIBC_O)$' | sort -u > /tmp/required.txt

{ objdump -T build/android_stubs/libc.so
  objdump -T build/android_stubs/libm.so
  objdump -T build/android_stubs/libdl.so; } \
  | awk '$6 ~ /^(LIBC|LIBC_N|LIBC_O)$/ && $7 != "" {print $7"@"$6}' | sort -u > /tmp/provided.txt

comm -23 /tmp/required.txt /tmp/provided.txt     # must be empty
```

Result: `required=418`, `provided=465`, missing set **empty**.

**This is a presence check, not an ABI check.** The audit proves every
requested symbol name+version is exported; it does not prove the exported
function's prototype is correct. See §10 for the ABI-correctness pass that was
added after review, and note that the "418/418" line must not be read as
"418/418 correct".

## 7. Test harness (re-runnable)

```bash
cd /home/xvolfic/roblox-android-executor

# 1. build
bash scripts/build.sh

# 2. stub-only smoke — MUST stay green
bash tests/launcher_smoke_test.sh          # expect SMOKE_RC=0,
                                           # logs: __android_log_print, eglInitialize,
                                           # AAssetManager_create, JNI_OnLoad

# 3. real-lib probe — Phase 1.5 gate
bash scripts/try_real.sh x86_64            # expect exit 10 and:
                                           # undefined symbol: glBindRenderbuffer
```

Observed at gate:

```
[rbx_launcher] dlopen(.../libroblox.so) failed: ... undefined symbol: glBindRenderbuffer
try_real launcher exit=10
```

## 8. GATE

- [x] Build compiles (both provider TUs).
- [x] Stub smoke test green (`SMOKE_RC=0`).
- [x] Probe names **no** `LIBC`/`LIBC_N`/`LIBC_O` symbol.
- [x] Probe's next failure is outside the libc surface (`glBindRenderbuffer`).
- [x] Static audit: every versioned UND symbol is exported with the right version.
- [x] Symbol snapshot written under `recon/symbols/` against the build hash.
- [x] ABI-correctness pass complete; full build is **warning-free** (§10).

## 9. Stop and wait

Phase 1.5 is complete. Remaining known un-stubbed surface belongs to the stub
libraries (`gl*`/`egl*`, `ZSTD_trace_*`, `__gcov_*`, `__start/__stop_ls_rbx_dyninit*`,
Android-API data) and to Phase 2 (Atlas BSS offset dumper). Per the handoff this
report stops here; Phase 2 does not begin until the operator says go.

## 10. ABI correctness (added after review)

The original report claimed "full build is warning-free" and "418/418 versioned
UND symbols with correct versions". The first was false (the build carried
`-Wbuiltin-declaration-mismatch` warnings) and the second conflated presence
with ABI. This section records the correction.

### Method

`src/android_stubs/libc_provider.cpp` and `src/android_stubs/libm_provider.cpp`
now include the real `<string.h>`, `<stdlib.h>`, `<math.h>`. With the real
prototypes in scope, any wrong definition is a hard error (`conflicting` /
`ambiguating declaration`) or a `-Wbuiltin-declaration-mismatch` warning. The
build is now **warning-free**; that is the ABI check.

Two glibc header traps had to be handled by moving definitions to the
header-light `libc_provider_extra.cpp` (see HANDOFF §4.10):

- C++ const-overloads for `memchr`/`strchr`/`strrchr`/`strstr`/`strpbrk`.
- `__REDIRECT` of `strtol`/`strtoll`/`strtoul`/`strtoull` to `__isoc23_*`
  (a definition in a `<stdlib.h>` TU silently exports the `__isoc23_` name;
  `#undef` does not undo the asm alias).

### The 8 named ABI failures (Phase 2b blockers) — fixed

| function | was | now |
|---|---|---|
| `strpbrk` | `size_t strpbrk(const char*, const char*)` | `char* strpbrk(const char*, const char*)` |
| `exit` | `int exit(int)` | `[[noreturn]] void exit(int)` |
| `abort` | `void abort(void)` | `[[noreturn]] void abort(void)` |
| `_Exit` | `void _Exit(int)` | `[[noreturn]] void _Exit(int)` |
| `lround` | `double lround(double)` | `long lround(double)` |
| `llround` | `double llround(double)` | `long long llround(double)` |
| `lroundf` | `float lroundf(float)` | `long lroundf(float)` |
| `llroundf` | `float llroundf(float)` | `long long llroundf(float)` |
| `frexp` | `double frexp(double, double*)` | `double frexp(double, int*)` |
| `frexpf` | `float frexpf(float, float*)` | `float frexpf(float, int*)` |
| `nexttoward` | `double nexttoward(double, double)` | `double nexttoward(double, long double)` |
| `nexttowardf` | `float nexttowardf(float, float)` | `float nexttowardf(float, long double)` |

Impact of the originals: `frexp`/`frexpf` wrote 8/4 bytes into the caller's
4-byte `int` (buffer overwrite); the `lround` family returned the wrong register
class for an integer return.

### Additional wrong signatures the headers exposed — fixed

`realpath` (`char*`), `strxfrm` (3rd param `size_t`), `getenv` (`char*`),
`atoll` (`long long`), `atol` (`long`), `atof` (`double`), `strtof` (`float`),
`strtold` (`long double`), `qsort` (`void` return).

### Duplicate `__system_property_get` — resolved

`nm -D` showed both the launcher and `libc.so` exporting it. Now:
`rbx_system_property_get` in `linker_shim.cpp` is the one canonical table; the
launcher exports it via `-rdynamic`; the versioned
`__system_property_get@LIBC` in `libc_provider_extra.cpp` forwards to it via a
**weak** reference. Both lookup paths read the same table; if the provider is
loaded without the launcher, the weak ref is null and it reports "not found"
rather than inventing a second table. Documented in `docs/ARCHITECTURE.md`.

### Re-verification after the ABI pass

- Clean build, zero warnings.
- `SMOKE_RC=0`; property lookup still returns `34`.
- Audit still `required=418`, `provided=465`, missing empty.
- Probe still fails at `glBindRenderbuffer` (unchanged boundary).
