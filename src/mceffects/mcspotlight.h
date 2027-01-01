// The file name and the class name mcSpotlight are in the exe, and its settings have their names from the file. The other names are ours.
#ifndef MCEFFECTS_MCSPOTLIGHT_H
#define MCEFFECTS_MCSPOTLIGHT_H

#include "data/fileio.h"
#include "gfx/material.h"
#include "vector/matrix34.h"
#include "vector/vector4.h"

class gfxModel;

// The settings of a beam.
class mcSpotlight : public parFileIO {
public:
	mcSpotlight();                                       // 0x0050AEC0
	virtual ~mcSpotlight() {}

	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName();
	virtual const char *GetDirName() { return "tune/vehicle"; }

	float GetYScale() const { return YScale; }
	float GetFalloff() const { return Falloff; }
	void SetUnknown08(int bits) { Unknown08 |= bits; }

	int Unknown0C;
	Vector4 Color;                                       // +0x10, w: the brightness
	float YScale;                                        // +0x20
	float HighBeamYScale;                                // +0x24, added to YScale
	bool Unknown28;
	float Sharpness;                                     // +0x2C, how much narrower each layer is
	float Falloff;                                       // +0x30, how much shorter each layer is
	Vector3 AimTweak;                                    // +0x34, only x is used: the angle
	Vector3 HighBeamTweak;                               // +0x40, added to AimTweak
};

// The beam of a headlight or of the police helicopter.
class mcSpotlightBeam {
public:
	enum { NumOrders = 3 };                              // beams with a higher order are not drawn

	mcSpotlightBeam();                                   // 0x0050B040
	~mcSpotlightBeam();                                  // 0x0050B120

	void Init(float width, float length, int, int, const char *name);	// 0x0050B150
	void ResetLayers();                                  // 0x0050B190, to 4
	void Add(const Matrix34 &matrix, int order);         // 0x0050B1A0, to the beams that are drawn
	void SetOffset(const Matrix34 &offset) { Offset.Set(offset); }	// not inlined at 0x004C4150
	void Unknown5C3560();                                // empty, one of many at 0x005C3560
	void GetAim(Matrix34 &matrix);                       // 0x0050B250
	void Draw();                                         // 0x0050B2F0

	mcSpotlight *Settings;                               // +0x000
	int Unknown004;
	bool Unknown008;                                     // +0x008
	gfxModel *Model;                                     // +0x00C, the beam deletes it
	Matrix34 Matrix;                                     // +0x010
	int Order;                                           // +0x040
	gfxMaterial Material;                                // +0x044, not used, and the next one
	gfxMaterial Material2;                               // +0x088
	Matrix34 Offset;                                     // +0x0CC
	Vector3 Unknown0FC;
	float Width;                                         // +0x108
	float Length;                                        // +0x10C
	int Layers;                                          // +0x110, how often the beam is drawn, each time weaker
	char Unknown114[0x10];
	bool HighBeam;                                       // +0x124
	mcSpotlightBeam *Next;                               // +0x128
};

#endif
