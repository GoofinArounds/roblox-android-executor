# Phase 1.9 — Android capability surface, observation loop

**Status:** builder observation complete; verifier rerun pending.
**Entering state:** 1.8 COMPLETE (1.8rst PASSED/PARTIAL). Fixes `a6ea6ae`,
evidence `e5f7508`.
**Scope:** build the Android capability surface libroblox needs past its
startup asserts. This phase is an observation loop, not a linear fix.

---

## 1. Provenance

Probes were taken with the 1.9 diff applied on top of source base
`e5f7508`. The evidence commit records that diff.

```text
$ git rev-parse HEAD
e5f75082ea08194a42c86dfec1984a72c828209e
```

```text
$ git log --oneline -8
e5f7508 1.8rst evidence: Track A ABI audit (7 settled, jmp_buf BLOCKED), Track B=B2, 1.9 kickoff
a6ea6ae 1.8rst: translate bionic sigset_t/sigaction to host widths
f5b221e Phase 1.8q evidence: NEXT-WALL=OTHER (JNI HardAssert); C1-C4 and C5 FILE* fixed
584428f 1.8q: settle host-symbol resolution and bionic ABI forwarding
8b9213d Phase 1.8p evidence: H1-CONFIRMED bionic __sF FILE* into glibc fflush; verifier reprobe pending
8ddfeca Phase 1.8p: stub fflush must translate bionic __sF standard streams
04734cf Phase 1.8o evidence: H1-CONFIRMED pthread_t truncation; fix verified, new wall in fflush
3ea771e Phase 1.8o: pthread_getattr_np must not truncate 64-bit pthread_t
```

```text
$ sha256sum build/src/rbx_launcher
faca51a5a9e39c3ed83d8aa9b29806f62fb8978da8704432bd59a6470ea7ef57  build/src/rbx_launcher
$ sha256sum build/android_stubs/libc.so
f05136b0151dcc7e74894dbc78aea552d47e0868a5f93d5128afc0287349a7d9  build/android_stubs/libc.so
```

The published library is unchanged from 1.8rst:

```text
$ sha256sum recon/tmp/lib/x86_64/libroblox.unpacked.so
8711043e42fcd1380d681fecd3719488f9164aaece18b82f78460dc8cdc07a9b  recon/tmp/lib/x86_64/libroblox.unpacked.so
```

Load bases, printed by the final (Round 4) probe:

```text
=== 1_9 R4 BASE = 0x7fffeebc0000
=== 1_9 R4 SOLIB stub_base=0x7fffeeb5e000 glibc_base=0x7ffff79b8000
```

So `$b = 0x7fffeebc0000`, `SOLIB stub_base = 0x7fffeeb5e000`,
`SOLIB glibc_base = 0x7ffff79b8000`. The Round 1 and Round 2 probes used an
older glibc matcher (`/usr/lib64/libc.so.6`) and printed `glibc_base=0x0`;
the path is `/lib64/libc.so.6`, fixed from Round 3 onward. It does not affect
the Round 1/2 conclusions, which use only `$b` and the stub.

Per-round launcher hashes captured during the loop:

| Round | launcher sha256 | note |
|-------|-----------------|------|
| 1 | `b6aeb4f037ed084d687fb8840666dda1f5df67f6097a06cc350a7b61dff34910` | class provider only |
| 2 | `b20755296b4b8980e03a146cf2686f89c132ec1d39a3c0eecc7d057d97667f41` | + member IDs |
| 3 | not captured | build log `recon/logs/build_1_9_round3.log` |
| 4 | `faca51a5a9e39c3ed83d8aa9b29806f62fb8978da8704432bd59a6470ea7ef57` | final |

---

## 2. Design decision

1.8 was stub forwarding: make a bionic-shaped call reach a glibc-shaped
implementation with correct types. That class of work is exhausted.

1.9 is capability building: libroblox wants an Android runtime (JNI classes,
methods, strings, properties, assets, GL, media) that does not exist on the
host. Each capability is a targeted fake, never a real Android runtime.

**Budget:** 1–5 observe→implement→reprobe rounds. This report used 4.
**Hard stops:** `setjmp`/`longjmp`, real EGL context, `AMediaCodec_*`,
`libbinder`, loading `/system/lib64/*.so`, and `Runtime.exec()` for ART. If
any is demanded, stop and report. None was demanded.

Each round: one capability area, one probe, pasted log, pasted diff, explicit
next-wall decision.

---

## 3. Capability priority table

| Priority | Capability | Status in this phase |
|----------|------------|----------------------|
| 1 | JNI class provider (`FindClass`, `GetObjectClass`, `GetSuperclass`, `IsSameObject`, `IsAssignableFrom`) | IMPLEMENTED (Round 1) |
| 2 | JNI member IDs (`GetMethodID`, `GetStaticMethodID`, `GetFieldID`, `GetStaticFieldID`) | IMPLEMENTED (Round 2) |
| 3 | JNI invocation (`Call*Method`, `CallStatic*Method`) | IMPLEMENTED (Round 3) |
| 4 | JNI strings (`NewStringUTF`, `GetStringUTFChars`, lengths) + field getters | IMPLEMENTED (Round 4) |
| 5 | Object/array construction | DEFERRED (never demanded) |
| 6 | Exception handling | ALREADY PRESENT (verified, not extended) |
| 7 | Android system properties | DEFERRED (never demanded) |
| 8 | Asset manager | DEFERRED (never demanded) |
| 9 | `__android_log_print` / `ALooper` | ALREADY PRESENT / DEFERRED |
| 10 | `jmp_buf`, EGL, media, binder, `.so` loader, ART | OUT OF SCOPE (hard stop) |

Type dispatch uses five disjoint token ranges: classes `0x7000_0000`,
methods `0x7100_0000`, fields `0x7200_0000`, objects `0x7300_0000`, strings
`0x7400_0000`. Every token is an integer handle, never a host pointer.

---

## 4. Round 1 — JNI class provider (Priority 1)

Probe: `recon/logs/probe_1_9_round1.gdb`, log
`recon/logs/probe_1_9_round1.log` (build sha `b6aeb4f0…`).

`FindClass` previously returned null by design. It now interns a non-null
class token per name:

```diff
-jclass host_native_FindClass(JNIEnv, const char*) {
-    // UNVERIFIED: no host class loader exists in the Phase 1 stand-in.
-    return nullptr;
+jclass host_native_FindClass(JNIEnv, const char* name) {
+    // Phase 1.9 class provider: intern a non-null token per class name.
+    return reinterpret_cast<jclass>(intern_class(name));
+}
+
+jclass host_native_GetObjectClass(JNIEnv, jobject obj) {
+    const uintptr_t v = reinterpret_cast<uintptr_t>(obj);
+    if (v == 0) {
+        return nullptr;
+    }
+    if (is_class_token(v)) {
+        return reinterpret_cast<jclass>(intern_class("java/lang/Class"));
+    }
+    return reinterpret_cast<jclass>(intern_class("java/lang/Object"));
+}
+
+jclass host_native_GetSuperclass(JNIEnv, jclass) {
+    return reinterpret_cast<jclass>(intern_class("java/lang/Object"));
+}
+
+jboolean host_native_IsAssignableFrom(JNIEnv, jclass, jclass) {
+    // Phase 1.9: permissive stand-in; the mock hierarchy is not modelled yet.
+    return JNI_TRUE;
 }
```

Observed class requests (partial; the probe caps printing at 20):

```text
=== 1_9 R1-FindClass #1 name='com/roblox/engine/jni/locale/NativeLocaleJavaInterface'
=== 1_9 R1-FindClass #2 name='com/roblox/engine/jni/user/NativeUserJavaInterface'
=== 1_9 R1-FindClass #3 name='com/roblox/universalapp/logging/LoggingProtocol'
=== 1_9 R1-FindClass #4 name='com/roblox/engine/jni/NativeGLJavaInterface'
=== 1_9 R1-FindClass #5 name='com/snapchat/djinni/NativeObjectManager'
=== 1_9 R1-FindClass #6 name='java/lang/ClassLoader'
...
=== 1_9 R1-FindClass CAP-20
[Inferior 1 (process 39681) exited normally]
```

The 1.8rst wall was a `SIGTRAP` on `int3` with `RIP-BASE = 0x6a53eb5`. Round 1
instead reaches normal exit:

```text
=== 1_9 R1-FindClass #20 name='com/roblox/universalapp/messagebus/Connection'
=== 1_9 R1-FindClass CAP-20
[Inferior 1 (process 39681) exited normally]
=== 1_9 R1 STOP ===
recon/logs/probe_1_9_round1.gdb:124: Error in sourced command file:
No registers.
```

The trailing "No registers" is the probe script trying to print registers after
the inferior has already exited; the decisive line is `exited normally`, which
did not happen at `0x6a53eb5`.

**Next-wall decision:** `class-provider-done`. The class-loader HardAssert is
cleared; no new crash. Round 2 proceeds to the next capability (member IDs).

---

## 5. Round 2 — JNI member IDs (Priority 2)

Probe: `recon/logs/probe_1_9_round2.gdb`, log
`recon/logs/probe_1_9_round2.log` (build sha `b2075529…`).

Method/field IDs are now interned per `(kind, clazz, name, signature)`:

```diff
-jmethodID host_native_GetMethodID(JNIEnv, jclass, const char*, const char*) {
-    return nullptr;
+jmethodID host_native_GetMethodID(JNIEnv, jclass clazz, const char* name, const char* sig) {
+    return reinterpret_cast<jmethodID>(
+        intern_member(MemberKind::Method, reinterpret_cast<uintptr_t>(clazz), name, sig));
+}
+
+jmethodID host_native_GetStaticMethodID(JNIEnv, jclass clazz, const char* name, const char* sig) {
+    return reinterpret_cast<jmethodID>(
+        intern_member(MemberKind::StaticMethod, reinterpret_cast<uintptr_t>(clazz), name, sig));
+}
+
+jfieldID host_native_GetFieldID(JNIEnv, jclass clazz, const char* name, const char* sig) {
+    return reinterpret_cast<jfieldID>(
+        intern_member(MemberKind::Field, reinterpret_cast<uintptr_t>(clazz), name, sig));
+}
+
+jfieldID host_native_GetStaticFieldID(JNIEnv, jclass clazz, const char* name, const char* sig) {
+    return reinterpret_cast<jfieldID>(
+        intern_member(MemberKind::StaticField, reinterpret_cast<uintptr_t>(clazz), name, sig));
 }
```

The class-loader path now gets a real method ID (`mid=0x710000f0`) instead of
null:

```text
=== 1_9 R2-GetMethodID #1 clazz=0x70000060 name='getClassLoader' sig='()Ljava/lang/ClassLoader;'
=== 1_9 R2-CallObjectMethod #1 obj=0x70000050 mid=0x710000f0
=== 1_9 R2-FindClass #6 name='java/lang/ClassLoader'
=== 1_9 R2-GetMethodID #2 clazz=0x70000070 name='loadClass' sig='(Ljava/lang/String;)Ljava/lang/Class;'
```

Two of the three lookup warnings disappear. Round 1:

```text
[liblog] W JNIMain: Failed to find the LoggingProtocol::getProcessTimestamp method, process timestamps will be inaccurate. Check proguard config.
[liblog] W JNIMain: DeviceStaticParams is null.
[liblog] E rbx.jni: cant find method MediaCodecInfoUtils.getVideoCodecs
```

Round 2:

```text
[liblog] D JNIMain: TelemetryProtocol::setProcessTimeOverride: 0
[liblog] W JNIMain: DeviceStaticParams is null.
```

The remaining gap is that `getDeviceStaticParams` returns null because the
invocation slots are still unimplemented.

```text
=== 1_9 R2-GetStaticMethodID #14 clazz=0x70000040 name='getDeviceStaticParams' sig='()Lcom/roblox/engine/jni/model/DeviceStaticParams;'
=== 1_9 SUMMARY ===
ROUND: 2
STOP-SIGNAL: 0
STOP-CLASS: exited
CALL-COUNT: {'FindClass': 23, 'GetStaticMethodID': 48, 'GetObjectClass': 2, 'GetMethodID': 4, 'CallObjectMethod': 2}
NEXT-WALL-CLASS: exited
```

**Next-wall decision:** `jni-method`. The class and member lookups succeed,
but `CallStaticObjectMethod`/`getDeviceStaticParams` returns null. Round 3
builds the invocation layer.

---

## 6. Round 3 — JNI invocation (Priority 3)

Probe: `recon/logs/probe_1_9_round3.gdb`, log
`recon/logs/probe_1_9_round3.log`.

Object-returning calls yield one shared non-null token; scalar and void calls
return zero and do nothing:

```diff
+jobject host_native_CallObject(JNIEnv, jobject, jmethodID, ...) {
+    return reinterpret_cast<jobject>(kObjectToken);
+}
+
+jboolean host_native_CallBoolean(JNIEnv, jobject, jmethodID, ...) {
+    return JNI_FALSE;
+}
...
+jint host_native_CallInt(JNIEnv, jobject, jmethodID, ...) {
+    return 0;
+}
+
+jlong host_native_CallLong(JNIEnv, jobject, jmethodID, ...) {
+    return 0;
+}
...
+void host_native_CallVoid(JNIEnv, jobject, jmethodID, ...) {}
```

The virtual and static families are wired three variants at a time (plain, V,
A); the static family is 80 slots after the virtual one:

```diff
+        for (const auto& w : wires) {
+            for (int i = 0; i < 3; ++i) {
+                g_host_native.slots[w.base + i] = w.fn;
+                g_host_native.slots[w.base + 80 + i] = w.fn;
+            }
+        }
```

`getDeviceStaticParams` now returns a non-null object, and libroblox stops
logging it as null and starts reading its fields:

```text
=== 1_9 R3-GetStaticMethodID #14 clazz=0x70000040 name='getDeviceStaticParams' sig='()Lcom/roblox/engine/jni/model/DeviceStaticParams;'
=== 1_9 R3-CallObject #1 obj=0x70000040 mid=0x710000e0
=== 1_9 R3-GetFieldID #1 clazz=0x70000050 name='osVersion' sig='Ljava/lang/String;'
=== 1_9 R3-GetFieldID #2 clazz=0x70000050 name='deviceName' sig='Ljava/lang/String;'
=== 1_9 R3-GetFieldID #3 clazz=0x70000050 name='appVersion' sig='Ljava/lang/String;'
=== 1_9 R3-GetFieldID #4 clazz=0x70000050 name='manufacturer' sig='Ljava/lang/String;'
=== 1_9 R3-GetFieldID #5 clazz=0x70000050 name='deviceSku' sig='Ljava/lang/String;'
=== 1_9 R3-GetFieldID #6 clazz=0x70000050 name='appBuildVariant' sig='Ljava/lang/String;'
=== 1_9 R3-GetFieldID #7 clazz=0x70000050 name='cpu64Bit' sig='Z'
=== 1_9 R3-GetFieldID #8 clazz=0x70000050 name='socModel' sig='Ljava/lang/String;'
```

`DeviceStaticParams is null` is gone:

```text
=== 1_9 SUMMARY ===
ROUND: 3
STOP-SIGNAL: 0
STOP-CLASS: exited
CALL-COUNT: {'FindClass': 23, 'GetStaticMethodID': 48, 'CallLong': 1, 'CallObject': 3, 'GetFieldID': 8, 'GetMethodID': 4}
NEXT-WALL-CLASS: exited
```

**Next-wall decision:** `jni-method` (field access). The fields are looked up
but the getters are not implemented yet, so all eight reads return zero.
Round 4 adds field getters and string interning.

---

## 7. Round 4 — JNI fields and strings (Priority 4)

Probe: `recon/logs/probe_1_9_round4.gdb`, log
`recon/logs/probe_1_9_round4.log` (final build sha `faca51a5…`).

Field getters map the observed `DeviceStaticParams` names to plausible values,
and unknown object fields fall back to the shared object token:

```diff
+const char* plausible_string_field(const std::string& name) {
+    if (name == "osVersion") return "11";
+    if (name == "deviceName") return "roblox-android-executor";
+    if (name == "appVersion") return "2.748.1527";
+    if (name == "manufacturer") return "generic";
+    if (name == "deviceSku") return "generic_x86_64";
+    if (name == "appBuildVariant") return "release";
+    if (name == "socModel") return "x86_64";
+    return nullptr;
+}
+
+jobject host_native_GetObjectField(JNIEnv, jobject, jfieldID fid) {
+    MemberDesc d;
+    if (member_info(reinterpret_cast<uintptr_t>(fid), d)) {
+        if (const char* v = plausible_string_field(d.name)) {
+            return reinterpret_cast<jobject>(intern_string(v));
+        }
+    }
+    return reinterpret_cast<jobject>(kObjectToken);
+}
+
+jboolean host_native_GetBooleanField(JNIEnv, jobject, jfieldID fid) {
+    MemberDesc d;
+    if (member_info(reinterpret_cast<uintptr_t>(fid), d) && d.name == "cpu64Bit") {
+        return JNI_TRUE;
+    }
+    return JNI_FALSE;
+}
```

Strings are interned into a node-based map so `GetStringUTFChars` returns a
stable `c_str()` pointer:

```diff
+uintptr_t intern_string(const char* s) {
+    const std::string key = (s != nullptr) ? s : "";
+    ...
+    const uintptr_t token = kStringTokenBase + (store.size() + 1) * 0x10ull;
+    store.emplace(token, key);
+    ids.emplace(key, token);
+    return token;
+}
+
+const char* host_native_GetStringUTFChars(JNIEnv, jstring s, jboolean*) {
+    const std::string* p = string_from_token(reinterpret_cast<uintptr_t>(s));
+    return (p != nullptr) ? p->c_str() : "";
+}
```

The library reads all eight fields and converts seven strings through
`GetStringUTFChars` (tokens `0x74000010` … `0x74000070`):

```text
=== 1_9 R4-GetObjectField #1 obj=0x73000000 fid=0x720000f0
=== 1_9 R4-GetStringUTFChars #1 jstr=0x74000010
=== 1_9 R4-GetObjectField #2 obj=0x73000000 fid=0x72000100
=== 1_9 R4-GetStringUTFChars #2 jstr=0x74000020
=== 1_9 R4-GetObjectField #3 obj=0x73000000 fid=0x72000110
=== 1_9 R4-GetStringUTFChars #3 jstr=0x74000030
=== 1_9 R4-GetObjectField #4 obj=0x73000000 fid=0x72000120
=== 1_9 R4-GetStringUTFChars #4 jstr=0x74000040
=== 1_9 R4-GetObjectField #5 obj=0x73000000 fid=0x72000130
=== 1_9 R4-GetStringUTFChars #5 jstr=0x74000050
=== 1_9 R4-GetObjectField #6 obj=0x73000000 fid=0x72000140
=== 1_9 R4-GetStringUTFChars #6 jstr=0x74000060
=== 1_9 R4-GetBooleanField #1 obj=0x73000000 fid=0x72000150
=== 1_9 R4-GetObjectField #7 obj=0x73000000 fid=0x72000160
=== 1_9 R4-GetStringUTFChars #7 jstr=0x74000070
```

Only the benign telemetry log line remains:

```text
[liblog] D JNIMain: TelemetryProtocol::setProcessTimeOverride: 0
```

The library then continues past the device-info path and looks up further
classes (`NativeTextBoxInfo`, `NativePurchaseContext`, `WebRtcAudioManager`),
then `JNI_OnLoad` returns and the launcher exits 0:

```text
=== 1_9 R4-FindClass #21 name='com/roblox/engine/jni/model/NativeTextBoxInfo'
=== 1_9 R4-FindClass #22 name='com/roblox/engine/jni/autovalue/NativePurchaseContext'
=== 1_9 R4-FindClass #23 name='org/webrtc/voiceengine/WebRtcAudioManager'
[Inferior 1 (process 46993) exited normally]
```

**Next-wall decision:** `other`. There is no crash and no unimplemented JNI
call on the observed path. The native startup completes through `JNI_OnLoad`;
progress past this point needs an app-bootstrap driver (a Java/Activity
substitute that calls the exported `nativeAppBridge*` entry points), which is
outside the JNI capability set and outside this phase.

---

## 8. What was built

| Area | Verdict | Evidence |
|------|---------|----------|
| Class provider | IMPLEMENTED | Round 1: 20+ class tokens, `class-provider-done` |
| Class identity | IMPLEMENTED | `GetObjectClass`, `GetSuperclass`, `IsSameObject`, `IsAssignableFrom` wired |
| Member IDs | IMPLEMENTED | Round 2: `mid=0x710000f0`, two lookup warnings cleared |
| Invocation | IMPLEMENTED | Round 3: `getDeviceStaticParams` non-null, 8 field lookups |
| Fields | IMPLEMENTED | Round 4: 8 field reads, `DeviceStaticParams is null` cleared |
| Strings | IMPLEMENTED | Round 4: 7 `GetStringUTFChars` tokens, plausible values |
| Exceptions | ALREADY PRESENT | `ExceptionOccurred/Clear/Check` retain the 1.8 behaviour |
| Logging | ALREADY PRESENT | `liblog` forwards; only a `D` line remains |

No capability in this table required a host pointer to be exposed to
libroblox; all handles are the token ranges in §3. The full net diff against
`e5f7508` is saved in `recon/logs/diff_1_9.txt` (447 insertions, 6 deletions).

---

## 9. What was NOT built

| Area | Verdict | Reason / evidence |
|------|---------|-------------------|
| Object/array construction (Priority 5) | DEFERRED | No `NewObject*`/`New*Array` call was observed; `CALL-COUNT` in Rounds 1–4 has none |
| System properties (Priority 7) | DEFERRED | `SYSTEM-PROPERTY-UNIQUE: []` in every round |
| Asset manager (Priority 8) | DEFERRED | `ASSET-OPEN-UNIQUE: []` in every round |
| `ALooper`/input (Priority 9) | DEFERRED | No `ALooper_*` call observed before exit |
| `setjmp`/`longjmp` | HARD STOP, not hit | The process exits normally; no `setjmp`/`longjmp` breakpoint fired |
| Real EGL/GLES context | HARD STOP, not hit | No `eglCreateContext`/`eglMakeCurrent` before exit |
| `AMediaCodec_*`/`AMediaExtractor_*` | HARD STOP, not hit | No media call observed before exit |
| `libbinder` / `.so` loader / ART | HARD STOP, not hit | No binder or dynamic-loader call observed before exit |

A dedicated hard-stop probe (`recon/logs/probe_1_9_hardstop.gdb`, log
`recon/logs/probe_1_9_hardstop.log`) sets breakpoints on the stub
`setjmp`/`longjmp`, the EGL context-entry points, the `AMediaCodec` entry
points, the asset manager, and `ALooper`, then runs the final launcher:

```text
=== 1_9 HS-BP setjmp                               *0x7fffeeb708a0
=== 1_9 HS-BP longjmp                              *0x7fffeeb70ae0
=== 1_9 HS-BP eglCreateContext                     *0x7fffeeba3370
=== 1_9 HS-BP eglMakeCurrent                       *0x7fffeeba3500
=== 1_9 HS-BP AMediaCodec_createDecoderByType      *0x7fffeebaf170
=== 1_9 HS-BP AAssetManager_open                   *0x7fffeebbd140
=== 1_9 HS-BP ALooper_prepare                      *0x7fffeebbd4a0
...
=== 1_9 HS STOP-SIGNAL = 0
=== 1_9 HS HITS = {}
=== 1_9 HS HARDSTOP-HIT = []
=== 1_9 HS PRIORITY-7-8-HIT = []
=== 1_9 HS VERDICT = NO-HARDSTOP-CALL
```

`AMediaExtractor_setDataSource` is not exported by the current media stub
(`HS-NOSYM`); the `AMediaCodec` entry points that are exported were
instrumented and did not fire. The absence of these calls is not proof they
will never occur; it is proof that the observed `JNI_OnLoad` path does not
demand them. A driver that enters the app loop may.

---

## 10. Final NEXT-WALL-CLASS

Summary block from the final round:

```text
=== 1_9 SUMMARY ===
ROUND: 4
HEAD: e5f75082ea08194a42c86dfec1984a72c828209e
STOP-SIGNAL: 0
STOP-RIP-BASE: 0x0
STOP-CLASS: exited
FINDCLASS-UNIQUE: ['com/roblox/engine/jni/locale/NativeLocaleJavaInterface', 'com/roblox/engine/jni/user/NativeUserJavaInterface', 'com/roblox/universalapp/logging/LoggingProtocol', 'com/roblox/engine/jni/NativeGLJavaInterface', 'com/snapchat/djinni/NativeObjectManager', 'java/lang/ClassLoader', 'com/roblox/engine/jni/reporter/SessionReporterJavaInterface', 'org/fmod/AudioDevice', 'org/fmod/MediaCodec', 'org/fmod/FMOD', 'com/roblox/engine/jni/video/MediaCodecInfoUtils', 'com/roblox/engine/jni/util/NetworkUtils', 'com/roblox/engine/jni/memstorage/Connection', 'com/roblox/universalapp/messagebus/Connection', 'com/roblox/engine/jni/model/NativeTextBoxInfo', 'com/roblox/engine/jni/autovalue/NativePurchaseContext', 'org/webrtc/voiceengine/WebRtcAudioManager']
GETMETHODID-UNIQUE: [['0x70000010', 'getLocale', '()Ljava/lang/String;'], ['0x70000010', 'getRobloxLocale', '()Ljava/lang/String;'], ['0x70000010', 'getGameLocale', '()Ljava/lang/String;'], ['0x70000020', 'getUserId', '()J'], ['0x70000020', 'getIsUnder13', '()Z'], ['0x70000020', 'getUsername', '()Ljava/lang/String;'], ['0x70000020', 'getDisplayName', '()Ljava/lang/String;'], ['0x70000020', 'getAlternateName', '()Ljava/lang/String;'], ['0x70000020', 'getPlatformName', '()Ljava/lang/String;'], ['0x70000020', 'getMembershipType', '()I'], ['0x70000020', 'getHasRobloxSubscription', '()Z'], ['0x70000020', 'getTheme', '()Ljava/lang/String;'], ['0x70000030', 'getProcessTimestamp', '()J'], ['0x70000040', 'getDeviceStaticParams', '()Lcom/roblox/engine/jni/model/DeviceStaticParams;'], ['0x70000070', 'getClassLoader', '()Ljava/lang/ClassLoader;'], ['0x70000080', 'loadClass', '(Ljava/lang/String;)Ljava/lang/Class;'], ['0x70000090', 'getFilesDir', '()Ljava/lang/String;'], ['0x70000090', 'setEventTrackingGoogleAnalytics', '(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;J)V'], ['0x70000090', 'getAppVersion', '()Ljava/lang/String;'], ['0x70000090', 'getLastLoggedInUser', '()Ljava/lang/String;'], ['0x70000090', 'getLastLoggedInUserId', '()Ljava/lang/String;'], ['0x70000090', 'sendSessionReport', '(Ljava/lang/String;Ljava/lang/String;)V'], ['0x700000d0', 'getVideoCodecs', '()[Lcom/roblox/engine/jni/video/VideoCodecCapability;'], ['0x700000d0', 'hevcHardwareEncodingSupported', '(III)Z'], ['0x70000080', 'findClass', '(Ljava/lang/String;)Ljava/lang/Class;'], ['0x70000040', 'showKeyboard', '(JZ[BLcom/roblox/engine/jni/model/NativeTextBoxInfo;)V'], ['0x70000040', 'hideKeyboard', '()V'], ['0x70000040', 'promptNativePurchase', '(JLjava/lang/String;Ljava/lang/String;)V'], ['0x70000040', 'promptNativePurchase', '(JLjava/lang/String;)V'], ['0x70000040', 'promptNativePurchaseWithPayload', '(JLjava/lang/String;Ljava/lang/String;)V'], ['0x70000040', 'promptNativePurchaseWithPaymentSessionId', '(JLjava/lang/String;Ljava/lang/String;Ljava/lang/String;)V'], ['0x70000040', 'promptNativePurchaseWithPaymentSessionId', '(JLjava/lang/String;Ljava/lang/String;)V'], ['0x70000040', 'promptNativePurchaseWithContext', '(JLjava/lang/String;Lcom/roblox/engine/jni/autovalue/NativePurchaseContext;)V']]
GETFIELDID-UNIQUE: [['0x70000050', 'osVersion', 'Ljava/lang/String;'], ['0x70000050', 'deviceName', 'Ljava/lang/String;'], ['0x70000050', 'appVersion', 'Ljava/lang/String;'], ['0x70000050', 'manufacturer', 'Ljava/lang/String;'], ['0x70000050', 'deviceSku', 'Ljava/lang/String;'], ['0x70000050', 'appBuildVariant', 'Ljava/lang/String;'], ['0x70000050', 'cpu64Bit', 'Z'], ['0x70000050', 'socModel', 'Ljava/lang/String;']]
CALL-COUNT: {'FindClass': 23, 'GetStaticMethodID': 48, 'CallLong': 1, 'CallObject': 3, 'GetFieldID': 8, 'GetObjectField': 7, 'GetStringUTFChars': 7, 'GetBooleanField': 1, 'GetMethodID': 4}
NEWSTRING-UNIQUE: []
STRING-UTFCHARS-TOKENS: [1946157072, 1946157088, 1946157104, 1946157120, 1946157136, 1946157152, 1946157168]
SYSTEM-PROPERTY-UNIQUE: []
ASSET-OPEN-UNIQUE: []
NEXT-WALL-CLASS: other
NEXT-WALL-EVIDENCE: stop=0 rip-base=0x0 fields=8 newstrings=0 utfchars=7
```

**`NEXT-WALL-CLASS = other`.** The class-loader HardAssert is cleared and the
native startup path runs to `JNI_OnLoad` completion with no crash. The next
obstacle is not a JNI function: it is the absence of a Java-side app driver
that would invoke the exported `nativeAppBridge*` entries after
`JNI_OnLoad` returns. That is a new capability (`app-bootstrap-driver`), not
one of Priorities 1–9.

---

## 11. Build and tests

Clean build of the final round:

```text
[ 94%] Built target jni_shim
[ 97%] Linking CXX executable rbx_launcher
[100%] Built target rbx_launcher
```

Full suite:

```text
Test project /var/home/xvolfic/roblox-android-executor/build
    Start 1: extract_recon_selftest
1/6 Test #1: extract_recon_selftest ...........   Passed    0.22 sec
    Start 2: launcher_smoke_test
2/6 Test #2: launcher_smoke_test ..............   Passed    0.96 sec
    Start 3: offset_dumper_smoke_test
3/6 Test #3: offset_dumper_smoke_test .........   Passed    0.42 sec
    Start 4: gles_stub_test
4/6 Test #4: gles_stub_test ...................   Passed    0.16 sec
    Start 5: unpack_relocs_test
5/6 Test #5: unpack_relocs_test ...............   Passed    5.89 sec
    Start 6: flags_check
6/6 Test #6: flags_check ......................   Passed    0.24 sec

100% tests passed out of 6

Total Test time (real) =   7.89 sec
```

Saved in `recon/logs/build_1_9_round4.log` and `recon/logs/ctest_1_9.log`.

---

## 12. Verifier rerun (must be completed by the verifier)

- [ ] `git rev-parse HEAD` is the 1.9 evidence commit (the commit containing
      this document). `git status` shows no modified or staged files; the only
      untracked entries are the pre-existing 1.8 scratch logs
      (`probe_1_8l2.*`, `probe_1_8q_trap.log`, `run_1_8q_smoke*`), which are
      not part of 1.9.
- [ ] `sha256sum build/src/rbx_launcher` is
      `faca51a5a9e39c3ed83d8aa9b29806f62fb8978da8704432bd59a6470ea7ef57`.
- [ ] `sha256sum build/android_stubs/libc.so` is
      `f05136b0151dcc7e74894dbc78aea552d47e0868a5f93d5128afc0287349a7d9`.
- [ ] `ctest --test-dir build --output-on-failure` prints
      `100% tests passed out of 6`.
- [ ] `probe_1_9_round4.gdb` reproduces `STOP-SIGNAL: 0`, 7
      `GetStringUTFChars` tokens, and the 8 `DeviceStaticParams` field IDs.
- [ ] `probe_1_9_round1.gdb` (historical, class-provider-only build) or the
      Round 4 probe shows no `HardAssert` at `$b + 0x6a53eb5`.
- [ ] §10 `NEXT-WALL-CLASS = other` (no app driver) is acknowledged as the
      next phase's input; 1.9a is not pre-written by the builder.

The builder leaves this section unchecked and does **not** stamp PASSED.
