#include "mclevel/light.h"
#include "data/parser.h"
#include "gfx/model.h"
#include "mclevel/citymodel.h"


// 0x00527B60
mcLightType::mcLightType()
{
	LightType = 1;
	Position.Zero();
	Color.Set(1.0f);
	Direction.Zero();
	SpotDropoff = 1.0f;
	Intensity = 50.0f;
	DecayRate = 100.0f;
	SpotAngle = 180.0f;
	DrawGlow = true;
	GlowOffset = 0.0f;
	GlowColor.Set(1.0f);
	DrawCone = false;
	ConeSize = 2.0f;
	ConeIntensity = 1.0f;
	ConeOffset = 0.0f;
	ConeColor.Set(1.0f);
	DrawFlare = true;
	FlareOffset = 0.0f;
	FlareColor.Set(1.0f);
	ReflectionColor.Set(1.0f);
}

// 0x00527C30
const char *mcLightType::GetClassName()
{
	return "light_data";
}

// 0x00527C40
mcLightType::~mcLightType()
{
}

// 0x00527C50
void mcLightType::Init(const char *name)
{
	SetName(name);
	Load();
	ConeColor = Color;
	ConeColor.w = 1.0f;
	FlareColor = Color;
	FlareColor.w = 1.0f;
	GlowColor = Color;
	GlowColor.w = 1.0f;
}

// 0x00527CE0
void mcLightType::FileIO(datParser &parser)
{
	parser.AddValue("type", &LightType);
	parser.AddValue("position", &Position);
	parser.AddValue("color", &Color);
	parser.AddValue("intensity", &Intensity);
	parser.AddValue("decay_rate", &DecayRate);
	parser.AddValue("direction", &Direction);
	parser.AddValue("spot_angle", &SpotAngle);
	parser.AddValue("spot_dropoff", &SpotDropoff);
	parser.AddValue("draw_glow", &DrawGlow);
	parser.AddValue("glow_offset", &GlowOffset);
	parser.AddValue("glow_color", &GlowColor);
	parser.AddValue("draw_cone", &DrawCone);
	parser.AddValue("cone_size", &ConeSize);
	parser.AddValue("cone_intensity", &ConeIntensity);
	parser.AddValue("cone_offset", &ConeOffset);
	parser.AddValue("cone_color", &ConeColor);
	parser.AddValue("draw_flare", &DrawFlare);
	parser.AddValue("flare_offset", &FlareOffset);
	parser.AddValue("flare_color", &FlareColor);
	parser.AddValue("reflection_color", &ReflectionColor);
}

// 0x00527EE0
mcCityModelData::mcCityModelData()
{
	Center.Zero();
	Radius = 0.0f;
	for (int i = 0; i < NUM_LODS; i++) {
		for (int j = 0; j < NUM_PARTS; j++)
			Models[i][j] = 0;
	}
	Unknown30 = 0;
}

// 0x00527F10
mcCityModelData::~mcCityModelData()
{
	for (int i = 0; i < NUM_LODS; i++) {
		for (int j = 0; j < NUM_PARTS; j++) {
			if (Models[i][j])
				gfxReleaseModel(Models[i][j]);
		}
	}
}
