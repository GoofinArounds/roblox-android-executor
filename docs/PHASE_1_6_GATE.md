# Phase 1.6 Gate Report — headless GLES2/EGL stub surface

_Date: 2026-12-01. Build pin: `com.roblox.client 2.748.1527/22294`._
_Target: `recon/tmp/lib/x86_64/libroblox.so`, sha256 `ca6822c705888047e066bb9cfbb883cf316cc75a324680aff0cbd2b554771ab4`._
_ToS note: this project is against Roblox ToS and carries ban risk on any account used with it._

**Verdict: PASSED.** Every `libGLESv2.so` and `libEGL.so` undefined symbol is now
exported with a Khronos-header-checked prototype, and the real `libroblox.so`
binds 89 of the 91 at load time (the remaining two are data-referenced `GLOB_DAT`
entries trapped behind the packed relocations — §6c, §7). The old boundary —
`undefined symbol: glBindRenderbuffer` — is gone. The new boundary is a loader
format wall, not a graphics one: `libroblox.so` uses **bionic packed
relocations** (`DT_ANDROID_RELA`, APS2), which glibc's `ld.so` does not process,
so the 584,638 non-PLT relocations are never applied and the first `.init_array`
slot is still zero when the loader calls it. See §7.

Phase 2b and Phase 3 are **not started** (§9).

---

## 1. Files touched

```
recon/gles2_und.txt                 # NEW: 74 GLES2 UND symbols
recon/egl_und.txt                   # NEW: 17 EGL UND symbols
src/android_stubs/gles2_provider.cpp  # NEW: replaces glesv2_stub.cpp
src/android_stubs/egl_provider.cpp    # NEW: replaces egl_stub.cpp
src/android_stubs/glesv2_stub.cpp     # DELETED (superseded, not forked)
src/android_stubs/egl_stub.cpp        # DELETED (superseded, not forked)
src/android_stubs/CMakeLists.txt      # retargeted + -Wno-unused-parameter scope
src/android_stubs/roblox_stub.cpp     # eglInitialize 3-arg, log AAssetManager result
src/jni_shim/jni_shim.cpp             # two genuinely-unused `args` marked
src/offsets/version_pin.cpp           # dead `block[64]` removed
cmake/StandardSettings.cmake          # + -Wbuiltin-declaration-mismatch
CMakeLists.txt                        # include order fix (see §5), ctest wiring
tests/gles_stub_test.sh               # NEW: ABI + coverage + logging assertions
docs/PHASE_1_6_GATE.md                # this report
```

There is exactly one `libGLESv2.so` and one `libEGL.so`; the previous stubs were
replaced in place, not duplicated.

---

## 2. Symbol enumeration

Both files record `name<TAB>version<TAB>resolved_soname`, one line per symbol,
generated from `nm -D --undefined-only` on the real library.

**Version column result: all 91 symbols are unversioned.** `libroblox.so` imports
`gl*`/`egl*` without a `@VERSION` suffix, unlike its libc imports
(`__cxa_finalize@LIBC` and friends). There is therefore no versioned lookup to
satisfy for this layer, and `verneed` adds nothing for GLES2/EGL.

An ELF dynamic symbol does not record which `DT_NEEDED` object provides it, so
attribution is by Khronos API namespace (`gl*` → `libGLESv2.so`, `egl*` →
`libEGL.so`) cross-checked against the library's `DT_NEEDED` list, which contains
both sonames. The counted sets match the export surface exactly: 74 + 17 = 91
exported, zero extras (§6).

### `recon/gles2_und.txt` — 74 symbols, `libGLESv2.so`, all unversioned

```
glActiveTexture             glDeleteFramebuffers        glGetShaderInfoLog
glAttachShader              glDeleteProgram             glGetShaderiv
glBindAttribLocation        glDeleteRenderbuffers       glGetString
glBindBuffer                glDeleteShader              glGetUniformLocation
glBindFramebuffer           glDeleteTextures            glLinkProgram
glBindRenderbuffer          glDepthFunc                 glPixelStorei
glBindTexture               glDepthMask                 glPolygonOffset
glBlendFunc                 glDisable                   glReadPixels
glBlendFuncSeparate         glDisableVertexAttribArray  glReleaseShaderCompiler
glBufferData                glDrawArrays                glRenderbufferStorage
glBufferSubData             glDrawElements              glScissor
glCheckFramebufferStatus    glEnable                    glShaderSource
glClear                     glEnableVertexAttribArray   glStencilFunc
glClearColor                glFramebufferRenderbuffer   glStencilMask
glClearDepthf               glFramebufferTexture2D      glStencilOp
glClearStencil              glGenBuffers                glTexImage2D
glColorMask                 glGenFramebuffers           glTexParameterf
glCompileShader             glGenRenderbuffers          glTexParameterfv
glCompressedTexImage2D      glGenTextures               glTexParameteri
glCompressedTexSubImage2D   glGenerateMipmap            glTexSubImage2D
glCopyTexSubImage2D         glGetActiveUniform          glUniform1i
glCreateProgram             glGetError                  glUseProgram
glCreateShader              glGetIntegerv               glVertexAttribPointer
glCullFace                  glGetProgramInfoLog         glViewport
glDeleteBuffers             glGetProgramiv
```

### `recon/egl_und.txt` — 17 symbols, `libEGL.so`, all unversioned

```
eglChooseConfig          eglGetConfigAttrib       eglMakeCurrent
eglCreateContext         eglGetCurrentContext     eglQuerySurface
eglCreatePbufferSurface  eglGetDisplay            eglSwapBuffers
eglCreateWindowSurface   eglGetError              eglSwapInterval
eglDestroyContext        eglGetProcAddress        eglTerminate
eglDestroySurface        eglInitialize
```

`glGetBooleanv` and `glGetFloatv` were called out in the phase brief as
"correct-typed return" targets but are **not** in the real library's UND set.
They are not exported: adding entry points the target never asks for would blur
the coverage check. Only `glGetIntegerv` is requested, and it is implemented.

---

## 3. ABI strategy

Both providers include the official Khronos headers (`<GLES2/gl2.h>`,
`<EGL/egl.h>`) and define the entry points inside `extern "C"`. The compiler
therefore enforces every prototype against the canonical declaration; no
signature is hand-written or inferred. That is the Phase 1.5 lesson applied
up front rather than after a bug report.

Neither provider calls `dlsym(RTLD_NEXT)`: there is no hardware driver beneath
this layer, so forwarding would resolve to nothing.

### Typed returns where callers branch on the result

| Symbol | Behaviour | Why |
|---|---|---|
| `glCreateShader`, `glCreateProgram` | monotonic non-zero `GLuint` | 0 means "failed" |
| `glGenBuffers/Textures/Framebuffers/Renderbuffers` | writes `n` non-zero handles | same |
| `glGetError` | `GL_NO_ERROR` (0) | error-loop spin prevention |
| `glGetString` | static `"stub (Phase 1.6 headless)"` | non-NULL, dereferenceable |
| `glGetIntegerv` | defaults per `pname` (e.g. `MAX_TEXTURE_SIZE`=4096, `VIEWPORT`=1280x720x4) | never leaves caller uninitialised |
| `glGetShaderiv` | `COMPILE_STATUS` → `GL_TRUE` | headless compile always "succeeds" |
| `glGetProgramiv` | `LINK_STATUS` → `GL_TRUE` | headless link always "succeeds" |
| `glGet*InfoLog` | `*length = 0`, `infoLog[0] = '\0'` | valid empty string |
| `glGetUniformLocation` | `-1` | no uniforms exists in a null program |
| `glGetActiveUniform` | zeroes `length`/`size`/`type`, NUL-terminates | same |
| `glCheckFramebufferStatus` | `GL_FRAMEBUFFER_COMPLETE` | no "unsupported" branch |
| `eglGetDisplay` | distinct static sentinel pointer | non-NULL but never a real address |
| `eglInitialize` | writes 1 / 4, returns `EGL_TRUE` | plausible ES2-era version |
| `eglChooseConfig` | writes ≥1 config, `*num_config` agrees with what was written | 0 configs changes the failure path |
| `eglGetConfigAttrib` | plausible sizes (8-bit RGBA), `EGL_OPENGL_ES2_BIT` | capability probing |
| `eglCreateContext` / `CreateWindowSurface` / `CreatePbufferSurface` | distinct sentinels | non-NULL |
| `eglMakeCurrent` / `SwapBuffers` / `SwapInterval` / `Destroy*` / `Terminate` | `EGL_TRUE` | success path |
| `eglQuerySurface` | 1280x720 | consistent with `glGetIntegerv(GL_VIEWPORT)` |
| `eglGetError` | `EGL_SUCCESS` | clean state |
| `eglGetCurrentContext` | non-NULL sentinel | callers poll it after bind |
| `eglGetProcAddress` | always `NULL` | never fabricate a callable pointer |

`eglChooseConfig` deserves the note: reporting zero configs would be "honest"
but would send the renderer down a capability-failure branch that is not the
boundary under study, and the phase brief explicitly forbids it.

### Unverified extension stubs

**None.** Every exported name is core API declared by the installed Khronos
headers, which is now *proven* rather than asserted: `tests/gles_stub_test.sh`
compiles a translation unit that takes the address of all 91 enumerated symbols
with only `<GLES2/gl2.h>` and `<EGL/egl.h>` included, under `-Werror`. A vendor
extension hiding in the UND set would fail to compile there.

---

## 4. Logging contract

Each entry point emits exactly one line per process, on first call only:

```
[stub] libGLESv2: glBindRenderbuffer called
[stub] libEGL: eglSwapBuffers called
```

Rate limiting is a function-local `static bool`, so it is per-symbol and
thread-safe under the C++11 static-init guarantee. The test harness asserts the
contract instead of trusting it: it calls `glBindBuffer` six times, `glGetError`
six times and `eglSwapBuffers` three times, then fails if any symbol produced
more than one log line, and fails if the expected lines are absent.

---

## 5. Build-flag defect found and fixed (affects every earlier "zero warnings" claim)

While verifying the gate's `-Wbuiltin-declaration-mismatch` requirement, the
flag turned out not to be applied at all. `CMakeLists.txt` called
`add_subdirectory(src)` on line 17 and only afterwards
`include(cmake/StandardSettings.cmake)` on line 19. `add_compile_options()`
applies to targets created *after* the call in that directory scope, so the
entire `-Wall -Wextra -Wpedantic` block had never reached a single target:

```
# before the fix, build/src/android_stubs/CMakeFiles/stub_glesv2.dir/flags.make
CXX_FLAGS = -O3 -DNDEBUG -std=c++20 -fPIC
```

The include now precedes `add_subdirectory`, `-Wbuiltin-declaration-mismatch`
was added, and the resulting 173 warnings were triaged:

- **171 × `-Wunused-parameter`** — all in the Android ABI shim libraries, whose
  parameter lists must match the Android prototypes byte for byte while the
  bodies consume nothing. `-Wno-unused-parameter` is applied in
  `src/android_stubs/CMakeLists.txt` only, with that reasoning in a comment.
  Every other warning stays on for those targets, so prototype drift is still
  caught.
- **2 × `-Wunused-variable`** — genuine dead code, fixed:
  `mgr` in `roblox_stub.cpp` now logs its result (it exists to exercise the
  `AAssetManager` shim), and `block[64]` in `version_pin.cpp::sha256_hex` was
  removed (the function hashes through `p`/`tail`).
- **2 × `-Wunused-parameter`** in `jni_shim.cpp` (`JavaVMAttachArgs` accepted
  for contract fidelity) — marked with `(void)args;`.

This means the earlier phases' "zero warnings" statements were measured with
warnings off. The project is now genuinely warning-free, which is the only
version of that claim worth having.

**Permanent guard (added in Phase 1.7).** A fixed build is not a fixed process.
`tests/flags_check.sh` now reads every `build/**/flags.make` and fails unless
`-Wall -Wextra -Wpedantic -Wbuiltin-declaration-mismatch` are present on every
target and `-Wno-unused-parameter` appears only under `android_stubs`. It fails
on an empty file set too, so it cannot pass vacuously. It is registered with
CTest, so any future `add_subdirectory` that lands above the `include()` breaks
the suite immediately instead of quietly disabling warnings for a few more
phases. See `docs/PHASE_1_7_GATE.md` §7.

---

## 6. Gate evidence

**(a) Build.** Clean rebuild (`cmake --build build --clean-first`):

```
BUILD_RC=0
warnings: 0
errors: 0
builtin-mismatch hits: 0
```

Flags confirmed on the compile line, not merely configured:

```
rbx_launcher : -Wall -Wextra -Wpedantic -Wbuiltin-declaration-mismatch
stub_glesv2  : -Wall -Wextra -Wpedantic -Wbuiltin-declaration-mismatch -Wno-unused-parameter
```

**(b) Export coverage.** `nm -D --defined-only` on both stub sonames compared to
the two recon lists:

```
required 91 (74 GLES2 + 17 EGL)
exported 91
residue  (empty)
extras   (empty)
```

**(c) Real-library probe.** `bash scripts/try_real.sh x86_64`:

```
libGLESv2.so: resolved 74 symbols (0 missing)
libEGL.so: resolved 17 symbols (0 missing)
```

and, before the crash, glibc binds every GL/EGL import it can see — including
the symbol that used to end the run:

```
binding file recon/tmp/lib/x86_64/libroblox.so [0] to build/android_stubs/libGLESv2.so [0]: normal symbol `glBindRenderbuffer'
binding file recon/tmp/lib/x86_64/libroblox.so [0] to build/android_stubs/libGLESv2.so [0]: normal symbol `glTexParameteri'
```

The count is 89 of 91, not 91, and the missing two are part of §7 rather than a
coverage gap. `glGetProgramInfoLog` and `glGetShaderInfoLog` are the only two of
the 91 referenced through data rather than a call site:

```
0000000006ff64b8  0000014f00000006 R_X86_64_GLOB_DAT   glGetProgramInfoLog + 0
0000000006ff64c0  0000019000000006 R_X86_64_GLOB_DAT   glGetShaderInfoLog + 0
```

Those `GLOB_DAT` entries sit inside the packed APS2 blob glibc never processes,
so the GOT slots stay zero and the loader never performs the binding for them.
Both symbols *are* exported by `libGLESv2.so` and resolve via `dlsym` in the test
harness; they will bind as soon as the relocations can be applied. That the
unapplied blob suppresses even symbol binding is the clearest evidence yet that
the §7 diagnosis is the root cause and the stub surface is not.

**(d) Test harness.**

```
$ ctest --test-dir build
1/4 extract_recon_selftest ... Passed
2/4 launcher_smoke_test ...... Passed
3/4 offset_dumper_smoke_test . Passed
4/4 gles_stub_test ........... Passed
100% tests passed out of 4
```

```
$ bash tests/gles_stub_test.sh
header surface: all 74 GLES2 + 17 EGL names declared by <GLES2/gl2.h>/<EGL/egl.h>
libGLESv2.so: resolved 74 symbols (0 missing)
libEGL.so: resolved 17 symbols (0 missing)
PASS: typed ABI assertions and full symbol coverage
call log: 28 unique symbols, each logged once
```

**Non-tautological, demonstrated.** The harness was validated by breaking it on
purpose: `glCreateShader` was changed to `return 0;`, rebuilt, and the test
failed with `1 failure(s)` / exit 1; the stub was then restored and the suite
returned to green. The test therefore detects a wrong typed return, not merely a
missing symbol. (An earlier iteration of the script swallowed that failure
message into the temp log — that was fixed so a failure prints the reason and
the call log.)

The suite also exercises the stubs two ways: `dlsym` of every enumerated name
(resolution), and direct calls through the PLT with real Khronos prototypes
(ABI), so a stub with the right name and the wrong signature cannot pass.

---

## 7. New boundary (verbatim) and its root cause

`scripts/try_real.sh x86_64` now reports (PID varies per run):

```
scripts/try_real.sh: line 23: 36422 Segmentation fault         (core dumped) LD_LIBRARY_PATH="${BUILD_DIR}/android_stubs${LD_LIBRARY_PATH:+:${LD_LIBRARY_PATH}}" "${BUILD_DIR}/src/rbx_launcher" --lib "${REAL_LIB}"
try_real launcher exit=139
```

`SIGSEGV` at address 0, immediately after binding, before `JNI_OnLoad` runs.
`gdb` shows the fault is inside a constructor:

```
Program received signal SIGSEGV, Segmentation fault.
0x0000000000000000 in ?? ()
RIP=0x0   RAX=libroblox_base+0x6ff07c0   RDI=0x3
#1  ld-linux-x86-64.so.2
```

`0x6ff07c0` is `.init_array` (`INIT_ARRAYSZ` = 18840 = 2355 entries). The first
entry reads as zero at runtime and in the file, and the loader calls it.

The file itself is not corrupt. The dynamic section has:

```
0x0000000060000011 (Operating System specific: 60000011)   0x17820    <- DT_ANDROID_RELA
0x0000000060000012 (Operating System specific: 60000012)   0x209b7a   <- DT_ANDROID_RELASZ
```

and section `[10] .rela.dyn ANDROID_RELA`. That is bionic's APS2 *packed*
relocation encoding, plus `DT_ANDROID_RELASZ`. There is **no** `DT_RELA` /
`DT_RELASZ`, and glibc implements only the standard RELA/RELR tags — it never
parses the APS2 stream. Concretely:

| Producer | Non-PLT relocations visible |
|---|---|
| GNU `readelf -r` | 0 for `.rela.dyn`; only the 559 `.rela.plt` `JUMP_SLOT` |
| `llvm-readelf -r` (understands APS2) | 584,638 in `.rela.dyn` |
| glibc `ld.so` at runtime | 0 (no `DT_RELA` to walk) |

APS2 content, decoded by `llvm-readelf`:

```
584551 R_X86_64_RELATIVE
    65 R_X86_64_GLOB_DAT
    22 R_X86_64_64
----- 
584638 total, of which 2355 target .init_array (0x6ff07c0 .. 0x6ff5150)
```

So 99.9% of the library's relocations — every vtable pointer, every
`.data.rel.ro` function pointer, every `.init_array` constructor, every
`GLOB_DAT` data reference — are zero/unrelocated at runtime. The `JUMP_SLOT`
calls work only because `.rela.plt` uses the standard RELA section that glibc
does understand, which is why symbol binding looked healthy right up to the
crash. The clue was already on screen and easy to misread as "the section is
empty": `.init_array` is all zeros *in the file* because those slots are
normally filled by `R_X86_64_RELATIVE` at load time.

**This is not a stub defect and no amount of GLES2/EGL work moves it.** The next
step is a loader-format step (Phase 1.7 candidate), in descending order of
effort:

1. **Repack offline**: decode APS2 → emit a standard `.rela.dyn` (`SHT_RELA`)
   plus `DT_RELA`/`DT_RELASZ`/`DT_RELAENT`, drop the `DT_ANDROID_RELA*` tags, and
   run the repacked copy. Self-contained, no runtime trickery, keeps the
   original file as the reference. Requires the section header to stay
   consistent with the new section for tools, but the loader only needs the
   dynamic tags.
2. **Repack in-process before load**: the launcher reads the ELF, applies the
   relative relocations itself to a mapped image, then hands a fixed-up file (or
   `memfd`) to `dlopen`.
3. **Custom mini-loader**: map, resolve, relocate, run `JNI_OnLoad` without
   `ld.so` — most work, most control (and the eventual destination anyway if
   later phases need symbol-level instrumentation).

Option 1 is the smallest experiment that should reach the *next* real boundary,
and it can be validated independently: after repacking, every `.init_array` slot
must be non-zero, and the crash should move.

---

## 8. Residual risk in the stub surface

- `glGetString(GL_VERSION)` returns a marker string, not an ES version number.
  A renderer that parses it strictly may reject the context; this did not matter
  before the loader wall in §7 and has not been exercised yet. If it bites,
  returning `"OpenGL ES 2.0 stub"` is a one-line change.
- Config/surface sentinels are static addresses, never dereferenced by the stub
  layer. Any caller that dereferences an `EGLConfig` or `EGLSurface` as a real
  object would read junk; nothing in the current path does.
- `glGetIntegerv` returns fixed defaults (4096 texture size, 1280x720). A caller
  that allocates from these numbers allocates ~4K textures' worth of state in a
  renderer that never draws.

---

## 9. Stop and wait

Phase 1.6 is complete at the gate. Phase 2b (runtime resolver) is **not
started**, and remains double-blocked: (a) the loader wall in §7 means the real
library cannot reach `JNI_OnLoad` yet, and (b) there are still zero published
signatures for `luau_load` / `TaskScheduler` / `DataModel` at 2.748.1527, so the
manual IDA/Ghidra work logged in `docs/PHASE_2A_GATE.md` §9 is a prerequisite.
Phase 3 is not started.
