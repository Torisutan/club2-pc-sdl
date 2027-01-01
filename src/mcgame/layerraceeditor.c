#include "mcgame/layerraceeditor.h"

#include "snd_control/bank.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcgame/mcdata.h"
#include "mcraceed/raceeditor.h"
#include "text/stringtable.h"


// 0x00409D20
mcLayerRaceEditor::mcLayerRaceEditor()
{
}

// 0x00409D40
const char *mcLayerRaceEditor::GetName()
{
	return "race editor";
}

// 0x00409D50
mcLayerRaceEditor::~mcLayerRaceEditor()
{
}

// 0x00409D60
void mcLayerRaceEditor::Load()
{
	DisplayLoadingScreen(TEXT_NONE, false);
	DefaultFontName = "popup";
	STRINGTABLE.Load("mcstrings", LanguageID, 4, false);
	AUDIOMGR->StartRaceEditor();
	BANKMGR->Load("ui", 0, 0, 0);
	mcRaceEditor::Create()->Init();
	Loaded = true;
}

// 0x00409DD0
void mcLayerRaceEditor::Unload()
{
	DisplayUnloadingScreen();
	mcRaceEditor::Destroy();
	BANKMGR->Unload("ui");
	STRINGTABLE.Kill();
	mcLayer::Unload();
}
