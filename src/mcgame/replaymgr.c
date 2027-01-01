#include "mcgame/replaymgr.h"

#include "core/new.h"
#include "core/output.h"
#include "data/replay.h"
#include "gfx/pipeline.h"
#include "mcgame/pausemenu.h"
#include "mcgame/playermgr.h"
#include "mcgame/racemgr.h"
#include "mcgame/racestate.h"
#include "text/fonttex.h"
#include "text/format.h"
#include "text/stringdata.h"
#include "text/stringtable.h"


mcReplayMgr *REPLAYMGR;

// 0x00405250
mcReplayMgr::~mcReplayMgr()
{
	datReplay::Reset();
	txtFreeFontTex(Font);
}

// 0x00405280
void mcReplayMgr::Destroy()
{
	delete REPLAYMGR;
	REPLAYMGR = 0;
}

// 0x004052A0
void mcReplayMgr::StopPlayback()
{
	Ended = true;
	PAUSEMENU->Open("EndReplay");
	GAMESTATE->Post(mcGameStateBase::REQUEST_END_RACE);
	mcReplay::SingleStep = 0;
	mcReplay::PausedByMenu = 0;
	for (int i = 0; i < PLAYERMGR->GetNumPlayers(); i++)
		if (PLAYERMGR->IsValid(i))
			PLAYERMGR->GetPlayer(i)->GetCar()->Feedback->Enable(FeedbackWasEnabled[i]);
}

// 0x00405330
void mcReplayMgr::BeginFrame()
{
	if (!GAMESTATE->SimulationPaused && RACEMGR && !Replay.BeginFrame())
		StopPlayback();
	if (RACESTATE->State < 7 && !PAUSEMENU->IsOpen())
		Replay.UpdateInput();
}

// 0x00405390
void mcReplayMgr::EndFrame()
{
	if (!GAMESTATE->SimulationPaused && RACEMGR && !Replay.EndFrame())
		StopPlayback();
	if (ClosePending) {
		ClosePending = false;
		Replay.Close();
	}
}

// 0x004053E0
void mcReplayMgr::StartPlayback()
{
	Ended = false;
	Replay.StartPlayback();
	for (int i = 0; i < PLAYERMGR->GetNumPlayers(); i++) {
		if (PLAYERMGR->IsValid(i)) {
			mcCar *car = PLAYERMGR->GetPlayer(i)->GetCar();
			FeedbackWasEnabled[i] = car->Feedback->IsEnabled();
			car->Feedback->Enable(false);
		}
	}
}

// 0x00405450
void mcReplayMgr::StartRecord()
{
	ClosePending = false;
	Replay.StartRecord();
}

// 0x00405460
void mcReplayMgr::Reset()
{
	Replay.Reset();
	ClosePending = true;
}

// 0x00405480
void mcReplayMgr::DrawHelp()
{
	if (!Replay.ShowHelp || RACESTATE->State < mcRaceState::STATE_RACING)
		return;

	txtFormat format;
	format.Top = 0;
	format.Bottom = gfxPipeline::m_iHeight;
	format.Left = 0;
	format.Right = gfxPipeline::m_iWidth - 40;
	format.Flags = txtFormat::LEFT;
	format.Color = 0xFFBFE6F5;

	char name[80];
	txtStringData *string;
	int y = gfxPipeline::m_iHeight - 106;
	format.SetPosition(0, 0);
	formatf(name, sizeof(name), "REPLAY_Triangle");
	string = STRINGTABLE.Get(name);
	Font->Draw(20, y, string->Text, 1.0f, 1.0f, &format, false, 0);

	format.SetPosition(0, 0);
	formatf(name, sizeof(name), "REPLAY_Circle");
	string = STRINGTABLE.Get(name);
	Font->Draw(20, y + 46, string->Text, 1.0f, 1.0f, &format, false, 0);

	y = gfxPipeline::m_iHeight - 83;
	format.SetPosition(0, 0);
	formatf(name, sizeof(name), "REPLAY_X");
	string = STRINGTABLE.Get(name);
	Font->Draw(20, y, string->Text, 1.0f, 1.0f, &format, false, 0);

	format.SetPosition(0, 0);
	formatf(name, sizeof(name), "REPLAY_RemoveText");
	string = STRINGTABLE.Get(name);
	Font->Draw(20, y + 46, string->Text, 1.0f, 1.0f, &format, false, 0);
}

// 0x00405660
mcReplayMgr::mcReplayMgr()
{
	for (int i = 0; i < mcRaceConfig::MaxPlayers; i++)
		FeedbackWasEnabled[i] = true;
	Font = txtGetFontTex("popup", false);
}

// 0x004056C0
mcReplayMgr *mcReplayMgr::Create()
{
#line 58
	REPLAYMGR = NEW mcReplayMgr;
	return REPLAYMGR;
}
