// The file name is in the exe. See skyhat.h for the names.
#include "mclevel/skyhat.h"

#include <stdlib.h>
#include "core/new.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/random.h"
#include "gfx/color.h"
#include "gfx/model.h"
#include "gfx/rstate.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcsoundfx.h"
#include "mcaudio/mcvolumegroup.h"
#include "mceffects/mceffects.h"
#include "mcgame/const.h"
#include "mcgame/mcdata.h"
#include "mclevel/starfield.h"
#include "snd_control/bank.h"
#include "vector/mathutil.h"
#include "vector/matrix34.h"


// 0x00520140
mcSkyhat::mcSkyhat()
{
	NumLayers = 0;
	int i;
	for (i = 0; i < MAX_LAYERS; i++)
		Layers[i] = 0;
	for (i = 0; i < MAX_LAYERS; i++)
		Angles[i] = 0.0f;
	for (i = 0; i < MAX_LAYERS; i++)
		Speeds[i] = 0.0f;
	Offset.Zero();
	BoltDirections[0] = 1.17f;
	BoltDirections[1] = 0.0f;
	BoltDirections[2] = 0.0f;
	BoltTop = 7.4f;
	BoltBottom = 0.0f;
	LightningStrength = 1.0f;
	BoltStartColor.Set(0.38f, 0.38f, 1.0f, 1.0f);
	BoltEndColor.Set(0.0f, 0.0f, 0.0f, 0.0f);
	GlowColor.Set(0.66f, 0.66f, 0.94f);
	BoltDist = 35.0f;
	UnknownC4[0] = false;
	UnknownC4[1] = false;
	UnknownC4[2] = false;
	LightningTime = 0.0f;
	Lightning = false;
	BoltSeed = 69;
	NextLightningTime = 0.0f;
	Bolt = 0;
	ThunderDelay = 0.0f;
	Starfield = 0;
	Thunder = 0;
	ClearColor.Zero();
}

// 0x00520270
mcSkyhat::~mcSkyhat()
{
}

// 0x00520280
void mcSkyhat::Reset()
{
	Lightning = false;
	NextLightningTime = 0.0f;
	Bolt = 0;
	ThunderDelay = 0.0f;
}

// 0x005202A0
void mcSkyhat::Free()
{
	for (int i = 0; i < MAX_LAYERS; i++) {
		gfxReleaseModel(Layers[i]);
		Layers[i] = 0;
	}
	NumLayers = 0;
	SetName(0);
	delete Starfield;
	if (Thunder) {
		delete Thunder;
		BANKMGR->Unload("rain");
		Thunder = 0;
	}
}

// 0x00520320
void mcSkyhat::Update(float seconds)
{
	for (int i = 0; i < NumLayers; i++) {
		Angles[i] = seconds * Speeds[i] + Angles[i];
		if (Angles[i] < 0.0f)
			Angles[i] = Angles[i] + 360.0f;
		else if (Angles[i] >= 360.0f)
			Angles[i] = Angles[i] - 360.0f;
	}
	if (CurrentRace.Weather == mcRaceConfig::WEATHER_RAIN && !Lightning && datTimeManager::GetElapsedTime() >= NextLightningTime && NumLayers > 1) {
		LightningTime = NextLightningTime;
		Lightning = true;
		BoltSeed = LocalRandom.irand();
		Bolt = rand() % ((NumLayers - 1) / 2);
		ThunderDelay = LocalRandom.frand() + 1.0f;
	}
	if (ThunderDelay > 0.0f) {
		ThunderDelay -= datTimeManager::GetSeconds();
		if (ThunderDelay <= 0.0f) {
			ThunderDelay = 0.0f;
			if (Thunder)
				Thunder->Play(AUDIOMGR->AmbientGroup);
		}
	}
	if (Lightning && datTimeManager::GetElapsedTime() - LightningTime >= 1.0f) {
		Lightning = false;
		NextLightningTime = LocalRandom.frand() * 10.0f + datTimeManager::GetElapsedTime() + 10.0f;
	}
}

// 0x00520520
float mcSkyhat::GetLightningColor(Vector3 &color) const
{
	float flash = 0.0f;
	if (Lightning)
		flash = GetFlash(datTimeManager::GetElapsedTime() - LightningTime);
	color.Scale(GlowColor, flash);
	return flash;
}

// 0x005205A0
void mcSkyhat::DrawClouds(const Matrix34 &camera)
{
	Matrix34 world;
	gfxRenderState::SetFog(false);
	gfxRenderState::SetLighting(false);
	gfxRenderState::SetZWriteEnable(false);
	gfxRenderState::SetZCompare(gfxCompareLessEqual);
	if (Layers[0]) {
		gfxRenderState::SetBlendSet((gfxBlendSet)14, 0x80);
		gfxRenderState::SetAlphaCompare(gfxCompareGreater);
		unsigned char alphaRef = gfxRenderState::GetAlphaRef();
		gfxRenderState::SetAlphaRef(0);
		world.Identity();
		world.RotateY(Angles[0] * (PI / 180.0f));
		world.d.Add(camera.d, Offset);
		gfxRenderState::SetWorld(world);
		if (CurrentRace.Weather == mcRaceConfig::WEATHER_RAIN) {
			Vector3 color;
			float brightness = (GetLightningColor(color) + 1.0f) * 0.5f;
			gfxRenderState::SetColor(PackColor(brightness, brightness, brightness));
			Layers[0]->Draw(Layers[0]->Shaders, 1);
		} else {
			Layers[0]->Draw(Layers[0]->Shaders, 0);
		}
		gfxRenderState::SetWorld(world);
		Starfield->Draw(world);
		gfxRenderState::SetAlphaRef(alphaRef);
	}
	gfxRenderState::SetAlphaBlend(true);
	gfxRenderState::SetBlendSet(gfxBlendAdd, 0x80);
	if (Lightning) {
		float time = datTimeManager::GetElapsedTime() - LightningTime;
		float flash = GetFlash(time);
		if (flash > 1.0f)
			flash = 1.0f;
		gfxRenderState::SetColor(PackColor(flash * GlowColor.x, flash * GlowColor.y, flash * GlowColor.z));
		gfxModel *model = Layers[Bolt * 2 + 1];
		if (model)
			model->Draw(model->Shaders, 1);
		Vector3 start(0.0f, BoltTop, BoltDist);
		Vector3 end(0.0f, BoltBottom, BoltDist);
		start.RotateY(BoltDirections[Bolt]);
		end.RotateY(BoltDirections[Bolt]);
		DrawLightning(start, end, world, BoltStartColor, BoltEndColor, 5, BoltSeed, 3, Vector3(0.0f, 0.0f, 0.0f), time, true, 1.0f);
	}
	gfxRenderState::SetColor(0xffffffff);
}

// 0x005208E0
void mcSkyhat::DrawSky(const Matrix34 &camera)
{
	gfxRenderState::SetFog(false);
	gfxRenderState::SetLighting(false);
	gfxRenderState::SetZWriteEnable(false);
	gfxRenderState::SetZCompare(gfxCompareAlways);
	gfxRenderState::SetBlendSet((gfxBlendSet)14, 0x80);
	gfxRenderState::SetAlphaCompare(gfxCompareGreater);
	gfxRenderState::SetAlphaBlend(true);
	Matrix34 world;
	world.Identity();
	world.RotateY(Angles[1] * (PI / 180.0f));
	world.d.Add(camera.d, Offset);
	gfxRenderState::SetWorld(world);
	gfxRenderState::SetBlendSet(gfxBlendAdd, 0x80);
	if (Lightning) {
		float time = datTimeManager::GetElapsedTime() - LightningTime;
		float flash = GetFlash(time) * 2.0f;
		if (flash > 1.0f)
			flash = 1.0f;
		gfxRenderState::SetColor(PackColor(flash * GlowColor.x, flash * GlowColor.y, flash * GlowColor.z));
		gfxModel *model = Layers[Bolt * 2 + 2];
		if (model)
			model->Draw(model->Shaders, 1);
	}
	world.b.Scale(-1.0f);
	gfxRenderState::SetWorld(world);
	if (Starfield)
		Starfield->Draw(world);
}

// 0x00520B00
void mcSkyhat::FileIO(datParser &parser)
{
	for (int i = 0; i < MAX_LAYERS; i++) {
		char name[256];
		formatf(name, sizeof(name), "layer%d", i);
		parser.AddValue(name, &Speeds[i]);
	}
	parser.AddValue("m_clearColor", &ClearColor);
	parser.AddValue("m_lightningStrength", &LightningStrength);
	parser.AddValue("m_boltDirection", &BoltDirections[0]);
	parser.AddValue("m_boltDirection1", &BoltDirections[1]);
	parser.AddValue("m_boltDirection2", &BoltDirections[2]);
	parser.AddValue("m_boltTop", &BoltTop);
	parser.AddValue("m_boltBottom", &BoltBottom);
	parser.AddValue("m_boltDist", &BoltDist);
	parser.AddValue("m_boltStartColor", &BoltStartColor);
	parser.AddValue("m_boltEndColor", &BoltEndColor);
	parser.AddValue("m_glowColor", &GlowColor);
	parser.AddValue("offset", &Offset);
}

// 0x00520CE0
void mcSkyhat::Init(const char *path, int city, int timeOfDay, int weather)
{
	float speed = 0.0f;
	char name[256];
	formatf(name, sizeof(name), "skyhat_%s_%s_%s", CityData[city].Name, TimeOfDayNames[timeOfDay], WeatherNames[weather]);
	SetName(name);
	char layerName[256];
	for (;;) {
		formatf(layerName, sizeof(layerName), "sky_%d", NumLayers);
		Layers[NumLayers] = gfxGetModel(path, layerName, NumLayers > 0 ? 0x40 : 0, 0x112);
		if (!Layers[NumLayers])
			break;
		Angles[NumLayers] = 0.0f;
		Speeds[NumLayers] = speed;
		speed *= 1.1f;
		NumLayers++;
	}
#line 120
	Starfield = NEW mcStarfield;
	Starfield->Init();
	if (CurrentRace.Weather == mcRaceConfig::WEATHER_RAIN) {
		BANKMGR->Load("rain", 0, false, false);
#line 130
		Thunder = NEW mcSoundFx;
		Thunder->Init(10, 0);
		for (int i = 1; i <= 10; i++) {
			char sound[32];
			formatf(sound, sizeof(sound), "rain:thunder_%02d", i);
			Thunder->AddSound(sound);
		}
		Thunder->SetVolume(1.0f);
	}
}

// 0x00520F00
void mcSkyhat::GetClearColor(Vector3 &color) const
{
	if (Lightning) {
		Vector3 lightning;
		float flash = GetLightningColor(lightning);
		// Half of the flash in white.
		flash *= 0.5f;
		lightning.Set(1.0f, 1.0f, 1.0f);
		lightning.Scale(flash);
		color.Add(ClearColor, lightning);
		if (color.x > 1.0f)
			color.x = 1.0f;
		if (color.y > 1.0f)
			color.y = 1.0f;
		if (color.z > 1.0f)
			color.z = 1.0f;
	} else {
		color = ClearColor;
	}
}

