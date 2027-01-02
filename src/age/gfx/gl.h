// OpenGL 3.3 for the files of this library. The library of the system has only the older functions, the others are asked from the driver.
#ifndef GFX_GL_H
#define GFX_GL_H

#ifdef _WIN32
// gl.h needs these two of windows.h, whose other macros would rename functions of the game.
#ifndef _WINDOWS_
#define APIENTRY __stdcall
#define WINGDIAPI __declspec(dllimport)
#endif
#include <GL/gl.h>
#include <SDL3/SDL_opengl_glext.h>
#ifndef _WINDOWS_
#undef APIENTRY
#undef WINGDIAPI
#endif
#define GL_FUNCTIONS_1_4(FUNCTION) \
	FUNCTION(PFNGLACTIVETEXTUREPROC, glActiveTexture) \
	FUNCTION(PFNGLBLENDEQUATIONPROC, glBlendEquation) \
	FUNCTION(PFNGLCOMPRESSEDTEXIMAGE2DPROC, glCompressedTexImage2D)
#else
#include <SDL3/SDL_opengl.h>
#define GL_FUNCTIONS_1_4(FUNCTION)       // are in the library there
#endif

#define GL_FUNCTIONS(FUNCTION) \
	GL_FUNCTIONS_1_4(FUNCTION) \
	FUNCTION(PFNGLATTACHSHADERPROC, glAttachShader) \
	FUNCTION(PFNGLBINDBUFFERPROC, glBindBuffer) \
	FUNCTION(PFNGLBINDBUFFERRANGEPROC, glBindBufferRange) \
	FUNCTION(PFNGLBINDFRAMEBUFFERPROC, glBindFramebuffer) \
	FUNCTION(PFNGLBINDSAMPLERPROC, glBindSampler) \
	FUNCTION(PFNGLBINDVERTEXARRAYPROC, glBindVertexArray) \
	FUNCTION(PFNGLBLITFRAMEBUFFERPROC, glBlitFramebuffer) \
	FUNCTION(PFNGLBUFFERDATAPROC, glBufferData) \
	FUNCTION(PFNGLBUFFERSUBDATAPROC, glBufferSubData) \
	FUNCTION(PFNGLCOMPILESHADERPROC, glCompileShader) \
	FUNCTION(PFNGLCREATEPROGRAMPROC, glCreateProgram) \
	FUNCTION(PFNGLCREATESHADERPROC, glCreateShader) \
	FUNCTION(PFNGLDELETEBUFFERSPROC, glDeleteBuffers) \
	FUNCTION(PFNGLDELETEPROGRAMPROC, glDeleteProgram) \
	FUNCTION(PFNGLDELETESHADERPROC, glDeleteShader) \
	FUNCTION(PFNGLDELETEVERTEXARRAYSPROC, glDeleteVertexArrays) \
	FUNCTION(PFNGLENABLEVERTEXATTRIBARRAYPROC, glEnableVertexAttribArray) \
	FUNCTION(PFNGLFRAMEBUFFERTEXTURE2DPROC, glFramebufferTexture2D) \
	FUNCTION(PFNGLGENBUFFERSPROC, glGenBuffers) \
	FUNCTION(PFNGLGENFRAMEBUFFERSPROC, glGenFramebuffers) \
	FUNCTION(PFNGLGENSAMPLERSPROC, glGenSamplers) \
	FUNCTION(PFNGLGENVERTEXARRAYSPROC, glGenVertexArrays) \
	FUNCTION(PFNGLGETPROGRAMINFOLOGPROC, glGetProgramInfoLog) \
	FUNCTION(PFNGLGETPROGRAMIVPROC, glGetProgramiv) \
	FUNCTION(PFNGLGETSHADERINFOLOGPROC, glGetShaderInfoLog) \
	FUNCTION(PFNGLGETSHADERIVPROC, glGetShaderiv) \
	FUNCTION(PFNGLGETUNIFORMBLOCKINDEXPROC, glGetUniformBlockIndex) \
	FUNCTION(PFNGLGETUNIFORMLOCATIONPROC, glGetUniformLocation) \
	FUNCTION(PFNGLLINKPROGRAMPROC, glLinkProgram) \
	FUNCTION(PFNGLSAMPLERPARAMETERFPROC, glSamplerParameterf) \
	FUNCTION(PFNGLSAMPLERPARAMETERIPROC, glSamplerParameteri) \
	FUNCTION(PFNGLSHADERSOURCEPROC, glShaderSource) \
	FUNCTION(PFNGLUNIFORM1IPROC, glUniform1i) \
	FUNCTION(PFNGLUNIFORMBLOCKBINDINGPROC, glUniformBlockBinding) \
	FUNCTION(PFNGLUSEPROGRAMPROC, glUseProgram) \
	FUNCTION(PFNGLVERTEXATTRIB4FPROC, glVertexAttrib4f) \
	FUNCTION(PFNGLVERTEXATTRIBPOINTERPROC, glVertexAttribPointer)

#define DECLARE(type, name) extern type name;
GL_FUNCTIONS(DECLARE)
#undef DECLARE

// Gets the functions from the current context. Returns the name of one that is missing, or 0.
const char *gfxLoadGl();

// A buffer for what is used once. Each piece goes behind the last, so that nothing waits for the card to finish with the one before.
class gfxStreamBuffer {
public:
	void Create(GLenum target);
	void Release();
	// Returns where the piece is, a multiple of alignment. If the buffer was full, the pieces before are gone.
	int Write(const void *data, int size, int alignment);

	GLuint Buffer;

private:
	enum { Size = 4 << 20 };

	GLenum Target;
	int Used;
};

#endif
