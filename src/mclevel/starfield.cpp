#include "mclevel/starfield.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/random.h"
#include "gfx/color.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "mceffects/halton.h"
#include "mcgame/mcdata.h"


// 0x00525230
mcStarfield::~mcStarfield()
{
	gfxReleaseTexture(Texture);
}

// 0x00525250
void mcStarfield::FileIO(datParser &parser)
{
	parser.AddValue("m_sizeMod", &SizeMod);
	parser.AddValue("m_colorMod", &ColorMod);
}

// 0x00525290
void mcStarfield::Draw(const Matrix34 &)
{
	for (int i = 0; i < NUM_STARS; i++) {
		float flicker = LocalRandom.frand() * 0.2f + 0.8f;
		Vector4 color(Stars[i].Color);
		color.Multiply(ColorMod);
		Sprites[i].Color = PackColor(color.x, color.y, color.z, flicker * color.w);
	}
	gfxBeginSprites();
	gfxRenderState::SetTexture(0);
	gfxRenderState::SetAlphaBlend(true);
	gfxRenderState::SetBlendSet(gfxBlendAdd, 0x80);
	gfxDrawSprites(1, Sprites, Frames, NUM_STARS);
	gfxEndSprites();
}

// 0x00525AE0
void mcStarfield::Init()
{
	rtHalton halton[3];
	halton[0].Init(1, 2);
	halton[1].Init(1, 3);
	halton[2].Init(1, 5);
	for (int i = 0; i < NUM_STARS; i++) {
		SampleSphere(halton[0].GetNum(), halton[1].GetNum(), Stars[i].Position);
		Stars[i].Position.Normalize();
		if (Stars[i].Position.y < 0.0f)
			Stars[i].Position.y *= -1.0f;
		Stars[i].Position.y *= 0.5f;
		Stars[i].Position.Normalize();
		Stars[i].Color.x = ((float)(1.0f - pow(LocalRandom.frand(), 20.0f)) * (1.0f - 0.6f) + 0.6f) * 0.3f;
		Stars[i].Color.y = ((float)(1.0f - pow(LocalRandom.frand(), 20.0f)) * (1.0f - 0.6f) + 0.6f) * 0.3f;
		Stars[i].Color.z = ((float)(1.0f - pow(LocalRandom.frand(), 20.0f)) * (1.0f - 0.6f) + 0.6f) * 0.3f;
		Stars[i].Color.w = 1.0f;
		Stars[i].Size = 0.0025f;
		unsigned int color = PackColor(Stars[i].Color.x, Stars[i].Color.y, Stars[i].Color.z);
		Sprites[i].Position = Stars[i].Position;
		Frames[i].Angle = 0;
		Frames[i].Frame = 0;
		Sprites[i].Color = color;
		Colors[i] = color;
		Sprites[i].Size = 0.0025f;
	}
	SizeMod = 1.0f;
	ColorMod.Set(1.0f);
	char name[64];
	formatf(name, sizeof(name), "%s_%s_%s", CurrentRace.GetCityName(), CurrentRace.GetTimeOfDayName(), CurrentRace.GetWeatherName());
	SetName(name);
	Load();
}

