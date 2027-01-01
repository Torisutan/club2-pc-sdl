// The file name follows pipecom.obj in the Midtown Madness 2 linker map, which has these functions. For the names see pipeline.h.
#include "gfx/pipeline.h"
#include "gfx/image.h"
#include "gfx/loadimg.h"
#include "gfx/rstate.h"
#include "gfx/viewport.h"
#include "core/output.h"
#include "data/stream.h"
#include "data/timemgr.h"
#include "data/timer.h"
#include <string.h>


float gfxFrameTexelWidth;								// 0x0085AE4C
float gfxFrameTexelHeight;
bool gfxPipeline::Unknown0085AE84;

static int FramesToScreenShot;
float gfxPipeline::FadeLevel;
static char ScreenShotName[64];
float gfxPipeline::FadeSpeed;
float gfxPipeline::EndFadeLevel;
float gfxPipeline::StartFadeLevel;
float gfxPipeline::FadeValue;

// 0x005F2270
void gfxPipeline::StartFade(float from, float to, float seconds)
{
	StartFadeLevel = from;
	EndFadeLevel = to;
	FadeValue = 0.0f;
	FadeSpeed = seconds ? 1.0f / seconds : 1.0f;
}

// 0x005F22C0
void gfxPipeline::UpdateFade()
{
	FadeValue += datTimeManager::GetSeconds() * FadeSpeed;
	if (FadeValue >= 1.0f)
		FadeValue = 1.0f;
	FadeLevel = (EndFadeLevel - StartFadeLevel) * FadeValue + StartFadeLevel;
}

// 0x005F2310
void gfxPipeline::ForceSetViewport(gfxViewport *viewport)
{
	if (m_Viewport) {
		memcpy(&m_Viewport->Camera, &gfxRenderState::GetCamera(), sizeof(Matrix44));
		memcpy(&m_Viewport->World, &gfxRenderState::GetWorld(), sizeof(Matrix44));
	}
	m_Viewport = viewport;
	m_Viewport->Flags = ~0U;
	m_Viewport->DoFlush();
	gfxRenderState::SetCamera(m_Viewport->Camera);
	gfxRenderState::SetWorld(m_Viewport->World);
}

// 0x005F2390
void RequestScreenShot(const char *name)
{
	if (name) {
		if (FramesToScreenShot)
			Errorf("RequestScreenShot() called when previous request not yet complete");
		else {
			strncpy(ScreenShotName, name, sizeof(ScreenShotName) - 1);
			FramesToScreenShot = 3;
		}
	}
}

// 0x005F23D0
void gfxPipeline::SetViewport(gfxViewport *viewport)
{
	if (viewport != m_Viewport)
		ForceSetViewport(viewport);
	else if (viewport->Flags)
		viewport->DoFlush();
}

// 0x005F2400
void gfxUpdateScreenShot()
{
	if (FramesToScreenShot == 1) {
		int height = gfxPipeline::m_iHeight;
		int y = 0;
		gfxImage *image = gfxPipeline::CreateReadbackImage(height);
		Timer timer;
		Stream *stream = Stream::Create(ScreenShotName);
		if (stream) {
			Displayf("Saving screenshot to '%s'", ScreenShotName);
			gfxWriteBmpHeader(stream, gfxPipeline::m_iWidth, gfxPipeline::m_iHeight);
			while (y < gfxPipeline::m_iHeight) {
				gfxPipeline::Readback(image, 0, gfxPipeline::m_iHeight - y - height, 0, height);
				image->Flip();
				gfxWriteBmpPixels(stream, image);
				y += height;
			}
			stream->Close();
		}
		else
			Errorf("Cannot open screenshot file '%s'", ScreenShotName);
		image->Release();
		Displayf("%fms to save image", timer.GetMilliseconds());
	}
	if (FramesToScreenShot)
		FramesToScreenShot--;
}
