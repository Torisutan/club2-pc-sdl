#include "core/file.h"
#include "core/new.h"
#include "core/output.h"
#include "data/args.h"
#include "data/asset.h"
#include "data/memory.h"
#include "data/param.h"
#include "data/shiplist.h"
#include "data/stream.h"
#include "data/timer.h"
#include "gfx/draw.h"
#include "gfx/image.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "gfx/update.h"
#include "input/forcefeedback.h"
#include "mcgame/game.h"
#include "mcgame/gamestate.h"
#include "mcgame/layermgr.h"
#include "mcgame/loadscreen.h"
#include "mcgame/pcoptions.h"
#include "memory/allocator.h"
#include "ph/config.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <windows.h>
#undef GetClassName	// it would rename the virtual functions of the classes that follow


int ExceptMain();
extern bool HashAutoRecompute;
extern HWND hwndMain;
bool Unknown006CE211;                                    // next to the one of phConfig; nothing reads it
int FUN_004af3a0();                                      // always 0; probably the language of a console
void FUN_005c3560();                                     // empty

static bool LoadingIconStopping;
bool LoadingIconActive;
bool KeepLoadingIcon;
static int LoadingIconAlpha = 255;
static float LoadingIconPhase;
static Timer LoadingIconTimer;
static gfxTexture *LogoTexture;
static gfxTexture *NowLoadingTexture;

static coreFileMethods *DefaultFileMethods;
static coreFileMethods LoadingFileMethods;

// 0x00401010
int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous, char *commandLine, int show)
{
	// printf rounds ties away from zero, as the C library of the original.
	*__local_stdio_printf_options() &= ~_CRT_INTERNAL_PRINTF_STANDARD_ROUNDING;

	static char memory[100000 + 16];
	static void *alignedMemory = (void *)((int)(memory + 15) & ~15);

	// For what is allocated before the heap of the game exists.
	memMemoryAllocator allocator;
	allocator.Init(alignedMemory, 100000, true, false);
	memMemoryAllocator::SetCurrent(&allocator);

	ArchInit(__argc, __argv);
	datArgParser::Init(__argc, __argv);
	int result = ExceptMain();
	datArgParser::Kill();
	return result;
}

// Keeps the loading icon moving while files are read.
// 0x004010B0
static int ReadAndDrawIcon(int handle, void *data, int size)
{
	static float drawTime = 0.0f;
	static Timer timer;
	if (LoadingIconActive && !KeepLoadingIcon && timer.Time() - drawTime > 0.1f) {
		drawTime = 0.0f;
		timer.Reset();
		DrawLoadingIcon();
	}
	return DefaultFileMethods->Read(handle, data, size);
}

// 0x00401140
static void LogOneFile(const char *dir, const char *name, const char *extension)
{
	Stream *stream = ASSETP->Open(dir, name, extension, false, true);
	if (stream)
		stream->Close();
	else
		Warningf("LogOneFile(%s/%s.%s) failed!", dir, name, extension);
}

// 0x00401170
static void LogOtherFiles()
{
	LogOneFile("psx2icon", "iconview", "psi");
}

// 0x00401190
int Main()
{
	mcConfig::SetArgs("mc.exe -path=. -archive=assets_p.dat");
	iconId = 101;
	gfxPipeline::SetTitle("Midnight Club II");
	gfxInstallBinkLoader();
	FillAllocations = true;
	HashAutoRecompute = false;
	mcConfig::InitArgs();
	gfxPipeline::SafeBeginGfx();
	if (FUN_004af3a0() != -1)
		LanguageID = FUN_004af3a0();
	phConfig::EnableRefCounting();
	Unknown006CE211 = true;

	const char *path = ".";
	datArgParser::Get("path", 0, &path);
	NEW datFolderAssetManager;
	datAssetManager::SetPath(path);

	PCOptions.Load();
	gfxPipeline::SetRes(PCOptions.GetScreenWidth(), PCOptions.GetScreenHeight(), PCOptions.GetScreenDepth(), 32, false);
	mcConfig::InitHeap(path, 48, false, false, false);

	DefaultFileMethods = CurrentFileMethods;
	LoadingFileMethods = *DefaultFileMethods;
	LoadingFileMethods.Read = ReadAndDrawIcon;
	CurrentFileMethods = &LoadingFileMethods;

	mcConfig::InitRace();
	bool runForever = datArgParser::Get("runforever");
	if (datArgParser::Get("shiplist") && !datArgParser::Get("archive"))
		datShiplist::Init("mc2_xbox.shiplist", NEW char[0x30000], 0x30000);
	LogOtherFiles();
	FUN_005c3560();

	do {
		mcConfig::Begin("assets_p.dat");
		FORCEFEEDBACK = NEW ioForceFeedback(hwndMain);
		FUN_005c3560();

		mcGame *game = mcGame::Create();
		game->Init();
		mcLayerMgr::Create();
		mcGameState::Create();

		if (datArgParser::Get("nofe")) {
			GAMESTATE->Post(mcGameStateBase::REQUEST_RESTART);
		} else if (datArgParser::Get("carview")) {
			GAMESTATE->Post(mcGameStateBase::REQUEST_CAR_VIEWER);
		} else if (datArgParser::Get("raceed")) {
			GAMESTATE->Post(mcGameStateBase::REQUEST_RACE_EDITOR);
		} else if (datArgParser::Get("movie")) {
			const char *movie = "angel.imf";
			datArgParser::Get("movie", 0, &movie);
			NextRace.SetMovieName(movie);
			GAMESTATE->Post(mcGameStateBase::REQUEST_MOVIE);
		} else if (!datArgParser::Get("skipintro") && !FromConfigurator) {
			NextRace.SetMovieName("rockstar.pss");
			GAMESTATE->Post(mcGameStateBase::REQUEST_MOVIE);
		} else {
			GAMESTATE->Post(mcGameStateBase::REQUEST_FRONTEND);
		}

		game->Execute();

		mcGameStateBase::Destroy();
		mcLayerMgr::Destroy();
		mcGame::Destroy();
		mcConfig::End();
		if (runForever)
			Displayf("\n\n-----------------------------------------------------------------------\n\n");
	} while (runForever);

	mcConfig::ShutdownHeap();
	gfxWantsToQuit();
	return 0;
}

// 0x004014C0
void LoadLoadingIcons()
{
	LogoTexture = gfxGetTexture("ui_mc2load_logo", true, false);
	NowLoadingTexture = gfxGetTexture("ui_mc2load_nowloading", true, false);
}

// 0x004014F0
void FreeLoadingIcons()
{
	gfxReleaseTexture(LogoTexture);
	LogoTexture = 0;
	gfxReleaseTexture(NowLoadingTexture);
	NowLoadingTexture = 0;
}

// Two textures jump by turns in a black bar at the bottom of the screen.
// 0x00401520
void DrawLoadingIcon()
{
	LoadingIconPhase += LoadingIconTimer.Time();
	LoadingIconTimer.Reset();
	float wave = (float)sin(LoadingIconPhase);
	float height = fabsf(wave * 0.5f);

	if (LoadingIconStopping)
		LoadingIconAlpha -= 8;
	if (LoadingIconAlpha <= 0) {
		LoadingIconActive = false;
		LoadingIconAlpha = 0;
		return;
	}

	gfxPipeline::BeginFrame();
	gfxRenderState::SetZTestEnable(false);
	int top = gfxPipeline::m_iHeight - 80;
	gfxPipeline::ClearRect(0, top, gfxPipeline::m_iWidth, gfxPipeline::m_iHeight - top, 0xFF000000, 0);

	gfxTexture *texture = wave > 0.0f ? NowLoadingTexture : LogoTexture;
	int y = top + 21;
	int offset = (int)(height * 40.0f);
	if (texture) {
		gfxRenderState::SetTexture(texture);
		gfxDrawRect(gfxPipeline::m_iWidth / 2 - texture->Width, y - offset, gfxPipeline::m_iWidth / 2 + texture->Width, y + offset,
			0, texture->Height, texture->Width, 0, LoadingIconAlpha << 24 | 0xFFFFFF, 0, 0, 0);
	}
	gfxPipeline::EndFrame();
}

// 0x00401660
void StartLoadingIcon()
{
	gfxCallFrameCallbacks = false;
	LoadingIconStopping = false;
	LoadingIconActive = true;
	LoadingIconAlpha = 255;
	LoadingIconPhase = 0.0f;
	LoadingIconTimer.Reset();
}

// 0x004016A0
void StopLoadingIcon(bool clear)
{
	gfxCallFrameCallbacks = true;
	LoadingIconStopping = true;
	LoadingIconActive = false;
	if (clear) {
		int top = gfxPipeline::m_iHeight - 80;
		gfxPipeline::ClearRect(0, top, gfxPipeline::m_iWidth, gfxPipeline::m_iHeight - top, 0xFF000000, 0);
	}
}
