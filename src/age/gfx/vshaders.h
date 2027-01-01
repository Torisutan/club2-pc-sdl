// The shaders of the graphics card that the engine itself uses. The file name and all names are ours, after the messages in the exe.
#ifndef GFX_VSHADERS_H
#define GFX_VSHADERS_H

#include "gfx/d3d9.h"

void gfxCreateShaders();
void gfxReleaseShaders();
// The registers that always hold the same.
void gfxSetShaderConstants();

extern IDirect3DVertexDeclaration9 *gfxCpvInstanceDeclaration;		// 0x0085CCD8, one texture
extern IDirect3DVertexDeclaration9 *gfxCpvInstanceDeclaration2;	// 0x0085CCDC, two
extern IDirect3DVertexDeclaration9 *gfxUnlitSkinnedDeclaration;	// 0x0085CCE0
extern IDirect3DVertexDeclaration9 *gfxLitSkinned3Declaration;		// 0x0085CCE4
extern IDirect3DVertexDeclaration9 *gfxCubeMapFresnelDeclaration;	// 0x0085CCE8
extern IDirect3DVertexShader9 *gfxUnlitSkinnedShader;				// 0x0085CCEC
extern IDirect3DVertexShader9 *gfxLitSkinnedShader;				// 0x0085CCF0
extern IDirect3DVertexShader9 *gfxLitSkinned3Shader;				// 0x0085CCF4
extern IDirect3DVertexShader9 *gfxCubeMapFresnelShader;			// 0x0085CCF8
extern IDirect3DPixelShader9 *gfxFresnelShader;					// 0x0085CCFC

#endif
