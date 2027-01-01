// The names are ours.
#ifndef SWPTX_SYSTEM_H
#define SWPTX_SYSTEM_H

#include "swptx/group.h"
#include "vector/vector3.h"

class gfxTexture;
class Matrix34;
class swPtxBirthRule;

class swPtxSystemBase {
public:
	virtual ~swPtxSystemBase();
	virtual void Draw(int drawMask) = 0;
	virtual void Update() = 0;
	virtual void Reset() = 0;
};

// A particle of a pool, with its own rule.
struct swPtxPoolParticle {
	swPtxPoolParticle();

	Vector3 Position;                                    // +0x00
	Vector3 Velocity;                                    // +0x0C
	float AgeRate;                                       // +0x18, 1 / its life in seconds
	float Age;                                           // +0x1C, 0 to 1, more if it is dead
	float RotateSpeed;                                   // +0x20
	swPtxBirthRule *Rule;                                // +0x24
	unsigned int ColorBirth;                             // +0x28
	unsigned int ColorDeath;                             // +0x2C
	float Depth;                                         // +0x30
	unsigned char Tile;                                  // +0x34
};

// Particles of many rules that share one texture. New ones take the place of the oldest.
class swPtxPool : public swPtxSystemBase {
public:
	swPtxPool(int count);
	~swPtxPool();

	virtual void Draw(int drawMask);
	virtual void Update();
	virtual void Reset();

	void Birth(const Vector3 &position, int count, swPtxBirthRule *rule);
	void Birth(const Vector3 &position, int count, const Matrix34 &matrix, swPtxBirthRule *rule);

	void SetTexture(gfxTexture *texture, int columns) { Texture = texture; Columns = columns; }	// our name

	swPtxPoolParticle *Particles;                        // +0x04
	swPtxPoolParticle **Visible;                         // +0x08, those in front of the camera
	swPtxPoolParticle **VisibleBlend2;                   // +0x0C, the same with blend set 2
	int Count;                                           // +0x10
	int Next;                                            // +0x14
	int VisibleCount;                                    // +0x18
	int VisibleBlend2Count;                              // +0x1C
	int Unknown20;
	int Unknown24;
	int ActiveCount;                                     // +0x28
	gfxTexture *Texture;                                 // +0x2C
	int Columns;                                         // +0x30, of tiles in the texture
};

// Particles with the same rule.
class swPtxSystem : public swPtxSystemBase {
public:
	swPtxSystem();
	~swPtxSystem();

	virtual void Draw(int drawMask);
	virtual void Update();
	virtual void Reset();
	virtual void Birth(int count);
	virtual void BirthRotated(int count, const Matrix34 &matrix);

	void Init(const char *rule, int count);
	void SetRule(const char *name);
	void SetCount(int count);
	swPtxParticle *GetParticle(int index);

	swPtxParticle *Active;                               // +0x04, the start of the list
	swPtxParticle *Oldest;                               // +0x08
	swPtxGroup *Group;                                   // +0x0C
	swPtxBirthRule *Rule;                                // +0x10
	unsigned short Count;                                // +0x14
	unsigned short MaxCount;                             // +0x16
	float SpewCount;                                     // +0x18, the part of the next particle
	Vector3 Position;                                    // +0x1C
	Vector3 Velocity;                                    // +0x28
	int Unknown34;

private:
	void InitParticle(swPtxParticle *particle);
	void DrawParticles();
};

#endif
