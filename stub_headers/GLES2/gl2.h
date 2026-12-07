#ifndef GLES2_GL2_H_STUB
#define GLES2_GL2_H_STUB

// Stub header for GLES2/gl2.h — provides minimal types and declarations
// so the headless GLESv2 provider compiles without the real Khronos SDK.
// These are type-correct for the stub implementations; no real GL context
// is ever created by this provider.

typedef unsigned int      GLenum;
typedef unsigned int      GLuint;
typedef int               GLint;
typedef int               GLsizei;
typedef unsigned char     GLboolean;
typedef float             GLfloat;
typedef void              GLvoid;
typedef char              GLchar;
typedef signed char       GLbyte;
typedef short             GLshort;
typedef unsigned short    GLushort;
typedef unsigned char     GLubyte;
typedef unsigned int      GLbitfield;
typedef float             GLclampf;
typedef int               GLfixed;
typedef int               GLclampx;
typedef int               GLsizeiptr;
typedef int               GLintptr;

#define GL_FALSE          0
#define GL_TRUE           1
#define GL_NONE           0

#define GL_COLOR_BUFFER_BIT       0x00004000
#define GL_DEPTH_BUFFER_BIT       0x00000100
#define GL_STENCIL_BUFFER_BIT     0x00000400

#define GL_NO_ERROR               0

#define GL_VERSION                0x1F00

#define GL_TRIANGLES              0x0004
#define GL_TRIANGLE_STRIP         0x0005
#define GL_TRIANGLE_FAN           0x0006

#define GL_UNSIGNED_SHORT         0x1403
#define GL_UNSIGNED_BYTE          0x1401
#define GL_FLOAT                  0x1406

#define GL_TEXTURE_2D             0x0DE1
#define GL_TEXTURE_CUBE_MAP       0x8513

#define GL_ARRAY_BUFFER           0x8892
#define GL_ELEMENT_ARRAY_BUFFER   0x8893

#define GL_FRAMEBUFFER            0x8D40
#define GL_RENDERBUFFER           0x8D41

#define GL_BLEND                  0x0BE2
#define GL_DEPTH_TEST             0x0B71
#define GL_STENCIL_TEST           0x0B90
#define GL_CULL_FACE              0x0B44
#define GL_SCISSOR_TEST           0x0C11
#define GL_DITHER                 0x0BD0
#define GL_POLYGON_OFFSET_FILL    0x8037
#define GL_SAMPLE_ALPHA_TO_COVERAGE 0x809E
#define GL_SAMPLE_COVERAGE        0x80A0

#define GL_ONE                    1
#define GL_ZERO                   0
#define GL_SRC_ALPHA              0x0302
#define GL_DST_ALPHA              0x0304
#define GL_ONE_MINUS_SRC_ALPHA    0x0303
#define GL_ONE_MINUS_DST_ALPHA    0x0305

#define GL_FRONT                  0x0404
#define GL_BACK                   0x0405
#define GL_FRONT_AND_BACK         0x0408

#define GL_LESS                   0x0201
#define GL_LEQUAL                 0x0203
#define GL_GREATER                0x0204
#define GL_ALWAYS                 0x0207

#define GL_KEEP                   0x1E00
#define GL_ZERO_STENCIL           0
#define GL_REPLACE                0x1E01

#define GL_NEAREST                0x2600
#define GL_LINEAR                 0x2601

#define GL_RGBA                   0x1908
#define GL_RGB                    0x1907
#define GL_LUMINANCE              0x1909
#define GL_ALPHA                  0x190A
#define GL_LUMINANCE_ALPHA        0x190B

#define GL_UNSIGNED_SHORT_5_6_5   0x8363
#define GL_UNSIGNED_SHORT_4_4_4_4 0x8033
#define GL_UNSIGNED_SHORT_5_5_5_1 0x8034

#define GL_TEXTURE0               0x84C0

#define GL_VERTEX_SHADER          0x8B31
#define GL_FRAGMENT_SHADER        0x8B30
#define GL_COMPILE_STATUS         0x8B81
#define GL_LINK_STATUS            0x8B82
#define GL_INFO_LOG_LENGTH        0x8B84
#define GL_DELETE_STATUS          0x8B80

#define GL_CURRENT_VERTEX_ATTRIB  0x8626

#define GL_MAX_VERTEX_ATTRIBS     0x8869
#define GL_MAX_TEXTURE_IMAGE_UNITS 0x8872
#define GL_MAX_VERTEX_TEXTURE_IMAGE_UNITS 0x8B4C

#define GL_VALIDATE_STATUS        0x8B83
#define GL_ACTIVE_UNIFORMS        0x8B86
#define GL_ACTIVE_ATTRIBUTES      0x8B89
#define GL_ATTACHED_SHADERS       0x8B85
#define GL_SHADER_TYPE            0x8B4F

#define GL_MAX_TEXTURE_SIZE               0x0D33
#define GL_MAX_CUBE_MAP_TEXTURE_SIZE      0x0851
#define GL_MAX_RENDERBUFFER_SIZE          0x84E8
#define GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS 0x8B4D
#define GL_MAX_VERTEX_UNIFORM_VECTORS     0x8DFB
#define GL_MAX_FRAGMENT_UNIFORM_VECTORS   0x8DFD
#define GL_MAX_VARYING_VECTORS            0x8DFC
#define GL_VIEWPORT                       0x0BA2
#define GL_SCISSOR_BOX                    0x0C10
#define GL_NUM_COMPRESSED_TEXTURE_FORMATS 0x86A2

#define GL_FRAMEBUFFER_COMPLETE   0x8CD5

#define GL_RENDERBUFFER_WIDTH     0x8D42
#define GL_RENDERBUFFER_HEIGHT    0x8D43
#define GL_RENDERBUFFER_INTERNAL_FORMAT 0x8D44

#define GL_STENCIL_INDEX8         0x8D48

#ifdef __cplusplus
extern "C" {
#endif

void glActiveTexture(GLenum texture);
void glAttachShader(GLuint program, GLuint shader);
void glBindAttribLocation(GLuint program, GLuint index, const GLchar* name);
void glBindBuffer(GLenum target, GLuint buffer);
void glBindFramebuffer(GLenum target, GLuint framebuffer);
void glBindRenderbuffer(GLenum target, GLuint renderbuffer);
void glBindTexture(GLenum target, GLuint texture);
void glBlendFunc(GLenum sfactor, GLenum dfactor);
void glBlendFuncSeparate(GLenum srcRGB, GLenum dstRGB, GLenum srcAlpha, GLenum dstAlpha);
void glBufferData(GLenum target, GLsizeiptr size, const void* data, GLenum usage);
void glBufferSubData(GLenum target, GLintptr offset, GLsizeiptr size, const void* data);
GLenum glCheckFramebufferStatus(GLenum target);
void glClear(GLbitfield mask);
void glClearColor(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha);
void glClearDepthf(GLfloat d);
void glClearStencil(GLint s);
void glColorMask(GLboolean red, GLboolean green, GLboolean blue, GLboolean alpha);
void glCompileShader(GLuint shader);
void glCompressedTexImage2D(GLenum target, GLint level, GLenum internalformat, GLsizei width, GLsizei height, GLint border, GLsizei imageSize, const void* data);
void glCompressedTexSubImage2D(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLsizei width, GLsizei height, GLenum format, GLsizei imageSize, const void* data);
void glCopyTexSubImage2D(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLint x, GLint y, GLsizei width, GLsizei height);
GLuint glCreateProgram(void);
GLuint glCreateShader(GLenum type);
void glCullFace(GLenum mode);
void glDeleteBuffers(GLsizei n, const GLuint* buffers);
void glDeleteFramebuffers(GLsizei n, const GLuint* framebuffers);
void glDeleteProgram(GLuint program);
void glDeleteRenderbuffers(GLsizei n, const GLuint* renderbuffers);
void glDeleteShader(GLuint shader);
void glDeleteTextures(GLsizei n, const GLuint* textures);
void glDepthFunc(GLenum func);
void glDepthMask(GLboolean flag);
void glDisable(GLenum cap);
void glDisableVertexAttribArray(GLuint index);
void glDrawArrays(GLenum mode, GLint first, GLsizei count);
void glDrawElements(GLenum mode, GLsizei count, GLenum type, const void* indices);
void glEnable(GLenum cap);
void glEnableVertexAttribArray(GLuint index);
void glFramebufferRenderbuffer(GLenum target, GLenum attachment, GLenum renderbuffertarget, GLuint renderbuffer);
void glFramebufferTexture2D(GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level);
void glGenBuffers(GLsizei n, GLuint* buffers);
void glGenFramebuffers(GLsizei n, GLuint* framebuffers);
void glGenRenderbuffers(GLsizei n, GLuint* renderbuffers);
void glGenTextures(GLsizei n, GLuint* textures);
void glGenerateMipmap(GLenum target);
void glGetActiveUniform(GLuint program, GLuint index, GLsizei bufSize, GLsizei* length, GLint* size, GLenum* type, GLchar* name);
GLenum glGetError(void);
void glGetIntegerv(GLenum pname, GLint* params);
void glGetProgramInfoLog(GLuint program, GLsizei bufSize, GLsizei* length, GLchar* infoLog);
void glGetProgramiv(GLuint program, GLenum pname, GLint* params);
void glGetShaderInfoLog(GLuint shader, GLsizei bufSize, GLsizei* length, GLchar* infoLog);
void glGetShaderiv(GLuint shader, GLenum pname, GLint* params);
const GLubyte* glGetString(GLenum name);
GLint glGetUniformLocation(GLuint program, const GLchar* name);
void glLinkProgram(GLuint program);
void glPixelStorei(GLenum pname, GLint param);
void glPolygonOffset(GLfloat factor, GLfloat units);
void glReadPixels(GLint x, GLint y, GLsizei width, GLsizei height, GLenum format, GLenum type, void* pixels);
void glReleaseShaderCompiler(void);
void glRenderbufferStorage(GLenum target, GLenum internalformat, GLsizei width, GLsizei height);
void glScissor(GLint x, GLint y, GLsizei width, GLsizei height);
void glShaderSource(GLuint shader, GLsizei count, const GLchar* const* string, const GLint* length);
void glStencilFunc(GLenum func, GLint ref, GLuint mask);
void glStencilMask(GLuint mask);
void glStencilOp(GLenum fail, GLenum zfail, GLenum zpass);
void glTexImage2D(GLenum target, GLint level, GLint internalformat, GLsizei width, GLsizei height, GLint border, GLenum format, GLenum type, const void* pixels);
void glTexParameterf(GLenum target, GLenum pname, GLfloat param);
void glTexParameterfv(GLenum target, GLenum pname, const GLfloat* params);
void glTexParameteri(GLenum target, GLenum pname, GLint param);
void glTexSubImage2D(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLsizei width, GLsizei height, GLenum format, GLenum type, const void* pixels);
void glUniform1i(GLint location, GLint v0);
void glUseProgram(GLuint program);
void glVertexAttribPointer(GLuint index, GLint size, GLenum type, GLboolean normalized, GLsizei stride, const void* pointer);
void glViewport(GLint x, GLint y, GLsizei width, GLsizei height);

#ifdef __cplusplus
}
#endif

#endif // GLES2_GL2_H_STUB
