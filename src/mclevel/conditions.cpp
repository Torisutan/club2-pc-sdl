#include "mclevel/conditions.h"
#include "data/parser.h"


// 0x00524E90
void mcConditions::Init(const char *name)
{
	SetName(name);
}

// 0x00524EA0
void mcConditions::Free()
{
	SetName(0);
}

// 0x00524EB0
void mcConditions::FileIO(datParser &parser)
{
	parser.AddValue("fog_color", &FogColor);
	parser.AddValue("fog_start", &FogStart);
	parser.AddValue("fog_end", &FogEnd);
	parser.AddValue("fog_threshold", &FogThreshold);
	parser.AddValue("fog_clamp", &FogClamp);
	parser.AddValue("lightfog_scale", &LightFogScale);
	parser.AddValue("indoor_fog_color", &IndoorFogColor);
	parser.AddValue("indoor_fog_start", &IndoorFogStart);
	parser.AddValue("indoor_fog_end", &IndoorFogEnd);
	parser.AddValue("indoor_fog_threshold", &IndoorFogThreshold);
	parser.AddValue("indoor_fog_clamp", &IndoorFogClamp);
	parser.AddValue("mAmbientTweakRadius", &AmbientTweakRadius);
	parser.AddValue("mAmbientTweakConstant", &AmbientTweakConstant);
	parser.AddValue("mAmbientVehicleModifier", &AmbientVehicleModifier);
	parser.AddValue("refl_bk_color", &ReflBkColor);
	parser.AddValue("refl_dist", &ReflDist);
	parser.AddValue("light_glow_intensity", &LightGlowIntensity);
	parser.AddValue("light_glow_size", &LightGlowSize);
	parser.AddValue("flare_on", &FlareOn);
	parser.AddValue("flare_intensiry", &FlareIntensity);
	parser.AddValue("flare_size", &FlareSize);
	parser.AddValue("flare_distance", &FlareDistance);
	parser.AddValue("mAmbientLight", &AmbientLight);
	parser.AddValue("mDirectionalLightDirection", &DirectionalLightDirection);
	parser.AddValue("mDirectionalLightColor", &DirectionalLightColor);
	parser.AddValue("mLightAttenuation", &LightAttenuation);
	parser.AddValue("mLightFalloff", &LightFalloff);
}

// 0x00525130
mcConditions::mcConditions()
{
	FogColor.Set(1.0f, 1.0f, 1.0f);
	FogStart = 200.0f;
	FogEnd = 300.0f;
	FogThreshold = 1.0f;
	FogClamp = 1.0f;
	IndoorFogColor.Set(1.0f, 1.0f, 1.0f);
	IndoorFogStart = 200.0f;
	IndoorFogEnd = 300.0f;
	IndoorFogThreshold = 1.0f;
	IndoorFogClamp = 1.0f;
	LightFogScale = 1.0f;
	AmbientTweakConstant = 0.1f;
	AmbientTweakRadius = 40.0f;
	ReflBkColor.Set(0.0f, 0.0f, 0.0f, 1.0f);
	ReflDist = 200.0f;
	Unknown68 = true;
	LightGlowIntensity = 0.7f;
	LightGlowSize = 10.0f;
	FlareOn = true;
	FlareIntensity = 0.5f;
	FlareSize = 10.0f;
	FlareDistance = 70.0f;
	Unknown84 = true;
	AmbientLight.Set(0.1f, 0.1f, 0.1f, 0.0f);
	DirectionalLightDirection.Set(0.0f, -1.0f, 0.0f);
	DirectionalLightColor.Set(0.1f, 0.1f, 0.1f, 0.0f);
	LightAttenuation = 1.0f;
	LightFalloff = 1.0f;
	AmbientVehicleModifier = 1.0f;
}
