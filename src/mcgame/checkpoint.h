// The file name is checkpoint.c. mcCP and the names of its colors, rates and sizes are in the exe (FileIO, 0x00494B20). The other
// names are ours.
#ifndef MCGAME_CHECKPOINT_H
#define MCGAME_CHECKPOINT_H

#include "data/fileio.h"
#include "gfx/material.h"
#include "vector/matrix34.h"
#include "vector/vector4.h"

struct mcCheckpoint;

// How a kind of checkpoint looks. Each has a file in tune/checkpoint.
class mcCP : public parFileIO {
public:
	enum { NORMAL, ACTIVE, FINAL, UNORDERED, CTF_PICKUP, CTF_DROPOFF, NumKinds };	// after the names of the files

	mcCP();
	virtual ~mcCP() {}

	virtual void FileIO(datParser &parser);
	virtual const char *GetDirName();
	virtual const char *GetClassName();

	void SetUnknown08() { Unknown08 |= 1; }

	int Unknown0C;
	Vector4 m_lineStartColor;                            // +0x10
	Vector4 m_lineEndColor;                              // +0x20
	Vector4 m_lightColor;                                // +0x30
	Vector4 m_smoke1Color;                               // +0x40
	Vector4 m_smoke2Color;                               // +0x50
	Vector4 m_innerDiscColor1;                           // +0x60, in the middle
	Vector4 m_innerDiscColor2;                           // +0x70, at the edge
	Vector4 m_outerDiscColor1;                           // +0x80
	Vector4 m_outerDiscColor2;                           // +0x90
	float m_smokeRate;                                   // +0xA0
	float m_iconScale;                                   // +0xA4
	float m_iconHeight;                                  // +0xA8
	Vector4 m_iconColor;                                 // +0xAC
	gfxMaterial UnknownBC;                               // +0xBC
	gfxMaterial Unknown100;                              // +0x100
};

// What the players see of a checkpoint.
class mcCheckpointMarker {
public:
	mcCheckpointMarker();
	~mcCheckpointMarker();                               // merged with others at 0x005C3560

	void SetPosition(const Vector3 &position) { Matrix.Identity(); Matrix.d.Set(position); FindGround(); }
	void FindGround();
	void Draw(int player);                               // 0x004932F0
	void Reset();
	void Update();
	void SetState(int player, int state) { State[player] = state; StateTime[player] = 0.0f; }
	void SetLightHeight(float height) { LightHeight = height; }
	void SetLightRadius(float radius) { LightRadius = radius; }

	// What a player sees of it. Hit is followed by hidden, appearing by shown.
	enum { STATE_SHOWN, STATE_HIT, STATE_APPEARING, STATE_HIDDEN };

	Matrix34 Matrix;                                     // +0x00
	float Height;                                        // +0x30
	float Radius;                                        // +0x34
	float Unknown38;                                     // +0x38
	mcCheckpointMarker *Next;                            // +0x3C, 0 for the last one
	int Unknown40[10];
	mcCP *Look;                                          // +0x68
	int LookIndex;                                       // +0x6C, of Look: NORMAL and so on
	float LightRadius;                                   // +0x70, these two are for a marker without a checkpoint
	float LightHeight;                                   // +0x74
	int State[8];                                        // +0x78, for each player
	float StateTime[8];                                  // +0x98, 0 to 1
	mcCheckpoint *Checkpoint;                            // +0xB8
	Matrix34 Ground;                                     // +0xBC, b is the normal of the street under it

private:
	void UpdateStates();
	float GetVisibility(int player);                     // 0 to 1
	bool IsNext(int player);                             // the one that the player has to go to
	mcCP *ChooseLook(int player);
};

void FUN_00493290();                                     // sets the alpha of the whole frame to 0, before the markers: some of them blend with it

// The light over a goal. flag: it is one to pick up. ctf: of the race for the flag. Our names.
void DrawGoal(const Vector3 &position, float height, float radius, bool flag, bool ctf);	// 0x004922F0

void LoadCheckpointModels();
void FreeCheckpointModels();

#endif
