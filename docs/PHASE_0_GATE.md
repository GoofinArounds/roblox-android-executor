# Phase 0 Gate Report — Scaffold + Recon Extraction

**Status:** PASSED

**Build hash pinned:** `com.roblox.client 2.748.1527/22294`
`libroblox.so` sha256: `ca6822c705888047e066bb9cfbb883cf316cc75a324680aff0cbd2b554771ab4`

---

## 1. Scope

Phase 0 is scaffold + recon extraction:

- Scaffold the repository (CMake, C++20, tests, CI).
- Extract symbols, offsets, and ELF facts from the real Roblox Android APK's `libroblox.so`.
- Pin all facts to the build hash `com.roblox.client 2.748.1527/22294`.
- No process is launched, attached to, or injected. Static file analysis only.

---

## 2. Verified facts (reproducible evidence)

| Fact | Evidence | Location |
|------|----------|----------|
| `libroblox.so` is ELF x86-64 SHARED, Android 26, NDK r28c, stripped | `readelf -h`, `readelf -d` | `recon/symbols/` |
| SONAME `libroblox.so`, BIND_NOW | `readelf -d` | `recon/symbols/` |
| `JNI_OnLoad@@LIBROBLOX` exported | `nm -D --defined-only` | `recon/symbols/nm_dyn.txt` |
| 595 UND dynamic symbols | `nm -D --undefined-only` | `recon/und_full.txt` |
| Version needs: `LIBC`, `LIBC_N`, `LIBC_O` | `readelf -V` | `docs/ARCHITECTURE.md` §6 |
| 74 GLES2 UND symbols | `nm -D` | `recon/gles2_und.txt` |
| 17 EGL UND symbols | `nm -D` | `recon/egl_und.txt` |
| 23 OBJECT imports | `nm -D` | `recon/und_object.txt` |
| 13 versioned libc data symbols | `nm -D` | `recon/und_libc_versioned.txt` |
| 11 WEAK unresolved (not blockers) | `nm -D` | `recon/und_unresolved.txt` |
| `libroblox.so` sha256 matches manifest | `sha256sum` | `versions/ca6822c7...71ab4.json` |
| Build hash `com.roblox.client 2.748.1527/22294` not published on rbxoffsets.com | HTTP 200 cross-reference | `versions/...71ab4.json` §cross_reference |
| No cross-library symbol collisions in this build | `symbol_collisions` scan | `docs/ARCHITECTURE.md` §8 |

---

## 3. Gate criteria

- [x] `libroblox.so` sha256 pinned and recorded in manifest
- [x] All 595 UND dynamic symbols enumerated
- [x] Bionic version tags (`LIBC`, `LIBC_N`, `LIBC_O`) confirmed
- [x] GLES2 (74) and EGL (17) UND symbol sets enumerated
- [x] DATA imports (23 OBJECT) enumerated
- [x] Cross-reference reached live endpoint (HTTP 200), confirmed 2.748.1527 not published
- [x] No cross-library symbol collisions
- [x] Static analysis only — no process launched, attached, or injected

---

## 4. Reproduction instructions

```bash
cd /var/home/xvolfic/roblox-android-executor

# Verify sha256 of the real library
sha256sum recon/tmp/lib/x86_64/libroblox.so
# Expected: ca6822c705888047e066bb9cfbb883cf316cc75a324680aff0cbd2b554771ab4

# Enumerate UND symbols
nm -D --undefined-only recon/tmp/lib/x86_64/libroblox.so | wc -l
# Expected: 595

# Check version needs
readelf -V recon/tmp/lib/x86_64/libroblox.so | grep -A5 'Version needs'

# Run the recon extraction self-test
python3 recon/extract_recon.py --self-test
# Expected: exit 0
```

---

## 5. Limitations

- Phase 0 is static analysis only. No claims are made about runtime behavior.
- The `libroblox.so` file itself is not tracked in Git (it is a binary artifact under `recon/tmp/`, ignored by `.gitignore`). The sha256 is pinned in the manifest.
- Facts are build-hash pinned to `ca6822c7…71ab4`; they do not transfer to other builds.

---

## 6. Git provenance

- Checkpoint branch: `checkpoint/pre-autonomous-work` at `344e9482b2d283ae598d96cb6e8bd755ef23ed27`
- Working branch: `work/phase-3-investigation`
