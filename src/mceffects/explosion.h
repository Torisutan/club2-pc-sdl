// The file name follows explosion.cpp, all names are ours.
#ifndef MCEFFECTS_EXPLOSION_H
#define MCEFFECTS_EXPLOSION_H

#include "gfx/sprites.h"
#include "vector/matrix34.h"
#include "vector/vector3.h"

class gfxModel;
class gfxTexture;

class mcExplosion;

// The fire ball.
class mcExplosionParticles {
public:
	enum { Max = 64 };

	void Load();
	void Free();
	void Update();
	void Draw();

	Vector3 Positions[Max];                              // +0x000, x and y in a circle, z the angle around the y axis
	gfxSprite Sprites[Max];                              // +0x300
	gfxSpriteFrame Frames[Max];                          // +0x800
	float Unknown880[Max];
	float LifeOffsets[Max];                              // +0x980
	gfxTexture *Texture;                                 // +0xA80
	Matrix34 Matrix;                                     // +0xA84
	int Count;                                           // +0xAB4
	float RiseSpeed;                                     // +0xAB8
	mcExplosion *Owner;                                  // +0xABC
	float Radius;                                        // +0xAC0
};

// The flash at the start.
class mcExplosionGlow {
public:
	mcExplosionGlow();

	void Load();
	void Free();
	void Update();
	void Draw();

	float Alpha;                                         // +0x00
	gfxTexture *Texture;                                 // +0x04
	Vector3 Offset;                                      // +0x08
	float Size;                                          // +0x14
	mcExplosion *Owner;                                  // +0x18
};

// The sparks and the pieces that fly away.
class mcExplosionDebris {
public:
	mcExplosionDebris();

	void Update();

	mcExplosion *Owner;                                  // +0x00
};

// The shock wave.
class mcExplosionSphere {
public:
	mcExplosionSphere();

	void Load();
	void Free();
	void Draw();

	int Unknown00[4];
	mcExplosion *Owner;                                  // +0x10
	gfxModel *Model;                                     // +0x14
};

// Not used.
struct mcExplosionUnknown4C {
	int Unknown00[23];
	mcExplosion *Owner;                                  // +0x5C
};

class mcExplosion {
public:
	enum { MaxActive = 8 };
	enum { PARTICLES = 1, DEBRIS = 2, GLOW = 4, SPHERE = 8 };	// Flags: what it has

	mcExplosion();
	~mcExplosion();

	void Init();
	void Free();
	void Update();
	void Draw();

	float GetAge() const { return Time / Life; }
	float GetSize() const { return Size; }

	Matrix34 Matrix;                                     // +0x00
	float Speed;                                         // +0x30
	float Size;                                          // +0x34
	int Flags;                                           // +0x38
	float Life;                                          // +0x3C
	float Time;                                          // +0x40
	bool Active;                                         // +0x44
	mcExplosionParticles *Particles;                     // +0x48
	mcExplosionUnknown4C *Unknown4C;                     // +0x4C
	mcExplosionGlow *Glow;                               // +0x50
	mcExplosionDebris *Debris;                           // +0x54
	mcExplosionSphere *Sphere;                           // +0x58
};

#endif
