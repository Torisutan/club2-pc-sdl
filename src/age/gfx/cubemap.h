// The file name and all names are ours; gfxModel and vshaders.c have shaders called CubeMapFresnel in the messages of the exe.
#ifndef GFX_CUBEMAP_H
#define GFX_CUBEMAP_H

#include "vector/matrix44.h"

class gfxViewport;
struct IDirect3DCubeTexture9;
struct IDirect3DPixelShader9;
struct IDirect3DSurface9;
struct IDirect3DVertexShader9;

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

	// The state of the device for models that reflect it, without shaders if there is no hardware for them.
	// Returns true if that was set already.
	static bool BeginReflection(bool useShaders);
	static void EndReflection();

	// The shaders for that, 0 for those of the engine.
	static void SetVertexShader(IDirect3DVertexShader9 *shader);
	static void SetPixelShader(IDirect3DPixelShader9 *shader);
	// The last three values of a register of the shader. The last two are multiplied with the power of the material.
	static void SetConstants(float y, float w, float z);
	static void GetConstants(float &y, float &w, float &z);

private:
	IDirect3DCubeTexture9 *Texture;                      // +0x00
	IDirect3DSurface9 *Sides[SideCount];                 // +0x04
	IDirect3DSurface9 *SavedTarget;                      // +0x1C
	IDirect3DSurface9 *SavedDepth;                       // +0x20
	IDirect3DSurface9 *DepthSurfaces[SideCount];         // +0x24
	Matrix44 SavedCamera;                                // +0x3C
	gfxViewport *Viewport;                               // +0x7C
	gfxViewport *SavedViewport;                          // +0x80
};

#endif
