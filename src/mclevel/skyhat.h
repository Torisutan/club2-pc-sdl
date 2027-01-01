// The file name is skyhat.cpp. The names are ours, except those that FileIO writes.
#ifndef MCLEVEL_SKYHAT_H
#define MCLEVEL_SKYHAT_H

#include <math.h>
#include "data/fileio.h"
#include "data/timemgr.h"
#include "vector/mathutil.h"
#include "vector/vector3.h"
#include "vector/vector4.h"

class Matrix34;
class gfxModel;
class mcSoundFx;
class mcStarfield;

// The sky, with its clouds and lightning.
class mcSkyhat : public parFileIO {
public:
	enum { MAX_LAYERS = 8 };

	mcSkyhat();                                          // 0x00520140
	virtual ~mcSkyhat();                                 // 0x00520270
	virtual void FileIO(datParser &parser);              // 0x00520B00

	void Init(const char *path, int city, int timeOfDay, int weather);	// 0x00520CE0
	void Reset();                                        // 0x00520280
	void Free();                                         // 0x005202A0
	void Update(float seconds);                          // 0x00520320
	void DrawClouds(const Matrix34 &camera);             // 0x005205A0, a guess
	void DrawSky(const Matrix34 &camera);                // 0x005208E0, a guess
	float GetLightningColor(Vector3 &color) const;       // 0x00520520, returns how bright it is
	void GetClearColor(Vector3 &color) const;            // 0x00520F00, brighter while there is lightning

private:
	// How bright the lightning is so many seconds after it began.
	float GetFlash(float time) const
	{
		return (time < 3.0f * PI / 40.0f ? ((float)cos(time * 40.0f) + 1.0f) * 0.5f : 0.0f) * LightningStrength;
	}

public:
	int NumLayers;                                       // +0x0C
	gfxModel *Layers[MAX_LAYERS];                        // +0x10
	float Angles[MAX_LAYERS];                            // +0x30, degrees
	float Speeds[MAX_LAYERS];                            // +0x50, layer0 and so on
	Vector3 Offset;                                      // +0x70
	float LightningStrength;                             // +0x7C
	float BoltDirections[3];                             // +0x80
	float BoltTop;                                       // +0x8C
	float BoltBottom;                                    // +0x90
	float BoltDist;                                      // +0x94
	Vector4 BoltStartColor;                              // +0x98
	Vector4 BoltEndColor;                                // +0xA8
	Vector3 GlowColor;                                   // +0xB8
	bool UnknownC4[3];                                   // +0xC4
	mcSoundFx *Thunder;                                  // +0xC8
	Vector3 ClearColor;                                  // +0xCC
	float LightningTime;                                 // +0xD8, when it began
	bool Lightning;                                      // +0xDC
	float ThunderDelay;                                  // +0xE0, until it is heard
	int BoltSeed;                                        // +0xE4
	float NextLightningTime;                             // +0xE8
	mcStarfield *Starfield;                              // +0xEC
	int Bolt;                                            // +0xF0, which one
};

#endif
