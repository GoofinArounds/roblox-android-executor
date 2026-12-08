# Phase 3.8 — APK Manifest

**APK file:** `com.roblox.client_2.748.1527-22294_minAPI26(arm64-v8a,x86_64)(nodpi)_apkmirror.com.apk`
**Path:** `/var/home/xvolfic/Downloads/com.roblox.client_2.748.1527-22294_minAPI26(arm64-v8a,x86_64)(nodpi)_apkmirror.com.apk`
**sha256:** `6674ca356ed366c3b30f03112c859422e22cb436c850a48a04b6598f35fad786`
**Size:** 239,484,151 bytes
**Date recorded:** 2026-12-07

**Never modify this file.** sha256 recorded for integrity verification.

---

## Manifest Verification (to be performed)

| Check | Command | Expected | Result |
|-------|---------|----------|--------|
| Package name | `aapt dump badging <apk> \| grep package` | `package: name='com.roblox.client'` | — |
| Version name | `aapt dump badging <apk> \| grep versionName` | `versionName='2.748.1527'` | — |
| Version code | `aapt dump badging <apk> \| grep versionCode` | `versionCode='22294'` | — |
| minSdkVersion | `aapt dump badging <apk> \| grep minSdkVersion` | `minSdkVersion:26` | — |
| Target SDK | `aapt dump badging <apk> \| grep targetSdkVersion` | — | — |
| Signing cert | `keytool -printcert -jarfile <apk>` | Roblox Corporation | — |
| Native libs | `unzip -l <apk> \| grep 'lib/x86_64/'` | `lib/x86_64/libroblox.so` present | — |
| All native libs | `unzip -l <apk> \| grep 'lib/x86_64/lib'` | ~11 objects incl. `libbadcpu.so`, `libbacktrace-native.so`, `libzstd-jni-*.so` | — |

---

## Split APKs (Sober installation)

| Artifact | Path | sha256 |
|----------|------|--------|
| base.apk | `/var/home/xvolfic/.var/app/org.vinegarhq.Sober/data/sober/packages/x86_64/com.roblox.client/base.apk` | `2badef75db6f27724ed2c667fa5d5a4ab91c40fa425826bb00c5bfbd41de4f17` |
| split_config.x86_64.apk | `/var/home/xvolfic/.var/app/org.vinegarhq.Sober/data/sober/packages/x86_64/com.roblox.client/split_config.x86_64.apk` | `7e63861d8dff3963996660de7bd3f4c720e37fd91f60cd745cd297ac679a6161` |

**Never modify these files.**

---