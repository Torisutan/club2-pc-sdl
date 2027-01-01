// Names: asBirthRule in OpenMM2, code/midtown2/arts7/asbirthrule.h (GPL-3.0), the Midtown Madness 2 linker map and
// the names of the values in the exe.
#ifndef FX_BIRTH_H
#define FX_BIRTH_H

#include "data/fileio.h"
#include "vector/vector3.h"

class fxParticles;
struct asSparkInfo;
struct asSparkPos;

// How new particles start. The Var members are the width of the random part.
class asBirthRule : public parFileIO {
public:
	enum { FLAG_RANDOM_FRAME = 1, FLAG_BOUNCE = 2, FLAG_ANIMATE = 4, FLAG_STICK = 8, FLAG_SHADOW = 16 };	// our names

	asBirthRule();

	virtual void FileIO(datParser &parser);
	virtual const char *GetDirName();
	virtual const char *GetClassName();

	void InitSpark(asSparkInfo *spark, fxParticles &particles, int index);

	Vector3 Position;                                    // +0x0C
	Vector3 PositionVar;                                 // +0x18
	Vector3 Velocity;                                    // +0x24
	Vector3 VelocityVar;                                 // +0x30
	float Life;                                          // +0x3C
	float LifeVar;                                       // +0x40
	float Mass;                                          // +0x44
	float MassVar;                                       // +0x48
	float Radius;                                        // +0x4C
	float RadiusVar;                                     // +0x50
	float DRadius;                                       // +0x54
	float DRadiusVar;                                    // +0x58
	float Drag;                                          // +0x5C
	float DragVar;                                       // +0x60
	float Damp;                                          // +0x64
	float DampVar;                                       // +0x68
	float SpewRate;                                      // +0x6C
	float SpewTimeLimit;                                 // +0x70
	float Gravity;                                       // +0x74
	float Height;                                        // +0x78
	float Intensity;                                     // +0x7C
	unsigned char Color[4];                              // +0x80
	int DAlpha;                                          // +0x84
	int DAlphaVar;                                       // +0x88
	int DRotation;                                       // +0x8C
	int DRotationVar;                                    // +0x90
	int TexFrameStart;                                   // +0x94
	int TexFrameEnd;                                     // +0x98
	int InitialBlast;                                    // +0x9C
	int BirthFlags;                                      // +0xA0
	void (*OnSparkAdded)(asSparkInfo *info, asSparkPos *pos);	// +0xA4
};

#endif
