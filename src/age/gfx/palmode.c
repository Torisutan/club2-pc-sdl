// The file name and the names are ours.
#include "gfx/palmode.h"
#include "gfx/pipeline.h"
#include "data/param.h"


static datParam PalParam(0, "pal", "Force PAL mode");

bool gfxPalMode;
int gfxPipeline::RefreshRate = 60;
float gfxSecondsPerRefresh = 1.0f / 60.0f;

// 0x005F56C0
void gfxInitRefreshRate()
{
	if (PalParam.Value)
		gfxPalMode = true;
	if (gfxPalMode) {
		gfxPipeline::RefreshRate = 50;
		gfxSecondsPerRefresh = 1.0f / 50.0f;
	} else {
		gfxPipeline::RefreshRate = 60;
		gfxSecondsPerRefresh = 1.0f / 60.0f;
	}
}
