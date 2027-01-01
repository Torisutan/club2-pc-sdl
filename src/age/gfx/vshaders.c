// The file name and the names are ours, see vshaders.h.
#include "gfx/vshaders.h"
#include "gfx/dx9pipe.h"
#include "core/output.h"
#include "vector/vector4.h"


// The programs, and what is in the vertices.
extern const DWORD UnlitSkinnedCode[];					// 0x00675868
extern const DWORD LitSkinnedCode[];					// 0x00675950
extern const DWORD LitSkinned3Code[];					// 0x00675B30
extern const DWORD CubeMapFresnelCode[];				// 0x00675DF0
extern const DWORD FresnelCode[];						// 0x00676088

// The end of a list of elements.
#define D3DDECL_END() { 0xff, 0, 17, 0, 0, 0 }

// Stream, offset, type, method, usage and its index. Types: 0 to 2 are as many floats less one, 4 a colour. Usages: 0 is the position,
// 1 the weights, 3 the normal, 5 the texture coordinates, 10 the colour.
static const D3DVERTEXELEMENT9 CpvInstanceElements[] = {	// 0x006760D0
	{ 0, 0, 2, 0, 0, 0 }, { 0, 12, 1, 0, 5, 0 }, { 1, 0, 4, 0, 10, 0 }, D3DDECL_END()
};
static const D3DVERTEXELEMENT9 CpvInstanceElements2[] = {	// 0x006760F0
	{ 0, 0, 2, 0, 0, 0 }, { 0, 12, 1, 0, 5, 0 }, { 0, 20, 1, 0, 5, 1 }, { 1, 0, 4, 0, 10, 0 }, D3DDECL_END()
};
static const D3DVERTEXELEMENT9 UnlitSkinnedElements[] = {	// 0x00676118
	{ 0, 0, 2, 0, 0, 0 }, { 0, 12, 4, 0, 10, 0 }, { 0, 16, 2, 0, 3, 0 }, { 0, 28, 1, 0, 5, 0 }, D3DDECL_END()
};
static const D3DVERTEXELEMENT9 LitSkinned3Elements[] = {	// 0x00676140
	{ 0, 0, 2, 0, 0, 0 }, { 0, 12, 4, 0, 10, 0 }, { 0, 16, 1, 0, 1, 0 }, { 0, 24, 2, 0, 3, 0 }, { 0, 36, 1, 0, 5, 0 }, D3DDECL_END()
};
static const D3DVERTEXELEMENT9 CubeMapFresnelElements[] = {	// 0x00676170
	{ 0, 0, 2, 0, 0, 0 }, { 0, 12, 2, 0, 3, 0 }, { 0, 24, 1, 0, 5, 0 }, D3DDECL_END()
};

static Vector4 Ones(1.0f, 1.0f, 1.0f, 1.0f);
static Vector4 BoneScale(256.0f, 256.0f, 256.0f, 256.0f);
static Vector4 Zeros;

IDirect3DVertexDeclaration9 *gfxCpvInstanceDeclaration;
IDirect3DVertexDeclaration9 *gfxCpvInstanceDeclaration2;
IDirect3DVertexDeclaration9 *gfxUnlitSkinnedDeclaration;
IDirect3DVertexDeclaration9 *gfxLitSkinned3Declaration;
IDirect3DVertexDeclaration9 *gfxCubeMapFresnelDeclaration;
IDirect3DVertexShader9 *gfxUnlitSkinnedShader;
IDirect3DVertexShader9 *gfxLitSkinnedShader;
IDirect3DVertexShader9 *gfxLitSkinned3Shader;
IDirect3DVertexShader9 *gfxCubeMapFresnelShader;
IDirect3DPixelShader9 *gfxFresnelShader;

// 0x005FC060
void gfxReleaseShaders()
{
	if (gfxUnlitSkinnedShader) {
		gfxReleaseShader(gfxUnlitSkinnedShader);
		gfxUnlitSkinnedShader = 0;
	}
	if (gfxLitSkinnedShader) {
		gfxReleaseShader(gfxLitSkinnedShader);
		gfxLitSkinnedShader = 0;
	}
	if (gfxLitSkinned3Shader) {
		gfxReleaseShader(gfxLitSkinned3Shader);
		gfxLitSkinned3Shader = 0;
	}
	if (gfxCubeMapFresnelShader) {
		gfxReleaseShader(gfxCubeMapFresnelShader);
		gfxCubeMapFresnelShader = 0;
	}
	if (gfxCpvInstanceDeclaration) {
		gfxCpvInstanceDeclaration->Release();
		gfxCpvInstanceDeclaration = 0;
	}
	if (gfxCpvInstanceDeclaration2) {
		gfxCpvInstanceDeclaration2->Release();
		gfxCpvInstanceDeclaration2 = 0;
	}
	if (gfxUnlitSkinnedDeclaration) {
		gfxUnlitSkinnedDeclaration->Release();
		gfxUnlitSkinnedDeclaration = 0;
	}
	if (gfxLitSkinned3Declaration) {
		gfxLitSkinned3Declaration->Release();
		gfxLitSkinned3Declaration = 0;
	}
	if (gfxCubeMapFresnelDeclaration) {
		gfxCubeMapFresnelDeclaration->Release();
		gfxCubeMapFresnelDeclaration = 0;
	}
	if (gfxFresnelShader) {
		gfxReleaseShader(gfxFresnelShader);
		gfxFresnelShader = 0;
	}
}

// 0x005FC150
void gfxSetShaderConstants()
{
	lpD3DDevice->SetVertexShaderConstantF(8, &Ones.x, 1);
	lpD3DDevice->SetVertexShaderConstantF(9, &BoneScale.x, 1);
	lpD3DDevice->SetVertexShaderConstantF(10, &Zeros.x, 1);
}

// 0x005FC1A0
void gfxCreateShaders()
{
	if (FAILED(gfxCreateVertexDeclaration(CpvInstanceElements, &gfxCpvInstanceDeclaration)))
		Displayf("Failed to create CpvInstance Vertex Declaration");
	if (FAILED(gfxCreateVertexDeclaration(CpvInstanceElements2, &gfxCpvInstanceDeclaration2)))
		Displayf("Failed to create CpvInstance Vertex Declaration 2");
	if (FAILED(gfxCreateVertexDeclaration(UnlitSkinnedElements, &gfxUnlitSkinnedDeclaration)))
		Displayf("Failed to create Unlitskinned Vertex Declaration");
	if (FAILED(gfxCreateVertexDeclaration(LitSkinned3Elements, &gfxLitSkinned3Declaration)))
		Displayf("Failed to create LitSkinned3 Vertex Declaration");
	if (FAILED(gfxCreateVertexDeclaration(CubeMapFresnelElements, &gfxCubeMapFresnelDeclaration)))
		Displayf("Failed to create CubeMap Fresnel Vertex Declaration");
	if (FAILED(gfxCreateVertexShader(UnlitSkinnedCode, &gfxUnlitSkinnedShader)))
		Displayf("Failed to create Unlitskinned Vertex Shader");
	if (FAILED(gfxCreateVertexShader(LitSkinnedCode, &gfxLitSkinnedShader)))
		Displayf("Failed to create Litskinned Vertex Shader");
	if (FAILED(gfxCreateVertexShader(LitSkinned3Code, &gfxLitSkinned3Shader)))
		Displayf("Failed to create Litskinned3 Vertex Shader");
	if (FAILED(gfxCreateVertexShader(CubeMapFresnelCode, &gfxCubeMapFresnelShader)))
		Displayf("Failed to create cubemap fresnel Vertex Shader");
	if (gfxHasPixelShaders && FAILED(gfxCreatePixelShader(FresnelCode, &gfxFresnelShader)))
		Displayf("Failed to create fresnel Pixel Shader");
	gfxSetShaderConstants();
}
