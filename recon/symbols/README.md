# Symbol surface snapshot

Pinned build: `com.roblox.client 2.748.1527/22294` (Phase 0 gate build).

These files make the real library's dynamic-symbol surface auditable and
reproducible. `/tmp` recon artifacts are ephemeral; this directory is the
durable copy.

| file | source |
|---|---|
| `und_ver.txt` | `nm -D --undefined-only ... \| awk '{print $2}' \| grep '@LIBC'` |
| `und_plain.txt` | `nm -D --undefined-only ...` names without a version |
| `nm_dyn.txt` | full `nm -D` of `recon/tmp/lib/x86_64/libroblox.so` |
| `readelf_version_info.txt` | `readelf -V` (VERNEED + verdefs) |
| `libc_provider.map`, `libm_provider.map`, `libdl_provider.map` | map copies at snapshot time |
| `probe_result.txt` | `bash scripts/try_real.sh x86_64` output at the Phase 1.5 gate |
| `audit_result.txt` | required-vs-provided versioned symbol diff (empty = pass) |

Regenerate with the real library present at `recon/tmp/lib/x86_64/libroblox.so`:

```bash
cd /home/xvolfic/roblox-android-executor
mkdir -p recon/symbols
nm -D recon/tmp/lib/x86_64/libroblox.so > recon/symbols/nm_dyn.txt
readelf -V recon/tmp/lib/x86_64/libroblox.so > recon/symbols/readelf_version_info.txt
nm -D --undefined-only recon/tmp/lib/x86_64/libroblox.so \
  | awk '{print $2}' | grep -E '@(LIBC|LIBC_N|LIBC_O)$' | sort -u \
  > recon/symbols/und_ver.txt
nm -D --undefined-only recon/tmp/lib/x86_64/libroblox.so \
  | awk '{print $2}' | grep -v '@' | grep -v '^$' | sort -u \
  > recon/symbols/und_plain.txt
cp src/android_stubs/*_provider.map recon/symbols/
```

Audit (must print nothing):

```bash
{ objdump -T build/android_stubs/libc.so
  objdump -T build/android_stubs/libm.so
  objdump -T build/android_stubs/libdl.so; } \
  | awk '$6 ~ /^(LIBC|LIBC_N|LIBC_O)$/ && $7 != "" {print $7"@"$6}' | sort -u \
  > /tmp/provided.txt
comm -23 recon/symbols/und_ver.txt /tmp/provided.txt
```
