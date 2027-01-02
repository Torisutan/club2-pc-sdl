// The OpenGL side of gfxPipeline, for the files that draw. The file is glpipe.c; the names are ours.
#ifndef GFX_GLPIPE_H
#define GFX_GLPIPE_H

#include "gfx/gl.h"
#include "gfx/vgl.h"

class gfxTexture;

// The parts of a vertex, which are the inputs of the vertex programs.
enum gfxVertexPart { gfxPartPosition, gfxPartColor, gfxPartTexCoord0, gfxPartTexCoord1, gfxPartNormal, gfxPartWeights, gfxPartCount };

// Where they are.
struct gfxVertexLayout {
	bool OnScreen;                                       // the position is in pixels and has 1 / w
	bool OwnColors;                                      // the colors are in another buffer, see gfxSetColors
	unsigned char Stride;
	signed char Offsets[gfxPartCount];                   // -1 for what the vertex does not have
};

gfxVertexLayout gfxMakeLayout(unsigned int fvf);

// Vertices in a buffer, with their indices if there are any.
struct gfxVertexArray {
	GLuint Array;
	bool OnScreen;
	bool OwnColors;
	bool HasColors;
};
void gfxCreateVertexArray(gfxVertexArray &array, GLuint vertices, GLuint indices, const gfxVertexLayout &layout);
void gfxDeleteVertexArray(gfxVertexArray &array);

// What is drawn next.
void gfxSetColors(GLuint buffer, int offset);           // for the next gfxSetVertexArray with OwnColors
void gfxSetVertexArray(const gfxVertexArray &array);
void gfxDrawIndexed(gfxDrawMode mode, int firstIndex, int indexCount);
// Draws vertices that are used only once. The layout has to be a static one.
void gfxDrawVertices(gfxDrawMode mode, const void *vertices, int count, const gfxVertexLayout &layout);
extern gfxVertexArray gfxCurrentVertices;

GLuint gfxCreateBuffer(int size, const void *data);
void gfxDeleteBuffer(GLuint buffer);

void gfxBindTexture(int stage, GLenum target, GLuint texture);
void gfxDeleteTexture(GLuint texture);

// Draws into these from now on. target: GL_TEXTURE_2D or a side of a cube.
void gfxSetTarget(GLenum target, GLuint color, GLuint depth);
// Back to the target of gfxPipeline::SetRenderTarget.
void gfxRestoreTarget();

gfxTexture *gfxGetFrameTexture();                        // 0x005F0090, what is drawn for the screen
gfxTexture *gfxGetLastFrameTexture();                    // 0x005F00A0, the same of the last frame, or 0 without frame blending

#endif
