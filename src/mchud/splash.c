#include "mchud/splash.h"
#include <string.h>
#include "core/output.h"
#include "data/memory.h"
#include "data/parser.h"
#include "data/unicode.h"
#include "gfx/color.h"
#include "gfx/draw.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "gfx/viewport.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcvolumegroup.h"
#include "mcgame/mcdata.h"
#include "mcgame/player.h"
#include "mcgame/playermgr.h"
#include "mcgame/racestate.h"
#include "mchud/hud.h"
#include "mchud/hudTimer.h"
#include "snd_control/control.h"
#include "text/fonttex.h"
#include "text/language.h"
#include "vector/mathutil.h"


// 0x0049C3C0
hudSplashMgr::hudSplashMgr()
{
	Visible = false;
	Ready = false;
	OffsetY = 0;
	for (int i = 0; i < NumSplashes; i++)
		Splashes[i] = 0;
}

// 0x0049C400
hudSplashMgr::~hudSplashMgr()
{
	for (int i = 0; i < NumSplashes; i++)
		delete Splashes[i];
}


// 0x0049CCE0
void hudSplashFade::Update()
{
	hudSplashAnim::Update();
	if (StartOffset + Length <= Time) {
		Splash->SetActive(false);
		return;
	}
	hudSplash *splash = Splash;
	const gfxViewport::Window &window = gfxPipeline::m_Viewport->CurrentWindow;
	float time = Time - StartOffset;
	if (time > 0.6f && !SoundPlayed) {
		splash->PlaySound(false);
		SoundPlayed = true;
	}

	float alpha, scale;
	if (time >= 0.0f) {
		if (time <= FadeIn.AnimLength)
			alpha = FadeIn.Get(time);
		else {
			float start = Length - FadeOut.AnimLength;
			if (time > start)
				alpha = Lerp((time - start) / FadeOut.AnimLength, FadeOut.StartValue, FadeOut.EndValue);
			else
				alpha = FadeIn.EndValue;
		}
		if (time <= ScaleIn.AnimLength)
			scale = ScaleIn.Get(time);
		else {
			float start = Length - ScaleOut.AnimLength;
			if (time > start)
				scale = Lerp((time - start) / ScaleOut.AnimLength, ScaleOut.StartValue, ScaleOut.EndValue);
			else
				scale = ScaleIn.EndValue;
		}
	} else {
		alpha = 0.0f;
		scale = 1.0f;
	}
	Splash->SetBlendColor(Vector4(splash->BlendColor.x, splash->BlendColor.y, splash->BlendColor.z, alpha));
	Splash->SetScale(scale);
	if (CurrentRace.NumPlayers > 1 && !CurrentRace.Unknown159 && Height < 0.272f)
		Height = 0.272f;
	Splash->SetPosition(window.X + window.Width * 0.5f, window.Y + window.Height * Height);
}

// 0x0049D730
void hudSplashMgr::Init(int player)
{
	SetName("splashscrmgr");
	const char *go;
	switch (LanguageID) {
	case txtLanguage::GERMAN:
		go = "msg_go_ge";
		break;
	case txtLanguage::FRENCH:
		go = "msg_go_fr";
		break;
	case txtLanguage::ITALIAN:
		go = "msg_go_it";
		break;
	case txtLanguage::SPANISH:
		go = "msg_go_es";
		break;
	default:
		go = "msg_go";
		break;
	}
	// Loads the textures of all languages.
	gfxTexture *texture;
	texture = gfxGetTexture("msg_go", false, false);
	if (texture)
		gfxReleaseTexture(texture);
	texture = gfxGetTexture("msg_go_ge", false, false);
	if (texture)
		gfxReleaseTexture(texture);
	texture = gfxGetTexture("msg_go_fr", false, false);
	if (texture)
		gfxReleaseTexture(texture);
	texture = gfxGetTexture("msg_go_it", false, false);
	if (texture)
		gfxReleaseTexture(texture);
	texture = gfxGetTexture("msg_go_es", false, false);
	if (texture)
		gfxReleaseTexture(texture);
#line 82
	Splashes[START_1] = NEW hudSplashImage(player, "msg_1", "splash_start_1", NEW hudSplashFade, "HUD:counter");
	Splashes[START_2] = NEW hudSplashImage(player, "msg_2", "splash_start_2", NEW hudSplashFade, "HUD:counter");
	Splashes[START_3] = NEW hudSplashImage(player, "msg_3", "splash_start_3", NEW hudSplashFade, "HUD:counter");

	Splashes[START_GO] = NEW hudSplashImage(player, go, "splash_start_go", NEW hudSplashFade, "HUD:go");

	Splashes[LOSE_COPS] = NEW hudSplashTranslatedText(player, "hud_lose_cops", "splash_start_lose_cops", NEW hudSplashFade, "HUD:time_added_appear");
	Splashes[LOSE_COPS_2] = NEW hudSplashTranslatedText(player, "hud_lose_cops", "splash_start_lose_cops", NEW hudSplashFade, "HUD:player_finished");
	Splashes[LOST_COPS] = NEW hudSplashTranslatedText(player, "hud_lost_cops", "splash_start_lose_cops", NEW hudSplashFade, "HUD:player_finished");
	Splashes[TIME_CHANGED] = NEW hudSplashDynamicText(player, 10, "popup", "splash_time_changed", NEW hudSplashMoveToTimer, "HUD:time_added_appear", "HUD:time_added_disappear");

	Splashes[WIN] = NEW hudSplashDynamicText(player, 50, "popup", "splash_player_winlose", NEW hudSplashFade, "HUD:you_win", 0);
	Splashes[LOSE] = NEW hudSplashDynamicText(player, 50, "popup", "splash_player_winlose", NEW hudSplashFade, "HUD:you_lose", 0);
	Splashes[FINISHED] = NEW hudSplashDynamicText(player, 50, "popup", "splash_player_finished", NEW hudSplashFade, "HUD:player_finished", 0);

	Splashes[HOOKMAN] = NEW hudSplashDynamicText(player, 40, "popup", "splash_hookman", NEW hudSplashFade, 0, 0);
	Splashes[HOOKMAN_WIDE] = NEW hudSplashDynamicText(player, 55, "popup", "splash_hookman_wide", NEW hudSplashFade, 0, 0);
	Splashes[HOOKMAN_TIMER] = NEW hudSplashDynamicText(player, 40, "popup", "splash_hookman_timer", NEW hudSplashFade, 0, 0);
	Splashes[HOOKMAN_TIMER_2] = NEW hudSplashDynamicText(player, 40, "popup", "splash_hookman_timer", NEW hudSplashFade, 0, 0);

	Splashes[FLAG_DELIVERED] = NEW hudSplashDynamicText(player, 50, "popup", "splash_flagmsg_big", NEW hudSplashFade, "HUD:flag_delivered", 0);
	Splashes[FLAG_PICKUP] = NEW hudSplashDynamicText(player, 50, "popup", "splash_flagmsg_big", NEW hudSplashFade, "HUD:flag_pickup", 0);
	Splashes[FLAG_LOST] = NEW hudSplashDynamicText(player, 50, "popup", "splash_flagmsg_big", NEW hudSplashFade, "HUD:flag_lost", 0);

	Splashes[PICKUP] = NEW hudSplashDynamicText(player, 50, "popup", "splash_pickup", NEW hudSplashFade, 0, 0);

	Splashes[PREPARE] = NEW hudSplashDynamicText(player, 50, "popup", "splash_prepare", NEW hudSplashFade, "HUD:player_finished", 0);
	Splashes[WIN_RACE] = NEW hudSplashDynamicText(player, 50, "popup", "splash_winrace", NEW hudSplashFade, 0, 0);
	Splashes[PREPARE_2] = NEW hudSplashDynamicText(player, 50, "popup", "splash_prepare2", NEW hudSplashFade, 0, 0);

	Splashes[MUSIC] = NEW hudSplashDynamicText(player, 100, "popup", "splash_music", NEW hudSplashFade, 0, 0);
	Splashes[FLAG_TEAM] = NEW hudSplashDynamicText(player, 30, "popup", "splash_flagmsg_team", NEW hudSplashFade, 0, 0);
	Splashes[FLAG_TEAM_BLUE] = NEW hudSplashDynamicText(player, 30, "popup", "splash_flagmsg_team_blue", NEW hudSplashFade, 0, 0);
	for (int i = 0; i < NumSplashes; i++)
		Splashes[i]->Init();
	if (CurrentRace.NumPlayers == 2 && player == 0 && !CurrentRace.Unknown159)
		OffsetY = 25;
	Ready = true;
}

// 0x0049C430
void hudSplashMgr::Draw()
{
	if (Visible) {
		for (int i = 0; i < NumSplashes; i++)
			Splashes[i]->Draw(OffsetY);
	}
}

// 0x0049C460
void hudSplashMgr::Reset()
{
	for (int i = 0; i < NumSplashes; i++) {
		if (Splashes[i]) {
			Splashes[i]->Reset();
			Splashes[i]->SetActive(false);
		}
	}
}

// 0x0049C490
void hudSplashMgr::SetVisible(bool visible)
{
	Visible = visible;
}

// 0x0049C4A0
void hudSplashMgr::Start(int index)
{
	if (Visible) {
		Splashes[index]->Reset();
		Splashes[index]->SetActive(true);
	}
}

// 0x0049C4D0
void hudSplashMgr::Stop(int index)
{
	if (Visible) {
		Splashes[index]->Reset();
		Splashes[index]->SetActive(false);
	}
}

// 0x0049C500
bool hudSplashMgr::IsActive(int index)
{
	if (!Visible)
		return false;
	return Splashes[index]->Active;
}

// 0x0049D470
void hudSplashMgr::SetText(int index, const char *text)
{
	((hudSplashDynamicText *)Splashes[index])->SetText(text);
}

// 0x0049D490
void hudSplashMgr::SetText(int index, const wchar_t *text)
{
	((hudSplashDynamicText *)Splashes[index])->SetText(text);
}

// 0x0049C520
hudSplash::hudSplash(int player, const char *name, hudSplashAnim *anim, const char *startSound, const char *endSound)
	: Anim(0), X(300.0f), Y(200.0f), Scale(1.0f), BlendColor(1.0f, 1.0f, 1.0f, 1.0f)
{
	StartSound = 0;
	EndSound = 0;
	Active = false;
	Ready = false;
	DirName = 0;
	SetName(name);
	Player = player;
	Anim = anim;
	Anim->Attach(this);
	if (startSound) {
#line 291
		StartSound = NEW sndControl(startSound);
		StartSound->SetGroup(AUDIOMGR->HudGroup);
	}

	if (endSound) {
		EndSound = NEW sndControl(endSound);
		EndSound->SetGroup(AUDIOMGR->HudGroup);
	}
}

// 0x0049C620
hudSplash::~hudSplash()
{
	delete Anim;
	delete DirName;
	delete StartSound;
	delete EndSound;
}

// 0x0049C670
void hudSplash::Init()
{
#line 328
	DirName = NEW char[strlen(hudHud::GetTuneDirName()) + 1];
	strcpy(DirName, hudHud::GetTuneDirName());
	Load();
}

// 0x0049C6C0
void hudSplash::Draw(int)
{
	if (Active) {
		Anim->Update();
		gfxRenderState::SetZTestEnable(false);
		gfxRenderState::SetZWriteEnable(false);
		gfxRenderState::SetLighting(false);
		gfxRenderState::SetAlphaBlend(true);
		gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
		gfxRenderState::SetColorWrite(true, true);
		gfxRenderState::SetAlphaCompare(gfxCompareAlways);
	}
}

// 0x0049C710
void hudSplash::Reset()
{
	Anim->Reset();
	if (StartSound)
		StartSound->Stop();
	if (EndSound)
		EndSound->Stop();
}

// 0x0049C740
void hudSplash::SetActive(bool active)
{
	Active = active;
}

// 0x0049C750
void hudSplash::SetReady(bool ready)
{
	Ready = ready;
}

// 0x0049C760
const char *hudSplash::GetDirName()
{
	return DirName;
}

// 0x0049C770
void hudSplash::PlaySound(bool end)
{
	if (end) {
		if (EndSound) {
			EndSound->Stop();
			EndSound->Play();
		}
	} else if (StartSound) {
		StartSound->Stop();
		StartSound->Play();
	}
}

// 0x0049C7B0
void hudSplash::FileIO(datParser &parser)
{
	parFileIO::FileIO(parser);
	Anim->FileIO(parser, "anim");
}

// 0x0049C7E0
hudSplashImage::hudSplashImage(int player, const char *textureName, const char *name, hudSplashAnim *anim, const char *sound)
	: hudSplash(player, name, anim, sound, 0)
{
	Texture = 0;
	Texture = gfxGetTexture(textureName, false, false);
	if (Texture)
		SetReady(true);
}

// 0x0049C850
hudSplashImage::~hudSplashImage()
{
	if (Texture)
		gfxReleaseTexture(Texture);
}

// 0x0049C880
void hudSplashImage::Draw(int offsetY)
{
	hudSplash::Draw(offsetY);
	if (Active) {
		float halfWidth = Texture->Width * Scale * 0.5f;
		float halfHeight = Texture->Height * Scale * 0.5f;
		gfxRenderState::SetTexture(Texture);
		gfxDrawRect((int)(X - halfWidth), (int)(Y - halfHeight) + offsetY, (int)(X + halfWidth), (int)(Y + halfHeight) + offsetY,
			0, Texture->Height, Texture->Width, 0, PackColor(BlendColor), 0, 0, 0);
	}
}

// 0x0049C950
hudSplashText::hudSplashText(int player, const char *name, hudSplashAnim *anim, const char *startSound, const char *endSound)
	: hudSplash(player, name, anim, startSound, endSound)
{
}

// 0x0049C9A0
void hudSplashText::Draw(int offsetY)
{
	hudSplash::Draw(offsetY);
	if (Active) {
		Format.Top = 0;
		Format.Bottom = gfxPipeline::m_iHeight;
		Format.Left = 0;
		Format.Right = gfxPipeline::m_iWidth;
		Format.SetPosition(0, 0);
		Format.Color = PackColor(BlendColor);
		Format.SetAlign(txtFormat::LEFT);
		Format.SetScale(Scale, Scale);
		Format.SetFixedWidth(false);
	}
}

// 0x0049CA10
void hudSplashText::FileIO(datParser &parser)
{
	hudSplash::FileIO(parser);
	parser.AddValue("BlendColor", &BlendColor);
}

// 0x0049D4F0
hudSplashTranslatedText::hudSplashTranslatedText(int player, const char *identifier, const char *name, hudSplashAnim *anim, const char *sound)
	: hudSplashText(player, name, anim, sound, 0)
{
	String.Set(identifier);
	String.GetFont()->SetHalfPixel(true);
	SetReady(true);
}

// 0x0049CA40
void hudSplashTranslatedText::Draw(int offsetY)
{
	hudSplashText::Draw(offsetY);
	if (Active) {
		int width, height;
		String.Measure(width, height, &Format);
		String.Draw(X - width * 0.5f, Y - height * 0.5f + offsetY, &Format, 0);
	}
}

// 0x0049D560
hudSplashTranslatedText::~hudSplashTranslatedText()
{
}

// 0x0049D570
hudSplashDynamicText::hudSplashDynamicText(int player, int size, const char *fontName, const char *name, hudSplashAnim *anim,
	const char *startSound, const char *endSound)
	: hudSplashText(player, name, anim, startSound, endSound)
{
	Text = 0;
	Font = 0;
#line 580
	Text = NEW wchar_t[size];
	Text[0] = 'X';
	Text[1] = 0;
	Font = txtGetFontTex(fontName, false);
	Font->SetHalfPixel(true);
	SetReady(true);
}

// 0x0049D620
hudSplashDynamicText::~hudSplashDynamicText()
{
	txtFreeFontTex(Font);
	delete Text;
}

// 0x0049CAB0
void hudSplashDynamicText::Draw(int offsetY)
{
	hudSplashText::Draw(offsetY);
	if (Active) {
		int width, height;
		Font->Measure(width, height, Text, 1.0f, 1.0f, &Format);
		Format.SetAlign(txtFormat::CENTER);
		Format.Right = width - 1;
		Font->Draw(X - width * 0.5f, Y - height * 0.5f, Text, 1.0f, 1.0f, &Format, false, 0);
	}
}

// 0x0049CB60
void hudSplashDynamicText::SetText(const char *text)
{
	int length = strlen(text);
	AsciiToUnicode(Text, text, length);
	Text[length] = 0;
}

// 0x0049CBD0
void hudSplashDynamicText::SetText(const wchar_t *text)
{
	wcscpy(Text, text);
}

// 0x00573CA0
void hudSplashAnim::Reset()
{
	Time = 0.0f;
}

// 0x0049CC00
void hudSplashAnim::Update()
{
	if (!GameStateOwner->SimulationPaused)
		Time += RACESTATE->Seconds;
}

// 0x0049CC20
void hudSplashRange::FileIO(datParser &parser, const char *name)
{
	char value[160];
	formatf(value, sizeof(value), "%s.StartValue", name);
	parser.AddValue(value, &StartValue);
	formatf(value, sizeof(value), "%s.EndValue", name);
	parser.AddValue(value, &EndValue);
	formatf(value, sizeof(value), "%s.AnimLength", name);
	parser.AddValue(value, &AnimLength);
}

// 0x0049D660
hudSplashFade::hudSplashFade()
{
	StartOffset = 0.0f;
	Length = 3.0f;
	Height = 0.5f;
	SoundPlayed = false;
}

// 0x0049CCD0
void hudSplashFade::Reset()
{
	hudSplashAnim::Reset();
	SoundPlayed = false;
}

// 0x0049CEE0
void hudSplashFade::FileIO(datParser &parser, const char *name)
{
	char value[160];
	formatf(value, sizeof(value), "%s.AnimStartOffset", name);
	parser.AddValue(value, &StartOffset);
	formatf(value, sizeof(value), "%s.AnimLength", name);
	parser.AddValue(value, &Length);
	formatf(value, sizeof(value), "%s.Height", name);
	parser.AddValue(value, &Height);
	formatf(value, sizeof(value), "%s.FadeIn", name);
	FadeIn.FileIO(parser, value);
	formatf(value, sizeof(value), "%s.FadeOut", name);
	FadeOut.FileIO(parser, value);
	formatf(value, sizeof(value), "%s.ScaleIn", name);
	ScaleIn.FileIO(parser, value);
	formatf(value, sizeof(value), "%s.ScaleOut", name);
	ScaleOut.FileIO(parser, value);
}

// 0x0049D6B0
hudSplashMoveToTimer::hudSplashMoveToTimer()
{
	Length = 3.0f;
	MoveLength = 1.0f;
	DestOffsetX = 0;
	DestOffsetY = 0;
	SoundsPlayed = 0;
}

// 0x0049D030
void hudSplashMoveToTimer::Reset()
{
	hudSplashAnim::Reset();
	SoundsPlayed = 0;
}

// 0x0049D040
void hudSplashMoveToTimer::Update()
{
	hudSplashAnim::Update();
	if (Time >= Length) {
		Splash->SetActive(false);
		return;
	}
	hudSplash *splash = Splash;
	const gfxViewport::Window &window = gfxPipeline::m_Viewport->CurrentWindow;
	int player = splash->Player;
	mcHudTimer *timer = GetPlayer(player)->GetHud()->GetTimer();

	float alpha, scale;
	if (Time <= FadeIn.AnimLength)
		alpha = FadeIn.Get(Time);
	else {
		float start = Length - FadeOut.AnimLength;
		if (start < Time)
			alpha = Lerp((Time - start) / FadeOut.AnimLength, FadeOut.StartValue, FadeOut.EndValue);
		else
			alpha = FadeIn.EndValue;
	}
	if (Time <= ScaleIn.AnimLength)
		scale = ScaleIn.Get(Time);
	else {
		float start = Length - ScaleOut.AnimLength;
		if (start < Time)
			scale = Lerp((Time - start) / ScaleOut.AnimLength, ScaleOut.StartValue, ScaleOut.EndValue);
		else
			scale = ScaleIn.EndValue;
	}

	float x, y;
	float middleX = window.X + window.Width * 0.5f;
	float middleY = window.Y + window.Height * 0.3f;
	float start = Length - MoveLength;
	if (start < Time) {
		float t = (Time - start) / MoveLength;
		int destX, destY;
		timer->GetPosition(destX, destY);
		if (SoundsPlayed == 1) {
			Splash->PlaySound(true);
			SoundsPlayed = 2;
		}
		x = Lerp(t, middleX, destX + DestOffsetX);
		y = Lerp(t, middleY, destY + DestOffsetY);
	} else {
		x = middleX;
		y = middleY;
	}
	Splash->SetBlendColor(Vector4(splash->BlendColor.x, splash->BlendColor.y, splash->BlendColor.z, alpha));
	Splash->SetScale(scale);
	Splash->SetPosition(x, y);
	if (FadeIn.AnimLength * 0.5f >= Time && SoundsPlayed == 0) {
		Splash->PlaySound(false);
		SoundsPlayed = 1;
	}
}

// 0x0049D2A0
void hudSplashMoveToTimer::FileIO(datParser &parser, const char *name)
{
	char value[160];
	formatf(value, sizeof(value), "%s.AnimLength", name);
	parser.AddValue(value, &Length);
	formatf(value, sizeof(value), "%s.MoveToTimerLength", name);
	parser.AddValue(value, &MoveLength);
	formatf(value, sizeof(value), "%s.FadeIn", name);
	FadeIn.FileIO(parser, value);
	formatf(value, sizeof(value), "%s.FadeOut", name);
	FadeOut.FileIO(parser, value);
	formatf(value, sizeof(value), "%s.ScaleIn", name);
	ScaleIn.FileIO(parser, value);
	formatf(value, sizeof(value), "%s.ScaleOut", name);
	ScaleOut.FileIO(parser, value);
	formatf(value, sizeof(value), "%s.DestOffsetX", name);
	parser.AddValue(value, &DestOffsetX);
	formatf(value, sizeof(value), "%s.DestOffsetY", name);
	parser.AddValue(value, &DestOffsetY);
}
