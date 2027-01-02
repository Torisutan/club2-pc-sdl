// Names: gfxRenderState in the Midtown Madness 2 linker map (rstate.obj), where it was an object that collected changes until a flush.
// Here all is static. What the programs of the graphics card read is collected until Flush, the rest is set at once. SetZWriteEnable and SetCull: mc2hook/age/gfx/rstate.h (MIT).
#ifndef GFX_RSTATE_H
#define GFX_RSTATE_H

#include "gfx/programs.h"
#include "gfx/viewport.h"
#include "vector/matrix44.h"

class Matrix34;
class gfxLight;
class gfxMaterial;
class gfxTexture;

enum gfxBlendSet : int { gfxBlendNormal = 0, gfxBlendAdd = 2, gfxBlendAddAll = 7 };	// 0 to 18, our names

// Our names.
enum gfxCullMode { gfxCullNone = 1, gfxCullClockwise, gfxCullCounterClockwise };
enum gfxCompare { gfxCompareLess = 2, gfxCompareEqual, gfxCompareLessEqual, gfxCompareGreater, gfxCompareNotEqual, gfxCompareGreaterEqual, gfxCompareAlways };
enum gfxBlend {
	gfxBlendZero = 1, gfxBlendOne, gfxBlendSrcColor, gfxBlendInvSrcColor, gfxBlendSrcAlpha, gfxBlendInvSrcAlpha, gfxBlendDestAlpha, gfxBlendInvDestAlpha
};
enum gfxBlendOp { gfxBlendOpAdd = 1, gfxBlendOpReverseSubtract = 3 };

class gfxRenderState {
public:
	enum { MaxLights = 3 };								// our name

	static void Default();
	static void SetSrcBlend(gfxBlend blend);				// fireboyd78
	static void SetDestBlend(gfxBlend blend);				// fireboyd78
	static void SetBlendOp(gfxBlendOp op);					// our name
	static void SetBlendSet(gfxBlendSet set, unsigned char alphaRef);
	static gfxBlendSet GetBlendSet() { return BlendSet; }
	static void SetZWriteEnable(bool enable);
	static bool GetZWriteEnable() { return ZWriteEnable; }
	static void SetZCompare(gfxCompare compare);			// our name
	static void SetZTestEnable(bool enable) { SetZCompare(enable ? gfxCompareLessEqual : gfxCompareAlways); }	// our name
	static bool GetZTestEnable() { return ZCompare != gfxCompareAlways; }										// our name
	static void SetCull(gfxCullMode mode);					// mc2hook
	static gfxCullMode GetCull() { return Cull; }
	static void SetAlphaRef(unsigned char alphaRef);		// our name
	static unsigned char GetAlphaRef() { return AlphaRef; }
	static void SetAlphaCompare(gfxCompare compare);		// our name
	static gfxCompare GetAlphaCompare() { return AlphaCompare; }
	static void SetFog(bool enable);						// our name
	static bool GetFog() { return Fog; }
	static void SetFogColor(unsigned int color);			// our name
	static void SetFogStart(float start);					// our name
	static void SetFogEnd(float end);						// our name
	static bool GetAlphaBlend() { return AlphaBlend; }
	static gfxCompare GetZCompare() { return ZCompare; }
	static void FUN_005ee8f0(float value);
	static float GetUnknown008583E4() { return Unknown008583E4; }
	static void FUN_005edcc0(int value);
	static void SetWorld(const Matrix44 &world);			// 0x005EDB30, our name
	static void SetWorld(const Matrix34 &world);			// 0x005EDB50
	static void SetAlphaBlend(bool enable);					// our name, the alpha test goes with it
	static void SetColorWrite(bool color, bool alpha);		// our name
	static void SetLighting(bool enable);					// our name
	static bool GetLighting() { return Lighting; }

	// The color of what is drawn without a texture. 0 and -1 (white): only the texture. Our name.
	static void SetColor(unsigned int color);
	static void SetMaterial(const gfxMaterial *material);	// our name
	static void SetAmbient(unsigned int color);				// our name
	static unsigned int GetAmbient() { return Ambient; }
	static void SetLight(int index, const gfxLight *light);
	static void LightEnable(int index, bool enable);
	static bool IsLightEnabled(int index) { return (EnabledLights >> index & 1) != 0; }	// our name
	static void DisableAllLights();

	static const gfxTexture *GetTexture() { return Texture; }
	static void SetTexture(gfxTexture *texture);			// 0x005EE950, our name
	static void SetTexture(int stage, gfxTexture *texture);	// 0x005EDCD0, our name
	// size: how many texture coordinates the matrix makes, 0 for no matrix.
	static void SetTexTransform(int stage, int size, bool projected, gfxTexSource source);
	static void SetTexMatrix(int stage, const Matrix44 &matrix);
	// These last until the next SetTexture. Our names.
	static void SetTexClamp(int stage, bool u, bool v);
	static void SetTexFilter(int stage, bool smoothMin, bool smoothMag, bool smoothMip);
	static void SetTexSharp(int stage, bool sharp);			// our name, reads finer mipmaps until it is set again
	static void CreateSamplers();							// our name

	// Our names. Default does not touch them.
	static void SetVertexProgram(gfxVertexProgram program) { VertexProgram = program; }
	static void SetPixelProgram(gfxPixelProgram program) { PixelProgram = program; }
	static gfxPixelProgram GetPixelProgram() { return PixelProgram; }
	static void SetFresnel(const Vector4 &fresnel);

	static void SetWindow(const gfxViewport::Window &window);	// our name, for gfxViewport
	static void SetProjection(const Matrix44 &projection);	// our name, for gfxViewport
	static void RestoreWriteMasks();						// our name, after something else set those of OpenGL
	static void Flush();									// before something is drawn

	static void SetCamera(const Matrix44 &camera);			// 0x005EE900
	static void SetCamera(const Matrix34 &camera);			// 0x005EE930, mc2hook
	static const Matrix44 &GetWorld() { return sm_World; }
	static const Matrix44 &GetCamera() { return sm_Camera; }
	static const Matrix44 &GetView() { return sm_View; }
	static const Matrix44 &GetFullComposite() { return sm_FullComposite; }

	// These are up to date. Our names.
	static const Matrix44 &GetComposite() { Update(); return sm_Composite; }
	static const Matrix44 &GetCompositeTranspose() { Update(); return sm_CompositeTranspose; }
	static const Matrix44 &GetModelview() { Update(); return sm_Modelview; }

	static void Regenerate();								// makes the products of the matrices
	static void Update() { if (m_Touched) Regenerate(); }	// our name

private:
	static void TouchWorld();								// our name
	static void UpdateFogScale();							// our name
	static void UpdateAlphaTest();							// our name

	static Matrix44 sm_View;
	static Matrix44 sm_Composite;							// from the model to the clip space
	static Matrix44 sm_World;
	static Matrix44 sm_Camera;
	static Matrix44 sm_FullComposite;						// from the model to the screen
	static Matrix44 sm_CompositeTranspose;					// our name, for the vertex shaders
	static Matrix44 sm_Modelview;
	static bool m_Touched;									// Regenerate has to be called

	static float FogEnd;
	static unsigned int Color;
	static unsigned char AlphaRef;
	static float Unknown008583E4;
	static gfxCompare ZCompare;
	static float FogStart;
	static gfxTexture *Texture;
	static gfxBlendSet BlendSet;
	static const gfxMaterial *Material;
	static bool ZWriteEnable;
	static int Unknown00858408;
	static unsigned int FogColor;
	static unsigned int Ambient;
	static unsigned int EnabledLights;						// a bit for each
	static gfxCullMode Cull;
	static unsigned char BlendAlphaRef;
	static gfxCompare AlphaCompare;
	static bool AlphaBlend;
	static bool Fog;
	static bool Lighting;

	// Our names.
	static gfxProgramState State;
	static bool StateTouched;								// State has to be uploaded
	static bool MatricesTouched;							// the matrices of State have to be made
	static Matrix44 Projection;
	static bool ColorWrite, AlphaWrite;
	static gfxVertexProgram VertexProgram;
	static gfxPixelProgram PixelProgram;
};

extern const Matrix44 gfxIdentity;						// 0x00674FD0, our name

#endif
