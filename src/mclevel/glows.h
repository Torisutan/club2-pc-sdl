// glows.cpp, mcGlow, glowCondition and the names in the FileIO functions are in the exe. The others are ours.
#ifndef MCLEVEL_GLOWS_H
#define MCLEVEL_GLOWS_H

#include "data/fileio.h"
#include "vector/matrix34.h"
#include "vector/matrix44.h"
#include "vector/vector4.h"

class gfxModel;
class gfxTexture;
class mcLightType;

// How the weather changes the glows of a city.
class glowCondition : public parFileIO {
public:
	glowCondition();                                     // 0x0051A090
	glowCondition(const char *city, const char *condition);	// 0x0051D1B0

	virtual void FileIO(datParser &parser);              // 0x0051A0C0
	virtual const char *GetClassName();                  // 0x0051A0B0
	virtual const char *GetDirName() { return "tune/effects"; }

	void Reset();                                        // 0x0051A000
	void SetName(const char *city, const char *condition);	// 0x0051A190
	void Average(const glowCondition &a, const glowCondition &b);	// 0x0051B3D0
	void Lerp(float t, const glowCondition &a, const glowCondition &b);	// 0x0051B720
	void Blend(float foggy, float bright, const glowCondition &clear, const glowCondition &foggyCondition, const glowCondition &brightCondition);	// 0x0051E160

	Vector4 SoftGlowAdd;                                 // +0x0C
	Vector4 SoftGlowMultiply;                            // +0x1C
	float SoftGlowScale;                                 // +0x2C
	Vector4 StarAdd;                                     // +0x30
	Vector4 StarMultiply;                                // +0x40
	float StarScale;                                     // +0x50
	Vector4 ConeAdd;                                     // +0x54
	Vector4 ConeMultiply;                                // +0x64
	float ConeScale;                                     // +0x74
	Vector4 StripeAdd;                                   // +0x78
	Vector4 StripeMultiply;                              // +0x88
	float StripeScale;                                   // +0x98
};

// One light that is seen in the current frame.
struct glowInstance {
	enum { STAR = 1, SOFT_GLOW = 2, STRIPE = 4, CONE = 8, ROAD = 0x10 };

	glowInstance();                                      // 0x0051B2F0

	// Our name.
	void SetOffsets(float star, float softGlow, float cone)
	{
		ConeOffset = cone;
		SoftGlowOffset = softGlow;
		StarOffset = star;
	}

	Matrix34 Matrix;                                     // +0x00
	bool Directional;                                    // +0x30, not seen from behind
	bool GrowsWithDistance;                              // +0x31, a guess
	int Flags;                                           // +0x34, what is drawn
	Vector4 StarColor;                                   // +0x38
	Vector4 SoftGlowColor;                               // +0x48
	Vector4 ConeColor;                                   // +0x58
	Vector4 StripeColor;                                 // +0x68
	Vector4 RoadColor;                                   // +0x78
	float StarSize;                                      // +0x88
	float SoftGlowSize;                                  // +0x8C
	float ConeSize;                                      // +0x90
	float Unknown94;                                     // +0x94
	float StripeWidth;                                   // +0x98
	float StripeHeight;                                  // +0x9C
	float RoadWidth;                                     // +0xA0
	float RoadLength;                                    // +0xA4
	float RoadOffset;                                    // +0xA8
	float StarOffset;                                    // +0xAC, upwards
	float SoftGlowOffset;                                // +0xB0
	float ConeOffset;                                    // +0xB4
	bool InCity;                                         // +0xB8, a light of the city, with another star
	float Scale;                                         // +0xBC
	float Intensity;                                     // +0xC0
	float Distance;                                      // +0xC4, from the camera
};

// A small copy of a part of the screen.
struct glowSample {
	gfxTexture *Texture;
	int Left, Top;
	int Width, Height;
};

// Draws the glow of the lights in the city and on the cars, and that of the sun.
class mcGlow : public parFileIO {
public:
	mcGlow();                                            // 0x0051D270
	virtual ~mcGlow();                                   // 0x0051A1D0

	virtual void FileIO(datParser &parser);              // 0x0051A500
	virtual const char *GetClassName();                  // 0x0051A220
	virtual const char *GetDirName() { return "tune/effects"; }

	void Init();                                         // 0x0051A230
	void Free();                                         // 0x0051A350
	void LoadConditions(const char *city, const char *timeOfDay, const char *weather);
	void FreeConditions();
	void UpdateCamera();                                 // 0x0051CEB0
	void DrawRoadLights();                               // 0x0051BD20, their light on the road, a guess
	void DrawGlows();                                    // 0x0051E4C0
	void AddGlow(const Matrix34 &matrix, const Vector4 &color, float size, bool directional, int flags, float roadWidth, float roadLength, float roadOffset);
	void DrawBeam(const Matrix34 &matrix, Vector4 color);	// 0x0051C3F0, the searchlight of a helicopter
	void AddGlow(const Matrix34 &matrix, const Vector4 &color);	// 0x0051CD10
	void AddBrightGlow(const Matrix34 &matrix, const Vector4 &color);	// 0x0051C720
	void AddCityLight(const Matrix34 &matrix, const mcLightType *type, bool on);	// 0x0051E200
	// The lights of a car: a matrix for each, from the car.
	void AddHeadlights(const Matrix34 &car, const Matrix34 *lights, int count);	// 0x0051CE90
	void AddHeadlights(const Matrix34 &car, const Matrix34 *lights, int count, const Vector4 *colors, bool);	// 0x0051C8D0
	void AddRoadLights(gfxTexture *texture, const Matrix34 &car, int count, const Matrix34 *lights, float width, float length, float offset, const Vector4 &color, bool directional);	// 0x0051CED0
	void AddLights(gfxTexture *texture, const Matrix34 &car, int count, const Matrix34 *lights, float size, const Vector4 &color, bool grow, bool, bool);	// 0x0051D020
	void AddTailLights(const Matrix34 &car, const Matrix34 *lights, int count);	// 0x0051F4E0
	void AddTailLights(const Matrix34 &car, const Matrix34 *lights, int count, float brake, int);	// 0x0051F220, brake: 0 to 1
	void AddBrakeLights(const Matrix34 &car, const Matrix34 *lights, int count);	// 0x0051F500
	void AddBrakeLights(const Matrix34 &car, const Matrix34 *lights, int count, int);	// 0x0051EF30
	void DrawFlare(const Matrix34 &matrix, const Vector4 &color, float size, float maskSize, gfxTexture *texture, int count);	// 0x0051D660
	void DrawSun(float, float, float, float, float, float);	// 0x0051DDD0

	int Unknown0C;
	glowCondition *Foggy;                                // +0x10
	glowCondition *Bright;                               // +0x14
	glowCondition *Clear;                                // +0x18
	float CurrentFoggyVal;                               // +0x1C
	float CurrentBrightVal;                              // +0x20
	int NumStars;                                        // +0x24
	int NumSoftGlows;                                    // +0x28
	int NumCones;                                        // +0x2C
	int NumCityStars;                                    // +0x30
	int NumStripes;                                      // +0x34
	int NumGlows;                                        // +0x38
	int NumDrawn;                                        // +0x3C, of the last frame
	int NumRoadLights;                                   // +0x40
	Vector4 SunColor1;                                   // +0x44
	Vector4 SunColor2;                                   // +0x54
	float SunSize1;                                      // +0x64
	float SunSize2;                                      // +0x68
	float SunRot;                                        // +0x6C
	float SunElevation;                                  // +0x70
	int NumDownSamples;                                  // +0x74
	gfxTexture *DownSamples[5];                          // +0x78
	Matrix34 Camera;                                     // +0x8C
	Matrix44 Composite;                                  // +0xBC
	bool UnknownFC;                                      // +0xFC
	int Unknown100;
	gfxTexture *HeadlightGlow;                           // +0x104
	gfxTexture *HeadlightStar;                           // +0x108
	gfxTexture *RearlightGlow;                           // +0x10C
	gfxTexture *RearlightGlow2;                          // +0x110
	gfxTexture *GlowCone;                                // +0x114
	gfxTexture *GlowStar;                                // +0x118
	gfxTexture *LightGlow;                               // +0x11C
	gfxModel *LightReflection;                           // +0x120
	float TailLightStarSize;                             // +0x124
	float TailLightGlowSize;                             // +0x128
	float BrakeLightStarSize;                            // +0x12C
	float BrakeLightGlowSize;                            // +0x130
	float HeadLightStarSize;                             // +0x134
	float HeadLightGlowSize;                             // +0x138
	float TurnSignalStarSize;                            // +0x13C
	float TurnSignalGlowSize;                            // +0x140
	Vector4 TailLightColor;                              // +0x144
	Vector4 HeadLightColor;                              // +0x154
	Vector4 BrakeLightColor;                             // +0x164
	Vector4 TurnSignalColor;                             // +0x174
	float Fov;                                           // +0x184, how narrow the glows are
	float DistMod;                                       // +0x188
	gfxTexture *Unknown18C;
	bool Unknown190;                                     // +0x190, shows the textures of the sun's glow, a guess
	bool Unknown191;
	bool Unknown192;                                     // +0x192, the lights of the cars are drawn with the others
	glowInstance Glows[350];                             // +0x194

	static float DrawDistance;                           // 0x00662E68, from here on nothing is drawn

private:
	// Copies the rectangle of the screen into smaller and smaller textures.
	void DownSample(int left, int top, int right, int bottom, glowSample *sample, int count);	// 0x0051A740
	// Draws a square at the light into the alpha of the screen, where nothing is in front of it, and samples it.
	void DrawMask(const Matrix34 &matrix, float width, float height, glowSample *sample, int count);	// 0x0051AA80
	void ComputeIntensity(glowInstance &glow);           // 0x0051C1F0
	void Add(const glowInstance &glow);                  // 0x0051B9D0
};

extern mcGlow *GLOWS;                                    // 0x006C2640

#endif
