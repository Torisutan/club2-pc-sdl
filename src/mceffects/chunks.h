// The file name is chunks.cpp; the names are ours.
#ifndef MCEFFECTS_CHUNKS_H
#define MCEFFECTS_CHUNKS_H

#include "vector/quaternion.h"
#include "vector/vector3.h"

class gfxPlainModel;
class gfxTexture;
class Matrix34;

// Three values in 16 bytes. Its copies are made as a whole.
class mcChunkVector {
public:
	void Set(float X, float Y, float Z) { x = X; y = Y; z = Z; }
	void Add(const mcChunkVector &v) { x += v.x; y += v.y; z += v.z; }
	void Normalize(const mcChunkVector &v)
	{
		float scale = v.InvMag();
		Set(v.x * scale, v.y * scale, v.z * scale);
		w = 1.0f;
	}
	float InvMag() const { float mag2 = Mag2(x, y, z); return mag2 != 0.0f ? 1.0f / sqrtf(mag2) : 0.0f; }

	float GetX() const { mcChunkVector v = *this; return v.x; }
	float GetY() const { mcChunkVector v = *this; return v.y; }
	float GetZ() const { mcChunkVector v = *this; return v.z; }

	float x, y, z, w;
};

// A quaternion with functions that only this file uses.
class mcChunkRotation : public Quaternion {
public:
	mcChunkRotation() {}
	mcChunkRotation(float X, float Y, float Z, float W) { Set(X, Y, Z, W); }
	mcChunkRotation(const Quaternion &q) { Set(q); }

	void Multiply(const mcChunkRotation &a, const mcChunkRotation &b);	// 0x00503E20
	void SetAxisAngle(const mcChunkVector &axis, float cosine, float sine);	// 0x00503EB0, those of half the angle
};

// Pieces of one kind that fly through the air. New ones take the place of the oldest.
class mcChunks {
public:
	enum { Num = 127 };

	struct Transform {
		mcChunkRotation Rotation;                        // +0x00
		mcChunkVector Position;                          // +0x10
	};
	struct State {
		int Unknown00[4];
		Vector3 Velocity;                                // +0x10
		mcChunkRotation Spin;                            // +0x1C, for each frame
		float GroundY;                                   // +0x2C, a guess, not used
		float Life;                                      // +0x30, in seconds
	};

	mcChunks();                                          // 0x00504BF0

	virtual void Update(float seconds);                  // 0x005042E0
	virtual void Draw();                                 // 0x005043A0

	void Reset();                                        // 0x00504010
	// Var is the largest difference of the velocity.
	void Add(int count, float life, const Vector3 &position, const Vector3 &velocity, const Vector3 &velocityVar, float groundY, float size);

	gfxPlainModel *Model;                                // +0x0004, not loaded: 0
	Transform Transforms[Num];                           // +0x0008
	State States[Num];                                   // +0x0FE8
	int Next;                                            // +0x29B4
	int ActiveCount;                                     // +0x29B8
};

// The tracks of bullets, short lines in the direction in which they fly.
class mcTracers : public mcChunks {
public:
	mcTracers();                                         // 0x00504CB0
	virtual void Update(float seconds);                  // 0x005044E0
	virtual void Draw();                                 // 0x00504CE0
	virtual ~mcTracers();                                // 0x00504CD0

	void Load();                                         // 0x00504490
	void Free();                                         // 0x005044B0
	void DrawLines();                                    // 0x00504730
	void Add(int count, float life, const Vector3 &position, const Vector3 &velocity);	// 0x00504A50

	gfxTexture *Texture;                                 // +0x29BC
	int Unknown29C0[Num][4];
};

// The pieces that fly off when something breaks.
class mcChunkMgr {
public:
	enum { NumKinds = 5 };

	mcChunkMgr();                                        // 0x00504D10

	void Load();                                         // 0x00504AA0
	void Destroy();                                      // 0x00504D70, deletes this

	void Update();                                       // 0x00503F60
	void Reset();                                        // 0x00504B30
	void Draw();                                         // 0x00503FA0

	// Kinds: a bit for each kind, which get the same number of pieces.
	void Add(int count, float life, const Vector3 &position, const Vector3 &velocity, const Vector3 &velocityVar, float groundY, float size,
		int kinds);                                      // 0x00504B60

	gfxPlainModel *Models[NumKinds];                     // +0x00000
	mcChunks Chunks[NumKinds];                           // +0x00014
	int Unknown0D0C0;
	mcTracers Tracers;                                   // +0x0D0C4
};

extern mcChunkMgr *CHUNKMGR;

#endif
