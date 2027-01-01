#include "mcgame/layer.h"

#include "core/output.h"
#include "data/args.h"
#include "data/asset.h"
#include "data/random.h"
#include "data/stream.h"
#include "data/timemgr.h"
#include "gfx/bitmap.h"
#include "gfx/color.h"
#include "gfx/image.h"
#include "gfx/pipeline.h"
#include "gfx/update.h"
#include "mcgame/layermgr.h"
#include "mcgame/mcdata.h"
#include "memory/allocator.h"
#include "text/fonttex.h"
#include "text/format.h"
#include "text/stringdata.h"
#include "text/stringtable.h"

#include <string.h>


// A function without code, which LINK merged with others like it.
void FUN_005c3560();

// 0x00408FE0
mcLayer::~mcLayer()
{
}

// 0x00408FF0
bool mcLayer::IsLoaded()
{
	return Loaded;
}

// 0x00409000
void mcLayer::Load()
{
	if (LayerHeapSanity > 0) {
		Displayf("mcLayer:Load - heap sanity check");
		HeapSanityCheck();
		Displayf(" - done");
	}
	Loaded = true;
}

// 0x00409030
void mcLayer::PreLoad()
{
	HeapTop = memMemoryAllocator::GetCurrent()->GetTop();
	memMemStats stats;
	memMemoryAllocator::GetCurrent()->GetStats(&stats, false);
	FreeMemory = memMemoryAllocator::GetCurrent()->GetAvailable() + stats.FreeBytes;
	if (datArgParser::Get("lockheap")) {
		Displayf("Setting the heap water mark to 0x%08x", HeapTop);
		OldLowWater = memMemoryAllocator::GetCurrent()->GetLowWater();
		memMemoryAllocator::GetCurrent()->SetLowWater(HeapTop);
	}
}

// 0x004090B0
void mcLayer::PostUnLoad()
{
	char *top = memMemoryAllocator::GetCurrent()->GetTop();
	bool leaks = false;
	if (!datArgParser::Get("noleakcheck")) {
		if (top != HeapTop) {
			Errorf("mcLayer::PostUnLoad() - Top of Heap does not match prior to layer\n                               loading. 0x%08x vs. 0x%08x", HeapTop, top);
			memMemoryAllocator::GetCurrent()->ReportLeaks(HeapTop);
			leaks = true;
		} else {
			memMemStats stats;
			memMemoryAllocator::GetCurrent()->GetStats(&stats, false);
			int freeMemory = memMemoryAllocator::GetCurrent()->GetAvailable() + stats.FreeBytes;
			if (freeMemory < FreeMemory) {
				Errorf("mcLayer::PostUnLoad() - free memory does not match free memory prior\nto layer loading (%d v %d bytes -- %0.2fK difference)\n"
					"This may be due to the network heap initializingTry running with -lockheap if no leaks are listed",
					FreeMemory, freeMemory, (FreeMemory - freeMemory) / 1024.0f);
				leaks = true;
			}
		}
	}
	if (datArgParser::Get("lockheap")) {
		memMemoryAllocator::GetCurrent()->ReportLeaks(HeapTop);
		memMemoryAllocator::GetCurrent()->SetLowWater(OldLowWater);
	}
	if (leaks && (datArgParser::Get("assertOnLeak") || (datArgParser::Get("assertOnLeakNotFE") && strcmp(GetName(), "frontend"))))
		Quitf("mcLayer::PostUnLoad() - Heap Memory Leaks detected");
}

// 0x004091E0
void mcLayer::Unload()
{
	Loaded = false;
	if (LayerHeapSanity > 0) {
		Displayf("mcLayer:Unload - heap sanity check");
		HeapSanityCheck();
		Displayf(" - done");
	}
}

// 0x00409210
void mcLayer::Reload()
{
	Errorf("mcLayer::Reload() - not implemented");
}

// 0x00409220
void mcLayer::DisplayLoadingText(char text)
{
	gfxBeginFrame(false);
	txtFormat format;
	txtStringData *string;
	format.Flags = 0;
	txtFontTex *font = txtGetFontTex("navigator_large", false);
	if (text) {
		DefaultFontName = "navigator_large";
		STRINGTABLE.Load("mcloadstrings", LanguageID, 3, false);
		format.Color = 0xFFBFE6F5;
		format.SetBox(0, gfxPipeline::m_iHeight, 0, gfxPipeline::m_iWidth);
		format.SetAlign(txtFormat::CENTER);
		if (text == TEXT_TUTORIAL) {
			format.SetPosition(0, 0);
			string = STRINGTABLE.Get("tutorial_text_1");
			font->Draw(5, 316, string->Text, 1.0f, 1.0f, &format, false, 0);
			format.SetPosition(0, 0);
			string = STRINGTABLE.Get("tutorial_text_2");
			font->Draw(5, 333, string->Text, 1.0f, 1.0f, &format, false, 0);
			format.SetPosition(0, 0);
			string = STRINGTABLE.Get("tutorial_text_3");
			font->Draw(5, 350, string->Text, 1.0f, 1.0f, &format, false, 0);
		} else if (text == TEXT_COPRACE) {
			format.SetPosition(0, 0);
			string = STRINGTABLE.Get("coprace_text_1");
			font->Draw(5, 316, string->Text, 1.0f, 1.0f, &format, false, 0);
			format.SetPosition(0, 0);
			string = STRINGTABLE.Get("coprace_text_2");
			font->Draw(5, 333, string->Text, 1.0f, 1.0f, &format, false, 0);
			format.SetPosition(0, 0);
			string = STRINGTABLE.Get("coprace_text_3");
			font->Draw(5, 350, string->Text, 1.0f, 1.0f, &format, false, 0);
		}
		format.SetPosition(0, 0);
		string = STRINGTABLE.Get("press_start_to_continue");
		font->Draw(5, 390, string->Text, 1.0f, 1.0f, &format, false, 0);
	}
	gfxEndFrame();
	FUN_005c3560();
	txtFreeFontTex(font);
	STRINGTABLE.Kill();
}

// 0x00409460
void mcLayer::LogResourceForShiplist(const char *name)
{
	Stream *stream = ASSETP->Open(name, "rsc", false, true);
	if (!stream)
		Warningf("mcLayer::LogResourceForShiplist(%s.rsc) failed", name);
	else
		stream->Close();
	stream = ASSETP->Open(name, "rnt", false, true);
	if (!stream)
		Warningf("mcLayer::LogResourceForShiplist(%s.rnt) failed", name);
	else
		stream->Close();
}

// 0x004094D0
mcLayer::mcLayer()
{
	Loaded = false;
}

// 0x00409500
void mcLayer::DisplayLoadingScreen(char text, bool nextRace)
{
	txtFontTex *font = txtGetFontTex("navigator_large", false);
	bool hasStrings = false;
	if (text) {
		DefaultFontName = "navigator_large";
		STRINGTABLE.Load("mcloadstrings", LanguageID, 3, false);
		hasStrings = true;
	}

	gfxBitmap *bitmap = 0;
	const mcRaceConfig *race = nextRace ? &NextRace : &CurrentRace;
	char name[256];
	if (this == mcLayerMgr::Get()->GetLayer(mcLayerMgr::LAYER_FRONTEND)) {
		formatf(name, sizeof(name), "ui_loadfrontend");
	} else if (this == mcLayerMgr::Get()->GetLayer(mcLayerMgr::LAYER_RACE_EDITOR)) {
		formatf(name, sizeof(name), "ui_loadscreen_raceeditor");
	} else if (race->Unknown159) {
		LocalRandom.SetSeed(datTimeManager::GetFrameCount());
		int number = LocalRandom.irand() % 7;
		if (number < 0)
			number = -number;
		if (race->City == mcRaceConfig::CITY_LA)
			formatf(name, sizeof(name), "ui_loadscreen_la_0%d", number);
		else if (race->City == mcRaceConfig::CITY_PARIS)
			formatf(name, sizeof(name), "ui_loadscreen_paris_0%d", number);
		else
			formatf(name, sizeof(name), "ui_loadscreen_tokyo_0%d", number);
		Displayf("Loading screen name: %s", name);
	} else if (strlen(race->LoadingScreen)) {
		// Both branches are the same in the exe too.
		if (!strncmp(race->LoadingScreen, "moses_first_follow_ls", 15) || race->NumHookmen > 1)
			formatf(name, sizeof(name), "%s", race->LoadingScreen);
		else
			formatf(name, sizeof(name), "%s", race->LoadingScreen);
	} else if (strlen(race->RaceName)) {
		formatf(name, sizeof(name), "%s_ls", race->RaceName);
	} else if (stricmp(race->GetCityName(), CityNames[mcRaceConfig::CITY_NONE])) {
		formatf(name, sizeof(name), "%s_ls", race->GetCityName());
	}

	gfxImage *image = gfxLoadTargaImage(name, false);
	if (!image)
		Warningf("mcLayer::DisplayLoadingScreen: unable to load image: >%s<", name);

	// Once for each buffer of the screen.
	for (int i = 0; i < 2; i++) {
		gfxBeginFrame(true);
		if (image) {
			float imageHeight = image->Height;
			float scaleY = gfxPipeline::m_iHeight / imageHeight;
			float imageWidth = image->Width;
			float scaleX = gfxPipeline::m_iWidth / imageWidth;
			float scale = scaleY > scaleX ? scaleX : scaleY;
			int height = (int)(imageHeight * scale);
			int width = (int)(imageWidth * scale);
			if (scale > 1.001f || scale < 0.999f)
				image->Scale(width, height);
			gfxPipeline::Clear(7, PackColor(0.0f, 0.0f, 0.0f, 1.0f), 1.0f, 0);
			if (!bitmap) {
				bitmap = gfxBitmap::Create(image);
				if (!bitmap)
					Warningf("mcLayer::DisplayLoadingScreen: failed to create gfxBitmap for image: >%s<", name);
			}
			if (bitmap)
				gfxPipeline::CopyBitmap((gfxPipeline::m_iWidth - bitmap->Width) >> 1, (gfxPipeline::m_iHeight - bitmap->Height) >> 1, bitmap);
		}

		txtFormat format;
		txtStringData *string;
		format.Flags = 0;
		if (text) {
			format.Color = 0xFFBFE6F5;
			format.SetBox(0, gfxPipeline::m_iHeight, 0, gfxPipeline::m_iWidth);
			format.SetAlign(txtFormat::CENTER);
			if (text == TEXT_TUTORIAL) {
				format.SetPosition(0, 0);
				string = STRINGTABLE.Get("tutorial_text_1");
				font->Draw(5, 316, string->Text, 1.0f, 1.0f, &format, false, 0);
				format.SetPosition(0, 0);
				string = STRINGTABLE.Get("tutorial_text_2");
				font->Draw(5, 333, string->Text, 1.0f, 1.0f, &format, false, 0);
				format.SetPosition(0, 0);
				string = STRINGTABLE.Get("tutorial_text_3");
				font->Draw(5, 350, string->Text, 1.0f, 1.0f, &format, false, 0);
			} else if (text == TEXT_COPRACE) {
				format.SetPosition(0, 0);
				string = STRINGTABLE.Get("coprace_text_1");
				font->Draw(5, 316, string->Text, 1.0f, 1.0f, &format, false, 0);
				format.SetPosition(0, 0);
				string = STRINGTABLE.Get("coprace_text_2");
				font->Draw(5, 333, string->Text, 1.0f, 1.0f, &format, false, 0);
				format.SetPosition(0, 0);
				string = STRINGTABLE.Get("coprace_text_3");
				font->Draw(5, 350, string->Text, 1.0f, 1.0f, &format, false, 0);
			}
			format.SetPosition(0, 0);
			string = STRINGTABLE.Get("press_start_to_continue");
			font->Draw(5, 390, string->Text, 1.0f, 1.0f, &format, false, 0);
		}
		gfxEndFrame();
		FUN_005c3560();
	}
	if (image)
		image->Release();

	txtFreeFontTex(font);
	if (hasStrings)
		STRINGTABLE.Kill();
	if (bitmap)
		bitmap->Release();
}
