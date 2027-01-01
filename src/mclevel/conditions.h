// The names of the values come from what FileIO writes. The class name and the file name are ours; the code is between hood.cpp and
// starfield.cpp in the exe.
#ifndef MCLEVEL_CONDITIONS_H
#define MCLEVEL_CONDITIONS_H

#include "data/fileio.h"
#include "vector/vector3.h"
#include "vector/vector4.h"

// The fog and the light of a city at one time of day and in one weather.
class mcConditions : public parFileIO {
public:
	mcConditions();                                      // 0x00525130

	void Init(const char *name);                         // 0x00524E90
	void Free();                                         // 0x00524EA0
	virtual void FileIO(datParser &parser);              // 0x00524EB0

	Vector3 FogColor;                                    // +0x0C
	float FogStart;                                      // +0x18
	float FogEnd;                                        // +0x1C
	float FogThreshold;                                  // +0x20
	float FogClamp;                                      // +0x24
	float LightFogScale;                                 // +0x28
	Vector3 IndoorFogColor;                              // +0x2C
	float IndoorFogStart;                                // +0x38
	float IndoorFogEnd;                                  // +0x3C
	float IndoorFogThreshold;                            // +0x40
	float IndoorFogClamp;                                // +0x44
	float AmbientTweakConstant;                          // +0x48, how strong the lights of the city are
	float AmbientTweakRadius;                            // +0x4C, how far they reach
	float AmbientVehicleModifier;                        // +0x50
	Vector4 ReflBkColor;                                 // +0x54
	float ReflDist;                                      // +0x64
	bool Unknown68;                                      // +0x68
	float LightGlowIntensity;                            // +0x6C
	float LightGlowSize;                                 // +0x70
	bool FlareOn;                                        // +0x74
	float FlareIntensity;                                // +0x78
	float FlareSize;                                     // +0x7C
	float FlareDistance;                                 // +0x80
	bool Unknown84;                                      // +0x84
	Vector4 AmbientLight;                                // +0x88
	Vector3 DirectionalLightDirection;                   // +0x98
	Vector4 DirectionalLightColor;                       // +0xA4
	float LightAttenuation;                              // +0xB4
	float LightFalloff;                                  // +0xB8
};

#endif
