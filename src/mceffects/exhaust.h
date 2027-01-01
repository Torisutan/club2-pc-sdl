// The class name is in the exe, and the names of the settings are (sm_ and the member's name). The file name and the other names are ours.
#ifndef MCEFFECTS_EXHAUST_H
#define MCEFFECTS_EXHAUST_H

#include "data/fileio.h"
#include "gfx/sprites.h"
#include "vector/matrix34.h"
#include "vector/vector3.h"
#include "vector/vector4.h"

class gfxModel;
class gfxTexture;
class vehCarSim;

// The flames from the exhaust pipes while the turbo is on.
class mcExhaust : public parFileIO {
public:
	enum { MaxPipes = 2, MaxGlowDots = 16 };

	mcExhaust();                                         // 0x00513E30
	virtual ~mcExhaust();                                // 0x00513E00

	virtual void FileIO(datParser &parser);              // 0x00513D40
	virtual const char *GetClassName();                  // 0x00513E20
	virtual const char *GetDirName() { return "tune/vehicle"; }

	void Init(vehCarSim *carSim, const char *name);      // 0x00513410
	void AddPipe(const Matrix34 &matrix, gfxModel *model);	// 0x005134D0
	void Start(float time, float size);                  // 0x00513550
	void Update();                                       // 0x00513570
	void Draw();                                         // 0x00513910

	int Unknown00C;
	gfxTexture *Texture;                                 // +0x010
	gfxSprite Dots[MaxGlowDots];                         // +0x014
	gfxSpriteFrame DotFrames[MaxGlowDots];               // +0x154
	unsigned int Colors[MaxGlowDots];                    // +0x174
	int Unknown1B4[64];
	int Unknown2B4;
	vehCarSim *CarSim;                                   // +0x2B8
	short NumPipes;                                      // +0x2BC
	float Time;                                          // +0x2C0, until the flames go out
	float TargetSize;                                    // +0x2C4
	gfxModel *Models[MaxPipes];                          // +0x2C8
	Matrix34 Pipes[MaxPipes];                            // +0x2D0
	Vector3 Size;                                        // +0x330, goes to TargetSize
	int Unknown33C;
	Vector4 Color;                                       // +0x340
	float RotRate;                                       // +0x350
	bool AlwaysOn;                                       // +0x354
	float GlowSpacing;                                   // +0x358
	int NumGlowDots;                                     // +0x35C
	float GlowStartSize;                                 // +0x360
	float GlowEndSize;                                   // +0x364
	Vector4 GlowColorStart;                              // +0x368
	Vector4 GlowColorEnd;                                // +0x378, a guess
	float DotOffset;                                     // +0x388
};

#endif
