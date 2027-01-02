// The file name and all names are ours; the messages of the exe call the shaders CubeMapFresnel.
#ifndef GFX_CUBEMAP_H
#define GFX_CUBEMAP_H

#include "gfx/programs.h"
#include "vector/matrix44.h"

class gfxViewport;

// The world around a point, drawn into the six sides of a cube, for what a car reflects.
class gfxCubeMap {
public:
	enum { SideCount = 6 };

	gfxCubeMap();
	~gfxCubeMap();

	void Init(int size, float nearClip, float farClip);
	// Draws the sides one after another.
	void Begin();
	void BeginSide(Matrix44 camera, int side);
	void End();
	// Uses it as the texture of a stage.
	void SetTexture(int stage);

	// The state for models that reflect it.
	// Returns true if that was set already.
	static bool BeginReflection();
	static void EndReflection();

	static void SetPrograms(gfxVertexProgram vertex, gfxPixelProgram pixel);
	// What the program of the vertices gets as Fresnel. The last two are multiplied with the power of the material.
	static void SetConstants(float y, float w, float z);
	static void GetConstants(float &y, float &w, float &z);

private:
	unsigned int Texture;                                // the names for OpenGL
	unsigned int Depths[SideCount];
	Matrix44 SavedCamera;                                // +0x3C
	gfxViewport *Viewport;                               // +0x7C
	gfxViewport *SavedViewport;                          // +0x80
};

#endif
