// All names are ours, that of the file too; the code is between envmap.cpp and pvs.cpp in the exe.
#ifndef MCLEVEL_LIGHT_H
#define MCLEVEL_LIGHT_H

#include "data/fileio.h"
#include "vector/vector3.h"
#include "vector/vector4.h"

class Matrix34;
class gfxTexture;

// What a light looks like. The names of the values come from what FileIO writes.
class mcLightType : public parFileIO {
public:
	mcLightType();                                       // 0x00527B60
	virtual ~mcLightType();                              // 0x00527C40

	virtual void FileIO(datParser &parser);              // 0x00527CE0
	virtual const char *GetClassName();                  // 0x00527C30

	void Init(const char *name);                         // 0x00527C50

	int LightType;                                       // +0x0C, type in the file
	Vector3 Position;                                    // +0x10, from the object that has the light
	Vector4 Color;                                       // +0x1C
	float Intensity;                                     // +0x2C
	float DecayRate;                                     // +0x30
	Vector3 Direction;                                   // +0x34
	float SpotAngle;                                     // +0x40
	float SpotDropoff;                                   // +0x44, how fast it gets darker towards the side
	bool DrawGlow;                                       // +0x48
	float GlowOffset;                                    // +0x4C, upwards
	Vector4 GlowColor;                                   // +0x50
	bool DrawCone;                                       // +0x60
	float ConeSize;                                      // +0x64
	float ConeIntensity;                                 // +0x68
	float ConeOffset;                                    // +0x6C
	Vector4 ConeColor;                                   // +0x70
	bool DrawFlare;                                      // +0x80
	float FlareOffset;                                   // +0x84
	Vector4 FlareColor;                                  // +0x88
	Vector4 ReflectionColor;                             // +0x98
};

// A light that stands in the city.
class mcLight {
public:
	mcLight(const Matrix34 &matrix, mcLightType *type, mcLight *next, short cell);	// 0x005232C0
	~mcLight();                                          // 0x005C3560, empty, merged by LINK with others

	void SetMatrix(const Matrix34 &matrix);              // 0x00522C90
	void Apply(int index, const Vector3 &position, float intensity);	// 0x00522D40, as light number index for what is there

	void Draw(float brightness, bool isNear);              // 0x00522F50, the parameters are guesses
	void DrawReflection(float roadY, float brightness);  // 0x00523110, a guess

	static void InitTextures();                          // 0x00522BC0
	static void FreeTextures();                          // 0x00522C40
	static void TurnOffAll();                            // 0x00523230, our name

	Vector3 Position;                                    // +0x00
	mcLight *Next;                                       // +0x0C, in the same cell
	Vector3 Direction;                                   // +0x10
	mcLightType *Type;                                   // +0x1C
	short Cell;                                          // +0x20
	bool On;                                             // +0x22, a guess
	bool Flickers;                                       // +0x23, a guess, one of 50 does
};

#endif
