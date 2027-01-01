// The file name is from the exe (allocation). The names are ours.
#include "mceffects/handofgod.h"

#include "core/new.h"
#include "data/timemgr.h"
#include "gfx/color.h"
#include "gfx/draw.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "gfx/viewport.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcvolumegroup.h"
#include "mceffects/mceffects.h"
#include "snd_control/control.h"
#include "vector/mathutil.h"


bool Unknown00662DB8 = true;

static gfxTexture *FlashTexture;                         // 0x0069C864

// 0x00503B80
mcHandOfGod::~mcHandOfGod()
{
	delete Sound;
}

// 0x00503B90
void LoadHandOfGod()
{
	FlashTexture = gfxGetTexture("fx_flash03", true, false);
}

// 0x00503BB0
void FreeHandOfGod()
{
	if (FlashTexture)
		gfxReleaseTexture(FlashTexture);
	FlashTexture = 0;
}

// 0x00503BD0
void mcHandOfGod::Reset()
{
	Active = false;
	Duration = 0.25f;
	StartTime = 0.0f;
}

// 0x00503BF0
void mcHandOfGod::Draw()
{
	gfxRenderState::SetZCompare(gfxCompareAlways);
	gfxRenderState::SetZWriteEnable(false);
	gfxRenderState::SetBlendSet(gfxBlendNormal, 128);
	if (!Active)
		return;
	float time = datTimeManager::GetElapsedTime() - StartTime;
	if (time > Duration) {
		Active = false;
		return;
	}
	if (Unknown00662DB8) {
		float alpha = (cosf(time / Duration * (PI * 0.5f)) + 1.0f) * 0.5f;
		if (alpha > 1.0f)
			alpha = 1.0f;
		float flashAlpha = alpha;
		if (alpha <= 0.01f)
			alpha = 0.01f;

		gfxRenderState::SetTexture(0);
		const gfxViewport::Window &window = gfxPipeline::m_Viewport->CurrentWindow;
		gfxDrawRect(window.X, window.Y, window.X + window.Width, window.Y + window.Height, 0, 8, 8, 0, PackColor(0.0f, 0.2f, 0.1f, alpha), 0, 0, 0);

		gfxRenderState::SetBlendSet(gfxBlendNormal, 128);
		gfxRenderState::SetTexture(FlashTexture);
		int width = gfxPipeline::m_Viewport->CurrentWindow.Width / 2;
		int height = gfxPipeline::m_Viewport->CurrentWindow.Height / 2;
		int x = gfxPipeline::m_Viewport->CurrentWindow.X + width;
		int y = gfxPipeline::m_Viewport->CurrentWindow.Y + height;
		float size = alpha * 40.0f;
		int high = (int)(128.0f - size);
		int low = (int)size;
		gfxDrawRect(x - width, y - height, x + width, y + height, low, low, high, high, PackColor(1.0f, 1.0f, 1.0f, flashAlpha), 0, 0, 0);
	}
}

// 0x00503DB0
void mcHandOfGod::Start()
{
	StartTime = datTimeManager::GetElapsedTime();
	Active = true;
	Sound->Play();
}

// 0x00503DD0
mcHandOfGod::mcHandOfGod()
{
	Reset();
#line 22
	Sound = NEW sndControl("HUD:hand_of_god");
	Sound->SetGroup(AUDIOMGR->HudGroup);
}

// LINK merged what follows with functions of other files.
// 0x005C3560
void mcHandOfGod::Unknown5C3560()
{
}
