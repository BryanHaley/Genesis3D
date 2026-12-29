// The parts of OpenGL 3.3 that the driver uses. SDL finds the functions.
#pragma once
#include <stddef.h>
#include <SDL3/SDL_video.h>

typedef unsigned int GLenum, GLuint, GLbitfield;
typedef int GLint, GLsizei;
typedef unsigned char GLubyte, GLboolean;
typedef float GLfloat;
typedef char GLchar;
typedef ptrdiff_t GLsizeiptr, GLintptr;

enum
{
	GL_TRIANGLES = 0x0004, GL_ZERO = 0, GL_ONE = 1, GL_SRC_ALPHA = 0x0302, GL_ONE_MINUS_SRC_ALPHA = 0x0303,
	GL_LEQUAL = 0x0203, GL_ALWAYS = 0x0207, GL_DEPTH_TEST = 0x0B71, GL_BLEND = 0x0BE2, GL_SCISSOR_TEST = 0x0C11, GL_CULL_FACE = 0x0B44,
	GL_DEPTH_CLAMP = 0x864F, GL_TEXTURE_2D = 0x0DE1, GL_UNSIGNED_BYTE = 0x1401, GL_FLOAT = 0x1406,
	GL_RGBA = 0x1908, GL_BGRA = 0x80E1, GL_BGR = 0x80E0, GL_RGBA8 = 0x8058, GL_NEAREST = 0x2600, GL_LINEAR = 0x2601,
	GL_TEXTURE_MAG_FILTER = 0x2800, GL_TEXTURE_MIN_FILTER = 0x2801, GL_TEXTURE_WRAP_S = 0x2802, GL_TEXTURE_WRAP_T = 0x2803,
	GL_REPEAT = 0x2901, GL_CLAMP_TO_EDGE = 0x812F, GL_TEXTURE0 = 0x84C0, GL_TEXTURE_MAX_LEVEL = 0x813D,
	GL_COLOR_BUFFER_BIT = 0x4000, GL_DEPTH_BUFFER_BIT = 0x0100, GL_PACK_ALIGNMENT = 0x0D05, GL_UNPACK_ALIGNMENT = 0x0CF5,
	GL_ARRAY_BUFFER = 0x8892, GL_STREAM_DRAW = 0x88E0, GL_FRAGMENT_SHADER = 0x8B30, GL_VERTEX_SHADER = 0x8B31,
	GL_COMPILE_STATUS = 0x8B81, GL_LINK_STATUS = 0x8B82, GL_FRAMEBUFFER = 0x8D40, GL_READ_FRAMEBUFFER = 0x8CA8,
	GL_DRAW_FRAMEBUFFER = 0x8CA9, GL_RENDERBUFFER = 0x8D41, GL_COLOR_ATTACHMENT0 = 0x8CE0, GL_DEPTH_ATTACHMENT = 0x8D00,
	GL_DEPTH_COMPONENT24 = 0x81A6, GL_FRAMEBUFFER_COMPLETE = 0x8CD5
};

#define GL_FUNCTIONS(F) \
	F(void, ActiveTexture, (GLenum)) \
	F(void, AttachShader, (GLuint, GLuint)) \
	F(void, BindBuffer, (GLenum, GLuint)) \
	F(void, BindFramebuffer, (GLenum, GLuint)) \
	F(void, BindRenderbuffer, (GLenum, GLuint)) \
	F(void, BindSampler, (GLuint, GLuint)) \
	F(void, BindTexture, (GLenum, GLuint)) \
	F(void, BindVertexArray, (GLuint)) \
	F(void, BlendFunc, (GLenum, GLenum)) \
	F(void, BlitFramebuffer, (GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLbitfield, GLenum)) \
	F(void, BufferData, (GLenum, GLsizeiptr, const void *, GLenum)) \
	F(void, BufferSubData, (GLenum, GLintptr, GLsizeiptr, const void *)) \
	F(GLenum, CheckFramebufferStatus, (GLenum)) \
	F(void, Clear, (GLbitfield)) \
	F(void, ClearColor, (GLfloat, GLfloat, GLfloat, GLfloat)) \
	F(void, CompileShader, (GLuint)) \
	F(GLuint, CreateProgram, (void)) \
	F(GLuint, CreateShader, (GLenum)) \
	F(void, DeleteBuffers, (GLsizei, const GLuint *)) \
	F(void, DeleteFramebuffers, (GLsizei, const GLuint *)) \
	F(void, DeleteProgram, (GLuint)) \
	F(void, DeleteRenderbuffers, (GLsizei, const GLuint *)) \
	F(void, DeleteSamplers, (GLsizei, const GLuint *)) \
	F(void, DeleteShader, (GLuint)) \
	F(void, DeleteTextures, (GLsizei, const GLuint *)) \
	F(void, DeleteVertexArrays, (GLsizei, const GLuint *)) \
	F(void, DepthFunc, (GLenum)) \
	F(void, DepthMask, (GLboolean)) \
	F(void, Disable, (GLenum)) \
	F(void, DrawArrays, (GLenum, GLint, GLsizei)) \
	F(void, Enable, (GLenum)) \
	F(void, EnableVertexAttribArray, (GLuint)) \
	F(void, FramebufferRenderbuffer, (GLenum, GLenum, GLenum, GLuint)) \
	F(void, FramebufferTexture2D, (GLenum, GLenum, GLenum, GLuint, GLint)) \
	F(void, GenBuffers, (GLsizei, GLuint *)) \
	F(void, GenFramebuffers, (GLsizei, GLuint *)) \
	F(void, GenRenderbuffers, (GLsizei, GLuint *)) \
	F(void, GenSamplers, (GLsizei, GLuint *)) \
	F(void, GenTextures, (GLsizei, GLuint *)) \
	F(void, GenVertexArrays, (GLsizei, GLuint *)) \
	F(void, GetProgramiv, (GLuint, GLenum, GLint *)) \
	F(void, GetProgramInfoLog, (GLuint, GLsizei, GLsizei *, GLchar *)) \
	F(void, GetShaderiv, (GLuint, GLenum, GLint *)) \
	F(void, GetShaderInfoLog, (GLuint, GLsizei, GLsizei *, GLchar *)) \
	F(GLint, GetUniformLocation, (GLuint, const GLchar *)) \
	F(void, LinkProgram, (GLuint)) \
	F(void, PixelStorei, (GLenum, GLint)) \
	F(void, ReadPixels, (GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void *)) \
	F(void, RenderbufferStorage, (GLenum, GLenum, GLsizei, GLsizei)) \
	F(void, SamplerParameteri, (GLuint, GLenum, GLint)) \
	F(void, Scissor, (GLint, GLint, GLsizei, GLsizei)) \
	F(void, ShaderSource, (GLuint, GLsizei, const GLchar *const *, const GLint *)) \
	F(void, TexImage2D, (GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void *)) \
	F(void, TexParameteri, (GLenum, GLenum, GLint)) \
	F(void, TexSubImage2D, (GLenum, GLint, GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, const void *)) \
	F(void, Uniform1f, (GLint, GLfloat)) \
	F(void, Uniform1i, (GLint, GLint)) \
	F(void, Uniform2f, (GLint, GLfloat, GLfloat)) \
	F(void, Uniform3f, (GLint, GLfloat, GLfloat, GLfloat)) \
	F(void, UseProgram, (GLuint)) \
	F(void, VertexAttribPointer, (GLuint, GLint, GLenum, GLboolean, GLsizei, const void *)) \
	F(void, Viewport, (GLint, GLint, GLsizei, GLsizei))

#ifdef _WIN32
#define GL_CALL __stdcall
#else
#define GL_CALL
#endif

struct GlFunctions
{
#define F(Result, Name, Parameters) Result (GL_CALL *Name) Parameters;
	GL_FUNCTIONS(F)
#undef F
};
extern GlFunctions gl;

bool LoadGlFunctions();
