// Execute, Update and Init follow OpenMC2, src/mcGame.cpp, Copyright (C) 2016 LRFLEW (GPL-3.0).
#include "mcgame/game.h"

#include "core/new.h"
#include "core/output.h"
#include "core/time.h"
#include "data/args.h"
#include "data/callback.h"
#include "data/hash.h"
#include "data/parser.h"
#include "data/regress.h"
#include "data/timemgr.h"
#include "data/timer.h"
#include "fx/ptx.h"
#include "gfx/color.h"
#include "gfx/draw.h"
#include "gfx/matlib.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/texmovie.h"
#include "gfx/update.h"
#include "mcai/ambienttraffic.h"
#include "mcai/manager.h"
#include "mcai/railnetwork.h"
#include "mcai/trainmanager.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcbanger/bangermgr.h"
#include "mcbanger/forcefield.h"
#include "mceffects/chunks.h"
#include "mceffects/mceffects.h"
#include "mceffects/swptx.h"
#include "mcfe/hub.h"
#include "mcfe/internet.h"
#include "mcgame/carmanager.h"
#include "mcgame/const.h"
#include "mcgame/gamestate.h"
#include "mcgame/layermgr.h"
#include "mcgame/mcresource.h"
#include "mcgame/memcard.h"
#include "mcgame/movieplayer.h"
#include "mcgame/netmgr.h"
#include "mcgame/pausemenu.h"
#include "mcgame/playermgr.h"
#include "mcgame/progressmanager.h"
#include "mcgame/racemgr.h"
#include "mcgame/racestate.h"
#include "mcgame/regress.h"
#include "mcgame/replaymgr.h"
#include "mchud/popupmgr.h"
#include "mclevel/level.h"
#include "mcped/pedmgr.h"
#include "mcraceed/carviewer.h"
#include "mcraceed/raceeditor.h"
#include "net/netio.h"
#include "ph/levelSimple.h"
#include "memory/allocator.h"
#include "ph/ragdollmgr.h"
#include "ph/simulator.h"
#include "snd_control/manager.h"
#include "swptx/birth.h"
#include "text/fonttex.h"
#include "text/stringtable.h"
#include "vehicle/wheelptx.h"


// Functions without code, which LINK merged into one.
void FUN_005c3560();
void FUN_005c3560(int, float);

mcGame *GAME;

bool TransitionActive;
bool TransitionStarting;
int mcGame::FrameCount;
int mcGame::TransitionStart;

bool DisclaimerShown = true;
bool OverFrame = true;                                   // cleared by -nooverframe
bool DrawNothing;                                        // set by -drawnothing
static const char *TextureMovieFolder = "texture_x";

// Each belongs to one other file: pausemenu.cpp, carmodel.c, handofgod.cpp, CameraMan.cpp and MovieDirector.cpp.
extern bool Unknown006629EC;
extern bool Unknown00662DB8;
extern bool Unknown00696858;
extern bool Unknown006C2618;

// 0x004017E0
void mcGame::Destroy()
{
	delete GAME;
	GAME = 0;
}

// 0x00401820
mcGame::~mcGame()
{
	vehWheelPtx::DestroyClass();
	mcCarManager::Destroy();
	DestroyResourceLoader();
	mcBangerManager::Destroy();
	mcForceFieldManager::Destroy();
	mcAudioMgr::Destroy();
	mcProgressManager::Destroy();
	mcNetManager::Destroy();
	mcMemCard::Destroy();
}

// 0x00401860
void mcGame::Init()
{
	gfxShareMaterials = false;
	LoadAllCityData();
	mcProgressManager::Create();
	mcMemCard::Create();
	if (datArgParser::Get("nooverframe"))
		OverFrame = false;
	if (datArgParser::Get("drawnothing"))
		DrawNothing = true;
	if (!datArgParser::Get("noaudio"))
		mcAudioMgr::Create(true);
	else
		mcAudioMgr::Create(false);
	datCallback callback(sndManager::UpdateInstance);
	gfxFrameCallbacks.Add(callback);
	mcNetManager::Create();
	swPtxBirthRule::GetTable().Init(211);
	mcCarManager::Create(19);
	vehWheelPtx::ConstructClass(0);
	PausePending = false;
	CreateResourceLoader();
	mcBangerManager::Create();
	mcForceFieldManager::Create();
	mcRaceStateDerived::Create();
	FUN_0040e270();
	txtFontTex::MissingMode = 0;
	txtStringTable::MissingMode = txtStringTable::MISSING_SILENT;
	DefaultFontName = "popup";
	phRagdollMgr::Create();
	gfxSetTextureMovieFolder(TextureMovieFolder);
}

// 0x00401960
void mcGame::BeginFrame()
{
	if (NETMGR->IsActive())
		NETMGR->Update();
	RACESTATE->Update();
	REPLAYMGR->BeginFrame();
	if (PausePending) {
		GAMESTATE->Post(mcGameStateBase::REQUEST_PAUSE_SIMULATION);
		PausePending = false;
	}
}

// 0x004019B0
void mcGame::EndFrame()
{
	REPLAYMGR->EndFrame();
}

// 0x004019C0
void mcGame::Draw()
{
	if (TransitionStarting)
		TransitionStart = FrameCount;

	loadTransition *transition = Transition;
	if (transition->Restart) {
		transition->Restart = false;
		TransitionActive = true;
		TransitionStart = FrameCount;
	}

	float time = (FrameCount - TransitionStart) * (1.0f / 30.0f);
	if (time < transition->FadeTime1 && TransitionActive)
		FUN_005c3560(0, (transition->Alpha2 - transition->Alpha1) * (time / transition->FadeTime1) + transition->Alpha1);

	if (PLAYERMGR)
		PLAYERMGR->Draw();

	if (TransitionActive) {
		if (time < transition->FadeTime2) {
			gfxRenderState::SetZTestEnable(false);
			gfxRenderState::SetZWriteEnable(false);
			gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
			gfxRenderState::SetTexture(0);

			Vector4 color;
			color = transition->FilterColor;
			if (time > transition->FadeTime1) {
				color.w *= 1.0f - (time - transition->FadeTime1) / (transition->FadeTime2 - transition->FadeTime1);
				FUN_005c3560(0, 1.0f);
				if (GAMESTATE->SimulationPaused) {
					GAMESTATE->Post(mcGameStateBase::REQUEST_RESUME_SIMULATION);
					float delay = AUDIOMGR->RaceIntro();
					if (delay > RACESTATE->BeforeCountdownLength) {
						RACESTATE->BeforeCountdownLength = delay;
						RACESTATE->Time = -(RACESTATE->CountdownLength + RACESTATE->BeforeCountdownLength);
					}
				}
			} else if (!GAMESTATE->SimulationPaused) {
				GAMESTATE->Post(mcGameStateBase::REQUEST_PAUSE_SIMULATION);
			}

			gfxViewport *viewport = gfxPipeline::m_Viewport;
			gfxPipeline::SetViewport(gfxPipeline::VP);
			gfxDrawRect(0, 0, gfxPipeline::m_iWidth, gfxPipeline::m_iHeight, 0, 0, 0, 0, PackColor(color.x, color.y, color.z, color.w), 0, 0, 0);
			gfxPipeline::SetViewport(viewport);
		} else if (time > transition->FadeTime2) {
			TransitionActive = false;
		}
	}

	if (!datArgParser::Get("noreplaytext") && GAMESTATE->State == mcGameStateBase::STATE_REPLAY && !REPLAYMGR->Ended && !mcReplay::PausedByMenu)
		REPLAYMGR->DrawHelp();
	if (RACEMGR)
		RACEMGR->Draw();
	if (POPUPMGR) {
		gfxViewport *viewport = gfxPipeline::m_Viewport;
		gfxPipeline::SetViewport(gfxPipeline::VP);
		POPUPMGR->Draw(false);
		gfxPipeline::SetViewport(viewport);
	}
	RAILNETWORK->Draw();
	RAILNETWORK->Obstacles->Draw();
	TRAINMGR->Draw();
	OPPONENTMGR->Draw();
	if (!GAMESTATE->SimulationPaused)
		PHLEVEL->VirtualC4();
	if (RACESTATE->Saving && RACESTATE->State == mcRaceState::STATE_SAVE_TO_MEM_CARD)
		RACEMGR->Race->FUN_004869f0();

	if (TransitionStarting)
		TransitionStarting = false;
	FrameCount++;
}

// 0x00401CB0
void mcGame::Update()
{
	if (LayerHeapSanity > 2) {
		Printf("mcGame:Update - pre-update heap sanity check...");
		HeapSanityCheck();
		Displayf("done");
	}

	if (!GAMESTATE->SimulationPaused)
		datTimeManager::Update();
	if (!GAMESTATE->SimulationPaused)
		gfxTextureMovie::UpdateAll(datTimeManager::GetSeconds());
	else
		gfxTextureMovie::UpdateAll(0.0f);

	if (!GAMESTATE->SimulationPaused && RACEMGR && (!NETMGR->IsActive() || NETMGR->GetPhase() == mcNetManager::PHASE_READY)) {
		PHSIM->Update();
		mcBangerManager::Get()->Update();
		mcForceFieldManager::Get()->Update();
		PLAYERMGR->Update();
		CHUNKMGR->Update();
		UpdateExplosions();
		RACEMGR->Update();
		RAILNETWORK->Update();
		TRAFFIC->Update();
		TRAINMGR->Update();
		if (PEDMGR)
			PEDMGR->Update();
		OPPONENTMGR->Update();
		aiCopMgr::Update();
		LEVEL->Update();
		fxParticlesMgr::GetInstance()->Update();
		SWPTX->Update();
		if (!DrawNothing)
			UpdateSparks();
	} else {
		PLAYERMGR->Update();
		if (RACEMGR)
			RACEMGR->Update();
	}

	if (POPUPMGR)
		POPUPMGR->Update();
	mcFeInternet::Update();

	if (LayerHeapSanity > 3) {
		Printf("mcGame:Update - post-update heap sanity check...");
		HeapSanityCheck();
		Displayf("done");
	}
}

// 0x00401E50
void mcGame::Reset(bool replay)
{
	Unknown0069C7D4 = false;
	if (GAMESTATE->SimulationPaused)
		GAMESTATE->Post(mcGameStateBase::REQUEST_RESUME_SIMULATION);
	if (GAMESTATE->PausedLocally)
		GAMESTATE->Post(mcGameStateBase::REQUEST_RESUME);
	datTimeManager::Reset();
	AUDIOMGR->Reset(replay);
	if (PLAYERMGR)
		PLAYERMGR->Reset();
	if (RACEMGR)
		RACEMGR->Reset();
	if (PAUSEMENU)
		PAUSEMENU->Reset();
	if (PHSIM)
		PHSIM->Reset();
	phLevelSimple *level = static_cast<phLevelSimple *>(PHLEVEL);
	if (level)
		level->Reset();
	if (LEVEL)
		LEVEL->Reset();
	if (TRAINMGR)
		TRAINMGR->Reset();
	if (PEDMGR)
		PEDMGR->Reset();
	if (TRAFFIC)
		TRAFFIC->Reset();
	if (OPPONENTMGR)
		OPPONENTMGR->Reset();
	Unknown00662DB8 = Unknown006629EC = !replay;
	aiCopMgr::Reset();
	if (RAILNETWORK)
		RAILNETWORK->Reset();
	if (mcBangerManager::Get())
		mcBangerManager::Get()->Reset();
	ResetSparks();
	ResetExplosions();
	CHUNKMGR->Reset();
	mcForceFieldManager::Get()->Reset();
	if (level) {
		level->Reset();
		level->SortRooms();
	}
	Unknown00696858 = NETMGR->IsActive();
	Unknown006C2618 = false;
}

// 0x00401FC0
void mcGame::Start()
{
	if (RACEMGR)
		RACEMGR->Start();
}

// 0x00401FD0
loadTransition::loadTransition()
{
	Restart = false;
	FilterColor.Set(0.0f, 0.25f, 0.5f, 0.25f);
	FadeTime1 = 0.6f;
	FadeTime2 = 1.3f;
	Alpha1 = 0.0f;
	Alpha2 = 1.0f;
	SetName("default");
	Load();
}

// 0x00402030
const char *loadTransition::GetClassName()
{
	return "loadTransition";
}

// 0x00402070
void loadTransition::FileIO(datParser &parser)
{
	parser.AddValue("m_filterColor", &FilterColor);
	parser.AddValue("m_fadeTime1", &FadeTime1);
	parser.AddValue("m_fadeTime2", &FadeTime2);
	parser.AddValue("m_alpha1", &Alpha1);
	parser.AddValue("m_alpha2", &Alpha2);
}

// 0x004020F0
mcGame::mcGame()
{
	Transition = 0;
}

// 0x00402120
void mcGame::Execute()
{
	Displayf("mcGame:Execute - kDebugLevel %d", 0);

	Timer timer;
	bool quit = false;
	do {
		GAMESTATE->Update();
		timer.Reset();
		MEMCARD->Update();

		switch (GAMESTATE->State) {
		case mcGameStateBase::STATE_BOOT:
			Displayf("Welcome to the boot state.");
			GAMESTATE->Post(mcGameStateBase::REQUEST_FRONTEND);
			break;

		case mcGameStateBase::STATE_GAME:
		case mcGameStateBase::STATE_REPLAY:
			gfxBeginUpdate();
			BeginFrame();
			Update();
			gfxEndUpdate();
			if (gfxPipeline::Flags & gfxPipeline::FLAG_INACTIVE) {
				Timer::Sleep(30);
				if (gfxPipeline::Flags & gfxPipeline::FLAG_INACTIVE)
					StopSparks();
				AUDIOMGR->MinimizeWindow();
				sndManager::UpdateInstance();
				EndFrame();
				if (GAMESTATE->StepReplay) {
					BeginFrame();
					Update();
					EndFrame();
				}
			} else {
				gfxBeginDraw(false);
				Draw();
				EndFrame();
				if (GAMESTATE->StepReplay) {
					BeginFrame();
					Update();
					EndFrame();
				}
				gfxEndDraw();
			}
			break;

		case mcGameStateBase::STATE_MOVIE:
			mcMoviePlayer::Get()->Update();
			if (mcMoviePlayer::Get() && !mcMoviePlayer::Get()->IsFinished()) {
				gfxPipeline::Manage();
				gfxPipeline::BeginFrame();
				gfxPipeline::Clear(3, 0xFF000000, 1.0f, 0);
				if (mcMoviePlayer::Get())
					mcMoviePlayer::Get()->Draw();
				gfxPipeline::EndFrame();
			} else {
				GAMESTATE->Post(mcGameStateBase::REQUEST_END_MOVIE);
			}
			break;

		case mcGameStateBase::STATE_FRONTEND: {
			mcLayerFrontEnd *layer = (mcLayerFrontEnd *)mcLayerMgr::Get()->GetLayer(mcLayerMgr::LAYER_FRONTEND);
			if (DisclaimerShown) {
				unsigned int start = LegalScreenTime;
				unsigned int elapsed = coreGetTime() - start;
				if (elapsed < 5000)
					Timer::Sleep(5000 - elapsed);
				DisclaimerShown = false;
			}
			if (layer) {
				mcFEHub *hub = layer->GetHub();
				gfxBeginUpdate();
				datTimeManager::Update();
				if (netIO::IsOpen())
					NETMGR->Update();
				hub->Update();
				layer->FUN_005c3560();
				gfxEndUpdate();
				if (gfxPipeline::Flags & gfxPipeline::FLAG_INACTIVE) {
					Timer::Sleep(30);
					AUDIOMGR->MinimizeWindow();
					sndManager::UpdateInstance();
				} else {
					gfxBeginDraw(false);
					hub->Draw();
					gfxEndDraw();
				}
			}
			break;
		}

		case mcGameStateBase::STATE_RACE_EDITOR:
			gfxBeginUpdate();
			datTimeManager::Update();
			mcRaceEditor::Get()->Update();
			gfxEndUpdate();
			if (gfxPipeline::Flags & gfxPipeline::FLAG_INACTIVE) {
				Timer::Sleep(30);
				AUDIOMGR->MinimizeWindow();
				sndManager::UpdateInstance();
			} else {
				gfxBeginDraw(false);
				gfxPipeline::SetViewport(gfxPipeline::VP);
				gfxPipeline::Clear(3, gfxPipeline::ClearColor, 1.0f, 0);
				mcRaceEditor::Get()->Draw();
				gfxEndDraw();
			}
			break;

		case mcGameStateBase::STATE_CAR_VIEWER:
			datTimeManager::Update();
			gfxBeginFrame(true);
			mcCarViewer::Get()->Update();
			mcCarViewer::Get()->Draw();
			gfxEndFrame();
			Timer::Sleep(10);
			break;

		case mcGameStateBase::STATE_QUIT:
			quit = true;
			gfxBeginFrame(true);
			gfxEndFrame();
			FUN_005c3560();
			gfxBeginFrame(false);
			gfxEndFrame();
			break;

		default:
			Quitf("Invalid State");
			break;
		}

		// A replay may not run faster than it was recorded.
		if (GAMESTATE->State == mcGameStateBase::STATE_REPLAY) {
			while (timer.Time() < 0.33f && datTimeManager::GetTimeLeft(timer) > 0.25f)
				Timer::Sleep(1);
		}

		if (datRegress::IsActive())
			RegressEndFrame();
	} while (!quit && !gfxWantsToQuit());
}

// 0x00402560
mcGame *mcGame::Create()
{
#line 194
	GAME = NEW mcGame;
	return GAME;
}
