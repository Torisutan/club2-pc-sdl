// The file name is in the exe. For the names see simple.h and update.h; those of the static variables are ours.
#include "gfx/simple.h"
#include "gfx/font.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/update.h"
#include "core/new.h"
#include "core/output.h"
#include "core/remote.h"
#include "data/args.h"
#include "data/asset.h"
#include "data/timer.h"
#include "memory/allocator.h"
#include <stdio.h>
#include <string.h>


enum { NoHeapCheck, CheckHeapOnce, CheckHeapAlways };

static bool ReturnTrue() { return true; }

static int ShowFrameTime;
static int ShowFrameStats;								// not used
static float DrawTime;									// all times in milliseconds
static float EndDrawTime;
static bool Initialized;								// not used
static float BeginDrawTime;
static float FrameTime;
static float UpdateTime;
static bool ShowFrameTimeBars;							// not used
static unsigned long long FrameStart;
static unsigned long long UpdateStart;
static unsigned long long DrawStart;
unsigned int gfxPipeline::ClearColor = 0xFF0A0A1E;
static int HeapCheck = CheckHeapOnce;
bool (*gfxQuitCallback)() = ReturnTrue;

// 0x005ED000
void gfxBeginUpdate()
{
	if (HeapCheck)
		HeapSanityCheck();
	gfxPipeline::Manage();
	UpdateStart = Timer::Ticks();
}

// 0x005ED030
void gfxEndUpdate()
{
	UpdateTime = Timer::ToMilliseconds(Timer::Ticks() - UpdateStart);
	if (HeapCheck) {
		HeapSanityCheck();
		if (HeapCheck == CheckHeapOnce)
			HeapCheck = NoHeapCheck;
	}
}

// 0x005ED080
void gfxBeginDraw(bool clear)
{
	Timer timer;
	gfxPipeline::BeginFrame();
	if (clear)
		gfxPipeline::Clear(gfxPipeline::CLEAR_ALL, gfxPipeline::ClearColor, 1.0f, 0);
	BeginDrawTime = timer.GetMilliseconds();
	DrawStart = Timer::Ticks();
}

// 0x005ED0F0
void gfxEndDraw()
{
	DrawTime = Timer::ToMilliseconds(Timer::Ticks() - DrawStart);
	gfxRenderState::SetBlendSet((gfxBlendSet)0, 0x80);
	if (ShowFrameTime) {
		char line[64];
		sprintf(line, "CPU UP=%5.2f DRAW=%5.2f[%5.2f/%5.2f] FPS=%.0f", HalfAwayFromZero(UpdateTime), HalfAwayFromZero(DrawTime),
			HalfAwayFromZero(BeginDrawTime), HalfAwayFromZero(EndDrawTime), HalfAwayFromZero(FrameTime ? 1010.0f / FrameTime : 0.0f));
		gfxDrawFont(gfxPipeline::m_iWidth - (strlen(line) * 8 + 40), 24, line, 0xFFFFFFFF);
	}
	Timer timer;
	gfxPipeline::EndFrame();
	EndDrawTime = timer.GetMilliseconds();
	FrameTime = Timer::ToMilliseconds(Timer::Ticks() - FrameStart);
	FrameStart = Timer::Ticks();
}

// 0x005ED250
bool gfxWantsToQuit()
{
	if (gfxPipeline::Flags & gfxPipeline::FLAG_QUIT) {
		gfxPipeline::Flags &= ~gfxPipeline::FLAG_QUIT;
		return gfxQuitCallback();
	}
	return false;
}

// 0x005ED270
void ageInit(const char *path, bool flat, bool addExtension)
{
	if (datArgParser::Get("flat"))
		flat = true;
	else if (datArgParser::Get("hier"))
		flat = false;

	if (datArgParser::Get("frametime"))
		ShowFrameTime = 1;
	else if (datArgParser::Get("miniframetime"))
		ShowFrameTime = 2;
	if (datArgParser::Get("barframetime"))
		ShowFrameTimeBars = true;

	if (datArgParser::Get("addext"))
		addExtension = true;
	else if (datArgParser::Get("noaddext"))
		addExtension = false;

	ShowFrameStats = datArgParser::Get("framestats") ? 1 : 0;
	if (datArgParser::Get("nowarnings"))
		datOutput::SetOutputMask(10);

	if (!ASSETP) {
		Initialized = true;
		// Each sets ASSETP.
		if (addExtension)
			NEW datExtensionAssetManager;
		else if (flat)
			NEW datFlatAssetManager;
		else
			NEW datFolderAssetManager;
	}

	const char *newPath;
	datAssetManager::SetPath(datArgParser::Get("path", 0, &newPath) ? newPath : path);

	if (datArgParser::Get("checkmemslow"))
		Warningf("ageInit: Checking enabled on EVERY allocation, slow!");
	else if (datArgParser::Get("checkmemfast")) {
		HeapCheck = CheckHeapAlways;
		Warningf("ageInit: Checking enabled at start and end of every frame!");
	}
	else
		datArgParser::Get("checkleaks");

	if (datArgParser::Get("rfs")) {
		const char *host = "server";
		int port = 9000;
		datArgParser::Get("rfs", 0, &host);
		datArgParser::Get("rfs", 1, port);
		coreRemoteInstall(host, port);
	}
}

// 0x005ED4D0
void gfxBeginFrame(bool clear)
{
	gfxBeginDraw(clear);
	gfxBeginUpdate();
}

// 0x005ED4F0
void gfxEndFrame()
{
	gfxEndUpdate();
	gfxEndDraw();
}
