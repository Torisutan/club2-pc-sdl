// Draws polygons vertex by vertex. Names from the Midtown Madness 2 linker map (vgl.obj, rglext.obj), except the ones marked as ours.
#ifndef GFX_VGL_H
#define GFX_VGL_H

#include "gfx/color.h"
#include "vector/vector2.h"
#include "vector/vector3.h"

class gfxTexture;
struct IDirect3DVertexBuffer9;

enum gfxDrawMode { gfxPoints = 1, gfxLines, gfxLineStrip, gfxTriangles, gfxTriangleStrip, gfxTriangleFan };	// our names

void vglBegin(gfxDrawMode mode, int count);
void vglEnd();
void vglEnd(int count);                                  // draws only the first of the vertices of vglBegin
void vglBindTexture(gfxTexture *texture);

// The format of the next vertices: they go into bufferCount vertex buffers by turns, each with room for vertexCount.
void vglSetFormat(unsigned int fvf, int bufferCount, int vertexCount);
void vglKill();                                          // our name
// The next vglBegin starts a new vertex buffer. Our name.
void vglRestartBuffers();
// Coordinates are pixels until it is turned off again. Our name.
void vglSetScreenMode(bool enable);
void rglWorldIdentity();

extern void (*vglVertex)(float x, float y, float z);

// The next vertex in the vertex buffer. Our names.
struct vglBufferVertex {
	float x, y, z;
	unsigned int Color;
	float s, t;
};
extern vglBufferVertex *vglCurrentVertex;                // 0x0085B2AC

extern unsigned int vglCurrentColor;
extern float vglCurrentS;
extern float vglCurrentT;

// A vertex with a normal, with and without a colour. Our names.
struct vglNormalVertex {
	float x, y, z;
	float nx, ny, nz;
	float s, t;
};
struct vglColorNormalVertex {
	float x, y, z;
	float nx, ny, nz;
	unsigned int Color;
	float s, t;
};

extern int vglCount;

// A vertex with the current color and texture coordinates. vglVertex points to this one for the vertices of the default format, but
// most of the game calls it directly. The name follows the others. The exe has a copy that is not inlined at 0x0045CAA0.
inline void vgl_VERTEX_VCT1(float x, float y, float z)
{
	vglBufferVertex *vertex = vglCurrentVertex;
	vertex->x = x;
	vertex->y = y;
	vertex->z = z;
	vertex->Color = vglCurrentColor;
	vertex->s = vglCurrentS;
	vertex->t = vglCurrentT;
	vglCurrentVertex++;
}

// The same from a vector. Our name.
inline void vgl_VERTEX_VCT1(const Vector3 &position)
{
	vglBufferVertex *vertex = vglCurrentVertex;
	vertex->x = position.x;
	vertex->y = position.y;
	vertex->z = position.z;
	vertex->Color = vglCurrentColor;
	vertex->s = vglCurrentS;
	vertex->t = vglCurrentT;
	vglCurrentVertex++;
}

inline void vglTexCoord2f(float s, float t) { vglCurrentS = s; vglCurrentT = t; }
inline void vglTexCoord2f(const Vector2 &coord) { vglCurrentS = coord.x; vglCurrentT = coord.y; }	// our name
inline void vglVertex2i(int x, int y) { vgl_VERTEX_VCT1((float)x, (float)y, 0.0f); }
inline void vglVertex3f(float x, float y, float z) { vglVertex(x, y, z); }

inline void vglColor(unsigned int color) { vglCurrentColor = color; }
inline void vglColor3f(float red, float green, float blue)
{
	vglCurrentColor = ((0xffffff00 | (unsigned char)(red * 255.0f)) << 8 | (unsigned char)(green * 255.0f)) << 8 | (unsigned char)(blue * 255.0f);
}
inline void vglColor4f(float red, float green, float blue, float alpha) { vglCurrentColor = PackColor(red, green, blue, alpha); }
inline void vglColor(const Vector4 &color) { vglCurrentColor = PackColor(color.x, color.y, color.z, color.w); }	// not inlined at 0x0045F900

#endif
