// The file name is mcSwPtx.cpp; the names are ours.
#ifndef MCEFFECTS_SWPTX_H
#define MCEFFECTS_SWPTX_H

#include "data/fileio.h"
#include "swptx/system.h"
#include "vector/matrix34.h"
#include "vector/vector2.h"
#include "vector/vector4.h"

class gfxTexture;

// All particle systems of the city. They are updated and drawn together.
class mcSwPtx {
public:
	enum { MaxSystems = 256 };

	mcSwPtx();

	static mcSwPtx *Create();                                // 0x00503150
	static void Destroy();                               // 0x00503A90

	swPtxSystem *Add(const char *rule, int count);       // 0x005032C0, makes one
	swPtxSystemBase *Add(swPtxSystemBase *system);       // 0x005032A0
	void Remove(swPtxSystemBase *system);                // 0x005031B0, and deletes it
	void Update();                                       // 0x00503220
	void Draw();                                         // 0x00503180

	bool Birth;                                          // +0x00, whether the trails add particles in this frame
	swPtxSystemBase *Systems[MaxSystems];                // +0x04
	int Count;                                           // +0x404
};

extern mcSwPtx *SWPTX;

// How a trail on the water grows and fades. FileIO is not written, so the values are always those of the constructor.
class mcWaterTrailTune : public parFileIO {
public:
	mcWaterTrailTune();                                  // 0x00503320
	~mcWaterTrailTune() {}

	float Size;                                          // +0x0C, at the start
	Vector2 SizeRate;                                    // +0x10, for each second
	Vector4 Color;                                       // +0x18
	Vector4 ColorRate;                                   // +0x28, for each second
};

// The rings that a car leaves on the water.
class mcRipples {
public:
	enum { Num = 32 };

	mcRipples();                                         // 0x005037B0
	~mcRipples();                                        // 0x00503820

	void Update(const Matrix34 &matrix, bool active, float amount);	// 0x00503840

	gfxTexture *Texture;                                 // +0x000
	mcWaterTrailTune Tune;                               // +0x004
	Vector3 Positions[Num];                              // +0x03C
	Vector4 Directions[Num];                             // +0x1BC, the size in w
	Vector4 Colors[Num];                                 // +0x3BC
	int Next;                                            // +0x5BC
};

// The water that a wheel throws up: particles at the last places where the wheel was.
class mcWaterTrail {
public:
	enum { Num = 4 };

	mcWaterTrail();                                      // 0x00503AE0
	virtual ~mcWaterTrail();                             // 0x00503370
	virtual void Draw() {}
	virtual void Update(Matrix34 matrix, bool active, float amount);	// 0x005033C0

	swPtxSystem *System;                                 // +0x004
	Matrix34 Unknown08;
	Matrix34 Matrices[Num];                              // +0x038
	gfxTexture *Texture;                                 // +0x0F8
	mcWaterTrailTune Tune;                               // +0x0FC
	Vector3 Positions[Num];                              // +0x134
	Vector2 Sizes[Num];                                  // +0x164
	Vector4 Colors[Num];                                 // +0x184
	int Next;                                            // +0x1C4
	float BirthCount;                                    // +0x1C8, the part of the next particle
};

#endif
