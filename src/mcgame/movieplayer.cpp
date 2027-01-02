// The file name is in the exe. For the names see the header.
#include "mcgame/movieplayer.h"
#include "core/new.h"
#include "core/output.h"
#include "data/args.h"
#include "data/asset.h"
#include "data/string.h"
#include "data/timemgr.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/vgl.h"
#include "input/keyboard.h"
#include "input/pad.h"
#include "mcgame/layermgr.h"
#include "mcgame/mcdata.h"
#include "mcgame/options.h"
#include "text/subtitles.h"

#include <stdio.h>
#include <string.h>


int mcMoviePlayer::FrameCount;
mcMoviePlayer *mcMoviePlayer::Instance;

// 0x00420CC0
mcMoviePlayer::~mcMoviePlayer()
{
	if (Texture)
		Player.SetTexture(Texture);
	Player.Close();
	delete Subtitles;
}

// 0x00420D10
void mcMoviePlayer::Destroy()
{
	delete Instance;
	Instance = 0;
}

// 0x00420D30
mcMoviePlayer *mcMoviePlayer::Get()
{
	return Instance;
}

// 0x00420D40
bool mcMoviePlayer::Play(const char *name)
{
	Displayf("mcMoviePlayer:Play - playing '%s'", name ? name : "<null>");
	FrameCount = 0;

	const char *path;
	char file[256];
	if (datArgParser::Get("moviepath", 0, &path))
		formatf(file, sizeof(file), "%s/%s", path, name);
	else
		formatf(file, sizeof(file), "%svideo/%s", datAssetManager::GetPath(), name);

	if (Options.Subtitles) {
		Displayf("has subtitles");
		HasSubtitles = Subtitles->LoadLines(name);
	} else {
		// Only what has to be read all the same, a guess.
		char subtitles[80];
		formatf(subtitles, sizeof(subtitles), "%s", name);
		if (strstr(subtitles, ".txt") || strstr(subtitles, ".pss"))
			subtitles[strlen(subtitles) - 4] = 0;
		strcat(subtitles, "_tut");
		HasSubtitles = Subtitles->LoadLines(subtitles);
	}

	if (!Player.Play(file, false)) {
		Errorf("Failed to start movie '%s'", file);
		return false;
	}
	Texture = FullScreen ? Player.GetTexture() : 0;
	Playing = true;
	Time = 0.0f;
	return true;
}

// 0x00420EB0
void mcMoviePlayer::Stop()
{
	if (Playing) {
		Player.Stop();
		Playing = false;
	}
	Finished = true;
}

// 0x00420ED0
void mcMoviePlayer::Update()
{
	Time += datTimeManager::GetSeconds();
	if (Playing) {
		int status = Player.NextFrame();
		FrameCount++;
		if (status == binkPlayer::FINISHED)
			Stop();
		else
			Player.EndFrame();
	}
	if (ioPad::GetPad(0).GetChanged() || ioKeyboard::KeyPressed(KEY_ESCAPE) || ioKeyboard::KeyPressed(KEY_SPACE) ||
		ioKeyboard::KeyPressed(KEY_RETURN)) {
		mcLayerMgr *layers = mcLayerMgr::Get();
		if (strncmp(NextRace.MovieName, "rockstar", 8) == 0) {
			if (Time > 5.0f)
				Stop();
		} else if (strncmp(NextRace.MovieName, "sdlogo", 6) == 0) {
			if (Time > 5.0f)
				Stop();
		} else if (strncmp(NextRace.MovieName, "mc2intro", 8) == 0) {
			if (Time > 0.5f)
				Stop();
		} else {
			bool attract = AttractMode;
			mcLayer *movie = layers->GetLayer(mcLayerMgr::LAYER_MOVIE);
			if (attract) {
				Stop();
			} else if ((ioPad::GetPad(0).GetPressed() & ioPad::START) || ioKeyboard::KeyPressed(KEY_ESCAPE) ||
				ioKeyboard::KeyPressed(KEY_SPACE) || ioKeyboard::KeyPressed(KEY_RETURN)) {
				if (FrameCount > 10)
					Stop();
			}
		}
	}
	if (HasSubtitles)
		Subtitles->Update();
}

// 0x00421080
void mcMoviePlayer::Draw()
{
	if (!Playing && !Finished)
		return;
	if (FullScreen) {
		Player.SetTexture(Texture);
		gfxRenderState::SetTexture(Texture);
		gfxPipeline::SetViewport(gfxPipeline::VP);
		float scaleX = (float)gfxPipeline::m_iWidth / Player.GetWidth();
		float scaleY = (float)gfxPipeline::m_iHeight / Player.GetHeight();
		float s = Player.GetWidth() / 1024.0f;
		float t = Player.GetHeight() / 512.0f;
		int left, top, right, bottom;
		if (scaleX < scaleY) {
			int height = (int)(Player.GetHeight() * scaleX);
			left = 0;
			right = gfxPipeline::m_iWidth;
			top = (gfxPipeline::m_iHeight - height) / 2;
			bottom = (gfxPipeline::m_iHeight + height) / 2;
		} else {
			int width = (int)(Player.GetWidth() * scaleY);
			left = (gfxPipeline::m_iWidth - width) / 2;
			right = (gfxPipeline::m_iWidth + width) / 2;
			top = 0;
			bottom = gfxPipeline::m_iHeight;
		}
		gfxRenderState::SetWorld(gfxIdentity);
		gfxRenderState::SetCull(gfxCullNone);
		vglBegin(gfxTriangleStrip, 4);
		vglColor(0xffffffff);
		vglTexCoord2f(0.0f, 0.0f);
		vglVertex2i(left, top);
		vglTexCoord2f(s, 0.0f);
		vglVertex2i(right, top);
		vglTexCoord2f(0.0f, t);
		vglVertex2i(left, bottom);
		vglTexCoord2f(s, t);
		vglVertex2i(right, bottom);
		vglEnd();
	} else {
		int height = gfxPipeline::m_iHeight;
		int width = gfxPipeline::m_iWidth;
		int y = (height - Player.GetHeight()) >> 1;
		Player.Draw((width - Player.GetWidth()) >> 1, y);
	}
	if (HasSubtitles)
		Subtitles->Draw();
}

// 0x00421380
mcMoviePlayer::mcMoviePlayer()
{
	FullScreen = true;
	Unknown1A = true;
	Playing = false;
	Finished = false;
	Unknown1D = true;
	HasSubtitles = false;
	Width = 512;
	Height = 448;
	Texture = 0;
	Player.SetBuffers(512, 448, 0x38000, 0x18000, 0x4000);
	Subtitles = NEW txtSubtitles;
	Subtitles->SetFont("navigator_large");
	int language;
	switch (LanguageID) {
		case txtLanguage::ENGLISH:
			language = 0;
			break;
		case txtLanguage::FRENCH:
			language = 1;
			break;
		case txtLanguage::GERMAN:
			language = 2;
			break;
		case txtLanguage::ITALIAN:
			language = 3;
			break;
		case txtLanguage::SPANISH:
			language = 4;
			break;
		default:
			language = 0;
			break;
	}
	Subtitles->SetLanguage(language);
}

// 0x004214C0
mcMoviePlayer *mcMoviePlayer::Create()
{
	Instance = NEW mcMoviePlayer;
	return Instance;
}
