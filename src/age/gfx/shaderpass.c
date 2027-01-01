// The file name is ours: the exe has these functions between those of fvf.c and sprites.c, away from shader.c. The names are ours too.
#include "gfx/shader.h"
#include "gfx/dx9pipe.h"
#include "gfx/material.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"


// Turns off the stage after the one that is set.
bool gfxDisableNextStage = true;

void (*gfxBeginShader)(gfxMaterial *material, gfxTexture *texture0, gfxTexture *texture1);
void (*gfxEndShader)(gfxMaterial *material, gfxTexture *texture0, gfxTexture *texture1);

// 0x005FB410
bool gfxSetShaderTexture(int stage, gfxTexture *texture)
{
	if (texture)
		gfxRenderState::SetTexture(stage, texture);
	else
		gfxRenderState::SetTexture(stage, 0);
	if (gfxDisableNextStage && stage < 2) {
		gfxSetTextureStageState(stage + 1, D3DTSS_COLOROP, D3DTOP_DISABLE);
		gfxSetTextureStageState(stage + 1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
	}
	return true;
}

// 0x005FB4B0
bool gfxShader::Begin(int)
{
	if (gfxRenderState::GetCull() == gfxCullClockwise && Texture0 && Texture0->TexEnv & gfxTexEnvTwoSided)
		lpD3DDevice->SetRenderState(D3DRS_CULLMODE, gfxCullNone);
	if (gfxBeginShader)
		gfxBeginShader(Material, Texture0, Texture1);
	else
		gfxSetShaderTexture(0, Texture0);
	if (!Texture0)
		gfxRenderState::SetMaterial(Material);
	return true;
}

// 0x005FB520
void gfxShader::End()
{
	if (gfxRenderState::GetCull() == gfxCullClockwise && Texture0 && Texture0->TexEnv & gfxTexEnvTwoSided)
		lpD3DDevice->SetRenderState(D3DRS_CULLMODE, gfxCullClockwise);
	if (gfxEndShader)
		gfxEndShader(Material, Texture0, Texture1);
	if (!Texture0)
		gfxRenderState::SetMaterial(&gfxMaterial::FlatWhite);
}
