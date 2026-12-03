// Phase 1.6 - headless libGLESv2.so provider.
//
// This is the fallback renderer: there is no real driver beneath it, so it must
// NOT dlsym(RTLD_NEXT). Every entry point is a benign, typed no-op that returns
// values consistent with "a context that draws nothing but reports success".
//
// ABI discipline (the Phase 1.5 lesson): prototypes come from the real Khronos
// header <GLES2/gl2.h>, so the compiler enforces every definition. No invented
// signatures. The exported set is exactly the 74 gl* UND symbols requested by
// libroblox.so (see recon/gles2_und.txt).
//
// Logging: one line per symbol, first call only, "[stub] libGLESv2: NAME called".
#include <stdio.h>

#include <GLES2/gl2.h>

namespace {

void gl_log(const char* name) {
    fprintf(stderr, "[stub] libGLESv2: %s called\n", name);
}

// Monotonic non-zero handle source. Callers commonly use 0 as "failed", so
// every generated name must be non-zero.
GLuint next_handle() {
    static GLuint h = 0;
    return ++h;
}

void fill_handles(GLsizei n, GLuint* out) {
    if (!out || n <= 0) return;
    for (GLsizei i = 0; i < n; ++i) out[i] = next_handle();
}

} // namespace

#define GL_STUB(name)                                                            \
    do {                                                                         \
        static bool once_ = false;                                               \
        if (!once_) {                                                            \
            once_ = true;                                                        \
            gl_log(name);                                                        \
        }                                                                        \
    } while (0)

extern "C" {

// ---- state ----

void glActiveTexture(GLenum texture) { (void)texture; GL_STUB("glActiveTexture"); }
void glBindBuffer(GLenum target, GLuint buffer) { (void)target; (void)buffer; GL_STUB("glBindBuffer"); }
void glBindFramebuffer(GLenum target, GLuint framebuffer) { (void)target; (void)framebuffer; GL_STUB("glBindFramebuffer"); }
void glBindRenderbuffer(GLenum target, GLuint renderbuffer) { (void)target; (void)renderbuffer; GL_STUB("glBindRenderbuffer"); }
void glBindTexture(GLenum target, GLuint texture) { (void)target; (void)texture; GL_STUB("glBindTexture"); }
void glBlendFunc(GLenum sfactor, GLenum dfactor) { (void)sfactor; (void)dfactor; GL_STUB("glBlendFunc"); }
void glBlendFuncSeparate(GLenum srcRGB, GLenum dstRGB, GLenum srcAlpha, GLenum dstAlpha) {
    (void)srcRGB; (void)dstRGB; (void)srcAlpha; (void)dstAlpha;
    GL_STUB("glBlendFuncSeparate");
}
void glClear(GLbitfield mask) { (void)mask; GL_STUB("glClear"); }
void glClearColor(GLclampf red, GLclampf green, GLclampf blue, GLclampf alpha) {
    (void)red; (void)green; (void)blue; (void)alpha;
    GL_STUB("glClearColor");
}
void glClearDepthf(GLclampf depth) { (void)depth; GL_STUB("glClearDepthf"); }
void glClearStencil(GLint s) { (void)s; GL_STUB("glClearStencil"); }
void glColorMask(GLboolean red, GLboolean green, GLboolean blue, GLboolean alpha) {
    (void)red; (void)green; (void)blue; (void)alpha;
    GL_STUB("glColorMask");
}
void glCullFace(GLenum mode) { (void)mode; GL_STUB("glCullFace"); }
void glDepthFunc(GLenum func) { (void)func; GL_STUB("glDepthFunc"); }
void glDepthMask(GLboolean flag) { (void)flag; GL_STUB("glDepthMask"); }
void glDisable(GLenum cap) { (void)cap; GL_STUB("glDisable"); }
void glDisableVertexAttribArray(GLuint index) { (void)index; GL_STUB("glDisableVertexAttribArray"); }
void glEnable(GLenum cap) { (void)cap; GL_STUB("glEnable"); }
void glEnableVertexAttribArray(GLuint index) { (void)index; GL_STUB("glEnableVertexAttribArray"); }
void glPixelStorei(GLenum pname, GLint param) { (void)pname; (void)param; GL_STUB("glPixelStorei"); }
void glPolygonOffset(GLfloat factor, GLfloat units) { (void)factor; (void)units; GL_STUB("glPolygonOffset"); }
void glScissor(GLint x, GLint y, GLsizei width, GLsizei height) {
    (void)x; (void)y; (void)width; (void)height;
    GL_STUB("glScissor");
}
void glStencilFunc(GLenum func, GLint ref, GLuint mask) { (void)func; (void)ref; (void)mask; GL_STUB("glStencilFunc"); }
void glStencilMask(GLuint mask) { (void)mask; GL_STUB("glStencilMask"); }
void glStencilOp(GLenum fail, GLenum zfail, GLenum zpass) { (void)fail; (void)zfail; (void)zpass; GL_STUB("glStencilOp"); }
void glViewport(GLint x, GLint y, GLsizei width, GLsizei height) {
    (void)x; (void)y; (void)width; (void)height;
    GL_STUB("glViewport");
}

// ---- buffers / textures ----

void glBufferData(GLenum target, GLsizeiptr size, const void* data, GLenum usage) {
    (void)target; (void)size; (void)data; (void)usage;
    GL_STUB("glBufferData");
}
void glBufferSubData(GLenum target, GLintptr offset, GLsizeiptr size, const void* data) {
    (void)target; (void)offset; (void)size; (void)data;
    GL_STUB("glBufferSubData");
}
void glDeleteBuffers(GLsizei n, const GLuint* buffers) { (void)n; (void)buffers; GL_STUB("glDeleteBuffers"); }
void glGenBuffers(GLsizei n, GLuint* buffers) { fill_handles(n, buffers); GL_STUB("glGenBuffers"); }
void glDeleteTextures(GLsizei n, const GLuint* textures) { (void)n; (void)textures; GL_STUB("glDeleteTextures"); }
void glGenTextures(GLsizei n, GLuint* textures) { fill_handles(n, textures); GL_STUB("glGenTextures"); }
void glGenerateMipmap(GLenum target) { (void)target; GL_STUB("glGenerateMipmap"); }

void glTexImage2D(GLenum target, GLint level, GLint internalformat, GLsizei width,
                  GLsizei height, GLint border, GLenum format, GLenum type,
                  const void* pixels) {
    (void)target; (void)level; (void)internalformat; (void)width; (void)height;
    (void)border; (void)format; (void)type; (void)pixels;
    GL_STUB("glTexImage2D");
}
void glTexSubImage2D(GLenum target, GLint level, GLint xoffset, GLint yoffset,
                     GLsizei width, GLsizei height, GLenum format, GLenum type,
                     const void* pixels) {
    (void)target; (void)level; (void)xoffset; (void)yoffset; (void)width;
    (void)height; (void)format; (void)type; (void)pixels;
    GL_STUB("glTexSubImage2D");
}
void glCompressedTexImage2D(GLenum target, GLint level, GLenum internalformat,
                            GLsizei width, GLsizei height, GLint border,
                            GLsizei imageSize, const void* data) {
    (void)target; (void)level; (void)internalformat; (void)width; (void)height;
    (void)border; (void)imageSize; (void)data;
    GL_STUB("glCompressedTexImage2D");
}
void glCompressedTexSubImage2D(GLenum target, GLint level, GLint xoffset,
                               GLint yoffset, GLsizei width, GLsizei height,
                               GLenum format, GLsizei imageSize, const void* data) {
    (void)target; (void)level; (void)xoffset; (void)yoffset; (void)width;
    (void)height; (void)format; (void)imageSize; (void)data;
    GL_STUB("glCompressedTexSubImage2D");
}
void glCopyTexSubImage2D(GLenum target, GLint level, GLint xoffset, GLint yoffset,
                         GLint x, GLint y, GLsizei width, GLsizei height) {
    (void)target; (void)level; (void)xoffset; (void)yoffset; (void)x; (void)y;
    (void)width; (void)height;
    GL_STUB("glCopyTexSubImage2D");
}
void glTexParameterf(GLenum target, GLenum pname, GLfloat param) { (void)target; (void)pname; (void)param; GL_STUB("glTexParameterf"); }
void glTexParameterfv(GLenum target, GLenum pname, const GLfloat* params) { (void)target; (void)pname; (void)params; GL_STUB("glTexParameterfv"); }
void glTexParameteri(GLenum target, GLenum pname, GLint param) { (void)target; (void)pname; (void)param; GL_STUB("glTexParameteri"); }

// ---- framebuffers / renderbuffers ----

GLenum glCheckFramebufferStatus(GLenum target) {
    (void)target;
    GL_STUB("glCheckFramebufferStatus");
    return GL_FRAMEBUFFER_COMPLETE;
}
void glDeleteFramebuffers(GLsizei n, const GLuint* framebuffers) { (void)n; (void)framebuffers; GL_STUB("glDeleteFramebuffers"); }
void glGenFramebuffers(GLsizei n, GLuint* framebuffers) { fill_handles(n, framebuffers); GL_STUB("glGenFramebuffers"); }
void glFramebufferRenderbuffer(GLenum target, GLenum attachment, GLenum renderbuffertarget, GLuint renderbuffer) {
    (void)target; (void)attachment; (void)renderbuffertarget; (void)renderbuffer;
    GL_STUB("glFramebufferRenderbuffer");
}
void glFramebufferTexture2D(GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level) {
    (void)target; (void)attachment; (void)textarget; (void)texture; (void)level;
    GL_STUB("glFramebufferTexture2D");
}
void glDeleteRenderbuffers(GLsizei n, const GLuint* renderbuffers) { (void)n; (void)renderbuffers; GL_STUB("glDeleteRenderbuffers"); }
void glGenRenderbuffers(GLsizei n, GLuint* renderbuffers) { fill_handles(n, renderbuffers); GL_STUB("glGenRenderbuffers"); }
void glRenderbufferStorage(GLenum target, GLenum internalformat, GLsizei width, GLsizei height) {
    (void)target; (void)internalformat; (void)width; (void)height;
    GL_STUB("glRenderbufferStorage");
}

// ---- draw ----

void glDrawArrays(GLenum mode, GLint first, GLsizei count) { (void)mode; (void)first; (void)count; GL_STUB("glDrawArrays"); }
void glDrawElements(GLenum mode, GLsizei count, GLenum type, const void* indices) {
    (void)mode; (void)count; (void)type; (void)indices;
    GL_STUB("glDrawElements");
}
void glReadPixels(GLint x, GLint y, GLsizei width, GLsizei height, GLenum format,
                  GLenum type, void* pixels) {
    (void)x; (void)y; (void)width; (void)height; (void)format; (void)type;
    (void)pixels;
    GL_STUB("glReadPixels");
}

// ---- shaders / programs ----

GLuint glCreateProgram(void) { GL_STUB("glCreateProgram"); return next_handle(); }
GLuint glCreateShader(GLenum type) { (void)type; GL_STUB("glCreateShader"); return next_handle(); }
void glAttachShader(GLuint program, GLuint shader) { (void)program; (void)shader; GL_STUB("glAttachShader"); }
void glBindAttribLocation(GLuint program, GLuint index, const GLchar* name) { (void)program; (void)index; (void)name; GL_STUB("glBindAttribLocation"); }
void glCompileShader(GLuint shader) { (void)shader; GL_STUB("glCompileShader"); }
void glDeleteProgram(GLuint program) { (void)program; GL_STUB("glDeleteProgram"); }
void glDeleteShader(GLuint shader) { (void)shader; GL_STUB("glDeleteShader"); }
void glLinkProgram(GLuint program) { (void)program; GL_STUB("glLinkProgram"); }
void glShaderSource(GLuint shader, GLsizei count, const GLchar* const* string, const GLint* length) {
    (void)shader; (void)count; (void)string; (void)length;
    GL_STUB("glShaderSource");
}
void glUseProgram(GLuint program) { (void)program; GL_STUB("glUseProgram"); }
void glUniform1i(GLint location, GLint x) { (void)location; (void)x; GL_STUB("glUniform1i"); }

GLint glGetUniformLocation(GLuint program, const GLchar* name) {
    (void)program; (void)name;
    GL_STUB("glGetUniformLocation");
    return -1;
}

void glGetActiveUniform(GLuint program, GLuint index, GLsizei bufSize,
                        GLsizei* length, GLint* size, GLenum* type, GLchar* name) {
    (void)program; (void)index;
    GL_STUB("glGetActiveUniform");
    if (length) *length = 0;
    if (size) *size = 0;
    if (type) *type = 0;
    if (name && bufSize > 0) name[0] = '\0';
}

void glGetProgramInfoLog(GLuint program, GLsizei bufSize, GLsizei* length, GLchar* infoLog) {
    (void)program;
    GL_STUB("glGetProgramInfoLog");
    if (length) *length = 0;
    if (infoLog && bufSize > 0) infoLog[0] = '\0';
}

void glGetShaderInfoLog(GLuint shader, GLsizei bufSize, GLsizei* length, GLchar* infoLog) {
    (void)shader;
    GL_STUB("glGetShaderInfoLog");
    if (length) *length = 0;
    if (infoLog && bufSize > 0) infoLog[0] = '\0';
}

void glGetProgramiv(GLuint program, GLenum pname, GLint* params) {
    (void)program;
    GL_STUB("glGetProgramiv");
    if (!params) return;
    switch (pname) {
    case GL_LINK_STATUS: *params = GL_TRUE; break;
    case GL_VALIDATE_STATUS: *params = GL_TRUE; break;
    case GL_INFO_LOG_LENGTH: *params = 0; break;
    case GL_ACTIVE_UNIFORMS: *params = 0; break;
    case GL_ACTIVE_ATTRIBUTES: *params = 0; break;
    case GL_ATTACHED_SHADERS: *params = 0; break;
    default: *params = 0; break;
    }
}

void glGetShaderiv(GLuint shader, GLenum pname, GLint* params) {
    (void)shader;
    GL_STUB("glGetShaderiv");
    if (!params) return;
    switch (pname) {
    case GL_COMPILE_STATUS: *params = GL_TRUE; break;
    case GL_INFO_LOG_LENGTH: *params = 0; break;
    case GL_SHADER_TYPE: *params = GL_VERTEX_SHADER; break;
    default: *params = 0; break;
    }
}

void glVertexAttribPointer(GLuint index, GLint size, GLenum type,
                           GLboolean normalized, GLsizei stride, const void* pointer) {
    (void)index; (void)size; (void)type; (void)normalized; (void)stride;
    (void)pointer;
    GL_STUB("glVertexAttribPointer");
}

// ---- queries ----

GLenum glGetError(void) {
    GL_STUB("glGetError");
    return GL_NO_ERROR;
}

const GLubyte* glGetString(GLenum name) {
    (void)name;
    GL_STUB("glGetString");
    // Must be non-NULL; callers dereference this to probe capabilities.
    return reinterpret_cast<const GLubyte*>("stub (Phase 1.6 headless)");
}

void glGetIntegerv(GLenum pname, GLint* params) {
    GL_STUB("glGetIntegerv");
    if (!params) return;
    switch (pname) {
    case GL_MAX_TEXTURE_SIZE: params[0] = 4096; break;
    case GL_MAX_CUBE_MAP_TEXTURE_SIZE: params[0] = 4096; break;
    case GL_MAX_RENDERBUFFER_SIZE: params[0] = 4096; break;
    case GL_MAX_VERTEX_ATTRIBS: params[0] = 16; break;
    case GL_MAX_TEXTURE_IMAGE_UNITS: params[0] = 8; break;
    case GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS: params[0] = 8; break;
    case GL_MAX_VERTEX_TEXTURE_IMAGE_UNITS: params[0] = 4; break;
    case GL_MAX_VERTEX_UNIFORM_VECTORS: params[0] = 256; break;
    case GL_MAX_FRAGMENT_UNIFORM_VECTORS: params[0] = 256; break;
    case GL_MAX_VARYING_VECTORS: params[0] = 16; break;
    case GL_VIEWPORT:
        params[0] = 0; params[1] = 0; params[2] = 1280; params[3] = 720;
        break;
    case GL_SCISSOR_BOX:
        params[0] = 0; params[1] = 0; params[2] = 1280; params[3] = 720;
        break;
    case GL_NUM_COMPRESSED_TEXTURE_FORMATS: params[0] = 0; break;
    default: params[0] = 0; break;
    }
}

void glReleaseShaderCompiler(void) { GL_STUB("glReleaseShaderCompiler"); }

} // extern "C"
