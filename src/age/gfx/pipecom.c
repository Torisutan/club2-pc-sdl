// The file name follows pipecom.obj in the Midtown Madness 2 linker map, which has these functions. For the names see pipeline.h.
#include "gfx/pipeline.h"
#include "gfx/image.h"
#include "gfx/loadimg.h"
#include "gfx/rstate.h"
#include "gfx/viewport.h"
#include "core/output.h"
#include "data/stream.h"
#include "data/timer.h"
#include <string.h>


bool gfxPipeline::Unknown0085AE84;

static int FramesToScreenShot;
static char ScreenShotName[64];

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
		gfxImage *image = gfxPipeline::CreateReadbackImage();
		Timer timer;
		Stream *stream = Stream::Create(ScreenShotName);
		if (stream) {
			Displayf("Saving screenshot to '%s'", ScreenShotName);
			gfxWriteBmpHeader(stream, gfxPipeline::m_iWidth, gfxPipeline::m_iHeight);
			gfxPipeline::Readback(image);
			image->Flip();
			gfxWriteBmpPixels(stream, image);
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
