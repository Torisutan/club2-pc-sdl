// The file name is glass.cpp. The names are ours.
#ifndef MCEFFECTS_GLASS_H
#define MCEFFECTS_GLASS_H

#include "vector/matrix34.h"
#include "vector/vector2.h"

class mcBanger;

// A pane of glass that breaks.
class mcGlass {
public:
	mcGlass(const mcBanger *banger);                     // 0x0050F520

	void InitLight();                                    // 0x00511990
	void Shatter();                                      // 0x0050F590
	void Draw();                                         // 0x00510BF0

	Matrix34 Matrix;                                     // +0x00
	int Slot;                                            // +0x30, of its pieces
	unsigned int Color;                                  // +0x34, of the light where the banger stands
	Vector3 Impact;                                      // +0x38, where it was hit, from its middle
	float ImpactRadius;                                  // +0x44, the pieces within it fly with the thing that hit the pane
	Vector3 ImpactVelocity;                              // +0x48
	const mcBanger *Banger;                              // +0x54
	int Unknown58;
	mcGlass *Next;                                       // +0x5C
};

// One of the pieces of a pane that broke.
struct mcGlassPiece {
	Matrix34 Matrix;                                     // +0x00, d is its middle
	Vector3 Unknown30;
	Vector3 Corners[4];                                  // +0x3C, from its middle
	Vector2 TexCoords[4];                                // +0x6C
	int Unknown8C;
};

// The panes of glass that can break.
class mcGlassMgr {
public:
	mcGlassMgr();

	void Destroy();                                      // 0x00511B80
	mcGlass *Find(const mcBanger *banger);               // 0x0050F4F0
	void Add(const mcBanger *banger);                    // 0x00511A00
	void InitLights();                                   // 0x00511A40
	void Draw();                                         // 0x00511A60

	mcGlass *First;                                      // +0x00
};

extern mcGlassMgr *GLASSMGR;

inline mcGlassMgr::mcGlassMgr()
{
	First = 0;
	GLASSMGR = this;
}

#endif
