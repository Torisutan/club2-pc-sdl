// The code is from 0x00513F10 to 0x005150FF. The names are ours, the settings are named after the strings in FileIO.
#ifndef MCEFFECTS_SLIPSTREAM_H
#define MCEFFECTS_SLIPSTREAM_H

#include "vector/matrix34.h"
#include "vector/vector3.h"
#include "vector/vector4.h"

class datParser;
class gfxModel;
class gfxTexture;
class swPtxSystem;
class vehCarSim;

// The trails behind a car that is in a slipstream or uses the turbo that it got there, and the smoke of its tyres.
class mcSlipstreamEffect {
public:
	enum { MaxTrails = 4, MaxTrailLength = 64, NumParticles = 128 };

	mcSlipstreamEffect();                                // 0x00514780
	~mcSlipstreamEffect();                               // 0x00513F10

	void Init(vehCarSim *carSim);                        // 0x00513FC0
	void LoadModels(const char *carName);                // 0x00514810
	void Reset();                                        // 0x00513FA0
	void Update(mcSlipstreamEffect *effect);             // 0x00514960, the parameter is that of the first player, or 0
	void Draw();                                         // 0x00514AE0
	void FileIO(datParser &parser);                      // 0x00513F50
	void SetAlpha(float alpha);                          // 0x005140C0

	float BirthCount;                                    // +0x000, the part of the next particle
	float BurnoutTime;                                   // +0x004
	float SmokeSize;                                     // +0x008
	Vector4 SmokeStartColor;                             // +0x00C
	Vector4 SmokeEndColor;                               // +0x01C
	bool AlwaysOn;                                       // +0x02C
	swPtxSystem *Smoke;                                  // +0x030
	int Unknown034[4];
	Matrix34 Trails[MaxTrails];                          // +0x044, where they start on the car
	int NumTrails;                                       // +0x104
	gfxTexture *TrailTexture;                            // +0x108
	gfxTexture *SmokeTexture;                            // +0x10C
	float Alpha;                                         // +0x110, 0 to 1
	vehCarSim *CarSim;                                   // +0x114
	int Unknown118;
	int Unknown11C;
	int TrailLength;                                     // +0x120
	int Next[MaxTrails];                                 // +0x124
	Vector3 Positions[MaxTrails][MaxTrailLength];        // +0x134
	float TextureOffset;                                 // +0xD34, moves with the speed
	int NumModels;                                       // +0xD38
	Vector3 ModelPoints[MaxTrails];                      // +0xD3C
	gfxModel *Models[MaxTrails];                         // +0xD6C
	mcSlipstreamEffect *Unknown0D7C;

private:
	void AddTrail(const Matrix34 &matrix);               // 0x00514050
	void UpdateSmoke();                                  // 0x00514110
};

#endif
