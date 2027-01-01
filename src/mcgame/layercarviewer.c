#include "mcgame/layercarviewer.h"

#include "data/args.h"
#include "mcraceed/carviewer.h"


// 0x00409C80
mcLayerCarViewer::mcLayerCarViewer()
{
}

// 0x00409CA0
const char *mcLayerCarViewer::GetName()
{
	return "carviewer";
}

// 0x00409CB0
mcLayerCarViewer::~mcLayerCarViewer()
{
}

// 0x00409CC0
void mcLayerCarViewer::Load()
{
	mcCarViewer::Create();
	mcCarViewer::Get()->Init();
	datArgParser::Get("nowidgets");
	Loaded = true;
}

// 0x00409CF0
void mcLayerCarViewer::Unload()
{
	mcCarViewer::Destroy();
	mcLayer::Unload();
}
