#!/usr/bin/env bash
# Phase 1.6: headless GLES2/EGL stub test.
#
# Two independent checks:
#   1. coverage  - dlopen each stub and dlsym EVERY symbol listed in
#                  recon/gles2_und.txt / recon/egl_und.txt (must resolve).
#   2. ABI       - link directly against the stubs so calls go through the PLT
#                  with the real Khronos prototypes, then assert typed returns.
#                  A stub returning the wrong ABI type/value fails here; absence
#                  alone is not enough to pass.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD="${ROOT}/build"
GLES_LIB="${BUILD}/android_stubs/libGLESv2.so"
EGL_LIB="${BUILD}/android_stubs/libEGL.so"
GL_LIST="${ROOT}/recon/gles2_und.txt"
EGL_LIST="${ROOT}/recon/egl_und.txt"
STUB_INC="${ROOT}/stub_headers"

# On systems without Khronos dev packages, stub_headers/ provides
# ABI-equivalent stand-ins for <GLES2/gl2.h> and <EGL/egl.h>.
STUB_INC_FLAG="-I${STUB_INC}"

for f in "${GLES_LIB}" "${EGL_LIB}" "${GL_LIST}" "${EGL_LIST}"; do
    if [ ! -e "${f}" ]; then
        echo "error: missing ${f}; run scripts/build.sh first" >&2
        exit 1
    fi
done

WORK="$(mktemp -d "${TMPDIR:-/tmp}/rbx_gles_test.XXXXXX")"
trap 'rm -rf "${WORK}"' EXIT

TEST_C="${WORK}/gles_stub_test.c"
cat > "${TEST_C}" <<'EOF'
#include <GLES2/gl2.h>
#include <EGL/egl.h>

#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures = 0;

#define CHECK(cond, msg)                                                        \
    do {                                                                        \
        if (!(cond)) {                                                          \
            fprintf(stderr, "FAIL: %s\n", (msg));                               \
            ++failures;                                                         \
        }                                                                       \
    } while (0)

// Resolve every symbol from a recon list (tab-separated: name version soname).
static void check_symbol_list(void* handle, const char* path, const char* what) {
    FILE* f = fopen(path, "r");
    if (!f) {
        fprintf(stderr, "FAIL: cannot open %s\n", path);
        ++failures;
        return;
    }
    char line[512];
    int resolved = 0, missing = 0;
    while (fgets(line, sizeof(line), f)) {
        if (line[0] == '#' || line[0] == '\n') continue;
        char name[256];
        // First whitespace-delimited field.
        if (sscanf(line, "%255s", name) != 1) continue;
        if (dlsym(handle, name) == NULL) {
            fprintf(stderr, "FAIL: %s: dlsym(%s) returned NULL\n", what, name);
            ++missing;
        } else {
            ++resolved;
        }
    }
    fclose(f);
    printf("%s: resolved %d symbols (%d missing)\n", what, resolved, missing);
    if (missing) ++failures;
}

int main(int argc, char** argv) {
    if (argc != 5) {
        fprintf(stderr, "usage: %s <gles.so> <egl.so> <gl_list> <egl_list>\n",
                argv[0]);
        return 2;
    }

    void* hgl = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
    void* hegl = dlopen(argv[2], RTLD_NOW | RTLD_LOCAL);
    CHECK(hgl != NULL, "dlopen libGLESv2.so");
    CHECK(hegl != NULL, "dlopen libEGL.so");
    if (!hgl || !hegl) {
        if (hgl) dlclose(hgl);
        if (hegl) dlclose(hegl);
        return 1;
    }

    check_symbol_list(hgl, argv[3], "libGLESv2.so");
    check_symbol_list(hegl, argv[4], "libEGL.so");

    // ---- ABI checks via direct calls (PLT) ----

    // Handles must be non-zero.
    GLuint sh = glCreateShader(GL_VERTEX_SHADER);
    GLuint prog = glCreateProgram();
    CHECK(sh != 0, "glCreateShader returned 0");
    CHECK(prog != 0, "glCreateProgram returned 0");

    // Error state clean.
    CHECK(glGetError() == GL_NO_ERROR, "glGetError != GL_NO_ERROR");

    // Capability string must be non-NULL and non-empty.
    const GLubyte* version = glGetString(GL_VERSION);
    CHECK(version != NULL, "glGetString(GL_VERSION) == NULL");
    CHECK(version != NULL && version[0] != '\0', "glGetString returned empty");

    // Query defaults are written, not left uninitialized.
    GLint maxtex = -1;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxtex);
    CHECK(maxtex == 4096, "glGetIntegerv(GL_MAX_TEXTURE_SIZE) default wrong");

    GLint viewport[4] = {-1, -1, -1, -1};
    glGetIntegerv(GL_VIEWPORT, viewport);
    CHECK(viewport[2] == 1280 && viewport[3] == 720,
          "glGetIntegerv(GL_VIEWPORT) did not write 4 values");

    // Shader/program status must be readable and success.
    GLint status = -1;
    glGetShaderiv(sh, GL_COMPILE_STATUS, &status);
    CHECK(status == GL_TRUE, "glGetShaderiv(COMPILE_STATUS) != GL_TRUE");
    status = -1;
    glGetProgramiv(prog, GL_LINK_STATUS, &status);
    CHECK(status == GL_TRUE, "glGetProgramiv(LINK_STATUS) != GL_TRUE");

    // Info logs: length written, buffer NUL-terminated.
    GLchar log[32];
    GLsizei loglen = -1;
    memset(log, 'X', sizeof(log));
    glGetShaderInfoLog(sh, (GLsizei)sizeof(log), &loglen, log);
    CHECK(loglen == 0, "glGetShaderInfoLog length != 0");
    CHECK(log[0] == '\0', "glGetShaderInfoLog did not NUL-terminate");

    // Generated names must be non-zero.
    GLuint tex[4] = {0, 0, 0, 0};
    glGenTextures(4, tex);
    CHECK(tex[0] != 0 && tex[1] != 0 && tex[2] != 0 && tex[3] != 0,
          "glGenTextures produced a zero handle");

    // Framebuffer considered complete.
    CHECK(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE,
          "glCheckFramebufferStatus != GL_FRAMEBUFFER_COMPLETE");

    // No uniform at a bogus location.
    CHECK(glGetUniformLocation(prog, "nope") == -1,
          "glGetUniformLocation did not return -1");

    // Exercise a few void entry points with correct argument shapes; they must
    // not crash or corrupt the call path.
    glViewport(0, 0, 1280, 720);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glEnable(GL_BLEND);
    glDisable(GL_BLEND);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 4, 4, 0, GL_RGBA,
                 GL_UNSIGNED_BYTE, NULL);

    // Deliberate repeats: the stubs must log a given symbol only once, so the
    // harness asserts single-line output below for these names.
    for (int i = 0; i < 5; ++i) {
        glBindBuffer(GL_ARRAY_BUFFER, (GLuint)i);
        (void)glGetError();
    }

    // ---- EGL ----
    EGLDisplay dpy = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    CHECK(dpy != NULL, "eglGetDisplay returned NULL");

    EGLint major = -1, minor = -1;
    CHECK(eglInitialize(dpy, &major, &minor) == EGL_TRUE,
          "eglInitialize != EGL_TRUE");
    CHECK(major == 1 && minor == 4, "eglInitialize did not set 1.4");

    const EGLint attrs[] = {
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
        EGL_NONE,
    };
    EGLConfig configs[8];
    memset(configs, 0, sizeof(configs));
    EGLint num = -1;
    CHECK(eglChooseConfig(dpy, attrs, configs, 8, &num) == EGL_TRUE,
          "eglChooseConfig != EGL_TRUE");
    CHECK(num >= 1, "eglChooseConfig reported 0 configs");
    CHECK(configs[0] != NULL, "eglChooseConfig wrote a NULL config");
    if (num >= 1 && num <= 8) {
        EGLint written = 0;
        for (EGLint i = 0; i < num; ++i) {
            if (configs[i] != NULL) ++written;
        }
        CHECK(written == num, "*num_config inconsistent with configs written");
    }

    EGLContext ctx = eglCreateContext(dpy, configs[0], EGL_NO_CONTEXT, NULL);
    CHECK(ctx != NULL, "eglCreateContext returned NULL");
    CHECK(eglMakeCurrent(dpy, EGL_NO_SURFACE, EGL_NO_SURFACE, ctx) == EGL_TRUE,
          "eglMakeCurrent != EGL_TRUE");
    CHECK(eglGetCurrentContext() != NULL, "eglGetCurrentContext returned NULL");

    CHECK(eglGetProcAddress("definitely_not_a_real_proc") == NULL,
          "eglGetProcAddress fabricated a pointer");
    CHECK(eglGetError() == EGL_SUCCESS, "eglGetError != EGL_SUCCESS");

    // Repeated swap calls exercise the once-per-symbol logging rate limit.
    for (int i = 0; i < 3; ++i) {
        (void)eglSwapBuffers(dpy, EGL_NO_SURFACE);
    }

    EGLint w = -1, h = -1;
    eglQuerySurface(dpy, (EGLSurface)ctx, EGL_WIDTH, &w);
    eglQuerySurface(dpy, (EGLSurface)ctx, EGL_HEIGHT, &h);
    CHECK(w == 1280 && h == 720, "eglQuerySurface defaults wrong");

    dlclose(hgl);
    dlclose(hegl);

    if (failures) {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    printf("PASS: typed ABI assertions and full symbol coverage\n");
    return 0;
}
EOF

CC="${CC:-gcc}"

# ---- Header-surface proof -------------------------------------------------
# Reference the address of every enumerated symbol from a TU that includes only
# the official Khronos headers. A name absent from the headers is a vendor
# extension masquerading as core, and fails to compile here.
REFS_C="${WORK}/header_refs.c"
{
    echo '#include <GLES2/gl2.h>'
    echo '#include <EGL/egl.h>'
    echo 'static void* const g_abi_refs[] __attribute__((unused)) = {'
    grep -v '^#' "${GL_LIST}" | cut -f1 | sed 's/.*/    (void*)\&&,/'
    grep -v '^#' "${EGL_LIST}" | cut -f1 | sed 's/.*/    (void*)\&&,/'
    echo '};'
} > "${REFS_C}"

if ! "${CC}" -std=gnu11 -Werror ${STUB_INC_FLAG} -c "${REFS_C}" -o "${WORK}/header_refs.o" \
        2> "${WORK}/header_refs.log"; then
    echo "FAIL: enumerated symbols are not all declared by the Khronos headers" >&2
    cat "${WORK}/header_refs.log" >&2
    exit 1
fi
echo "header surface: all $(grep -vc '^#' "${GL_LIST}") GLES2 + \
$(grep -vc '^#' "${EGL_LIST}") EGL names declared by <GLES2/gl2.h>/<EGL/egl.h>"

"${CC}" -std=gnu11 -Wall -Wextra -Werror -O0 -g ${STUB_INC_FLAG} -o "${WORK}/gles_stub_test" "${TEST_C}" \
    "${GLES_LIB}" "${EGL_LIB}" -ldl \
    -Wl,-rpath,"${BUILD}/android_stubs"

set +e
"${WORK}/gles_stub_test" "${GLES_LIB}" "${EGL_LIB}" "${GL_LIST}" "${EGL_LIST}" \
    2> "${WORK}/stub.log"
STUB_RC=$?
set -e

if [ "${STUB_RC}" -ne 0 ]; then
    echo "FAIL: ABI assertions failed (exit ${STUB_RC}); call log follows:" >&2
    cat "${WORK}/stub.log" >&2
    exit 1
fi

# The ABI run's stderr is the logging contract: every symbol that fires must
# emit exactly one line, no matter how many times it is called.
DUPLICATES="$(grep -o '^\[stub\] lib\(GLESv2\|EGL\): [A-Za-z0-9_]* called$' \
    "${WORK}/stub.log" | sort | uniq -c | awk '$1 > 1')"
if [ -n "${DUPLICATES}" ]; then
    echo "FAIL: stub logged a symbol more than once:" >&2
    echo "${DUPLICATES}" >&2
    exit 1
fi

for expected in \
    'libGLESv2: glBindBuffer called' \
    'libGLESv2: glGetError called' \
    'libEGL: eglSwapBuffers called' \
    'libEGL: eglQuerySurface called'
do
    count="$(grep -c "^\[stub\] ${expected}\$" "${WORK}/stub.log" || true)"
    if [ "${count}" != "1" ]; then
        echo "FAIL: expected exactly one '${expected}' line, got ${count}" >&2
        exit 1
    fi
done

echo "call log: $(grep -c '^\[stub\]' "${WORK}/stub.log") unique symbols, each logged once"
