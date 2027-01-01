// The blur of a view when the car is fast: the last frame once more, a bit larger. The file name is in the exe; the names are ours.
#include "mceffects/turboblurx.h"
#include "data/random.h"
#include "data/timemgr.h"
#include "gfx/dx9pipe.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/vgl.h"
#include "gfx/viewport.h"
#include "mcgame/mcdata.h"
#include "mcgame/pcoptions.h"
#include <math.h>


mcTurboBlur *mcTurboBlur::Instance;
bool AlwaysTurboBlur;

// 0x00512F00
mcTurboBlur::mcTurboBlur()
{
	Unknown20 = 0.9f;
	Amounts[0] = 0.0f;
	Unknown24 = 0;
}


// 0x00512F20
void mcTurboBlur::Draw(int view)
{
	if (!PCOptions.GetFullScreenEffects())
		return;

	float amount = Instance->Amounts[view];
	int border = 0;
	float red = 0.0f;
	float green = 0.0f;
	float blue = 0.0f;
	if ((1 << view & Instance->Unknown24 || AlwaysTurboBlur) && !GAMESTATE->SimulationPaused && !GAMESTATE->PausedLocally) {
		border = (int)((LocalRandom.frand() + 1.0f) * 10.0f);
		if (LocalRandom.irand() % 2)
			border = -border;
		amount = 0.75f;
		red = (float)cos(datTimeManager::GetElapsedTime() * 4.0f);
		green = (float)cos(datTimeManager::GetElapsedTime() * 3.85f);
		blue = (float)cos(datTimeManager::GetElapsedTime() * 2.66f);
	} else if (amount <= 0.01f) {
		return;
	}

	gfxRenderState::Default();
	gfxRenderState::SetZCompare(gfxCompareAlways);
	gfxRenderState::SetZWriteEnable(false);
	gfxCullMode cull = gfxRenderState::GetCull();
	gfxRenderState::SetCull((gfxCullMode)1);
	gfxSetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE2X);
	gfxSetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
	gfxSetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
	gfxSetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
	IDirect3DTexture9 *frame = gfxGetLastFrameTexture();
	lpD3DDevice->SetTexture(0, frame);

	int left = gfxPipeline::m_Viewport->CurrentWindow.X;
	int right = left + gfxPipeline::m_Viewport->CurrentWindow.Width - 1;
	int top = gfxPipeline::m_Viewport->CurrentWindow.Y;
	int bottom = top + gfxPipeline::m_Viewport->CurrentWindow.Height - 1;
	float moveX = LocalRandom.frand(0.75f);
	float moveY = LocalRandom.frand(0.75f);
	float scaleX = 1.0f / gfxPipeline::m_iWidth;
	float scaleY = 1.0f / gfxPipeline::m_iHeight;
	float s0 = ((float)left + border + moveX) * scaleX;
	float s1 = ((float)right + moveX - border) * scaleX;
	float t0 = ((float)top + border + moveY) * scaleY;
	float t1 = ((float)bottom + moveY - border) * scaleY;

	vglSetScreenMode(true);
	vglBegin(gfxTriangleStrip, 4);
	vglColor4f(red * 0.25f + 0.5f, green * 0.25f + 0.5f, blue * 0.25f + 0.5f, amount);
	vglTexCoord2f(s1, t0);
	vglVertex2i(right, top);
	vglTexCoord2f(s1, t1);
	vglVertex2i(right, bottom);
	vglTexCoord2f(s0, t0);
	vglVertex2i(left, top);
	vglTexCoord2f(s0, t1);
	vglVertex2i(left, bottom);
	vglEnd();
	vglSetScreenMode(false);

	lpD3DDevice->SetTexture(0, 0);
	gfxRenderState::SetZCompare(gfxCompareLessEqual);
	gfxRenderState::SetZWriteEnable(true);
	gfxRenderState::SetCull(cull);
}

// LINK merged what follows with functions of other files.
// 0x005C3560
mcTurboBlur::~mcTurboBlur()
{
}
