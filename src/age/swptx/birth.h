// The second particle library ("swPTX" in one of its messages; the first one is in fx/). The names of its classes and methods
// are ours. The members are named after the values in the file.
#ifndef SWPTX_BIRTH_H
#define SWPTX_BIRTH_H

#include "data/fileio.h"
#include "vector/vector2.h"
#include "vector/vector3.h"
#include "vector/vector4.h"

class datCallback;
class gfxTexture;
class HashTable;

// What all particles of a rule have in common at one moment of their life.
struct swPtxKey {
	Vector2 Radius;                                      // +0x00
	unsigned int Color;                                  // +0x08
	Vector3 Acceleration;                                // +0x0C
	Vector3 Damping;                                     // +0x18
	float Angle;                                         // +0x24
	float Sin;                                           // +0x28
	float Cos;                                           // +0x2C
};

// How particles start and how they change. The Var members are the largest random difference.
class swPtxBirthRule : public parFileIO {
public:
	enum { KeyCount = 128, DirSize = 64, TextureNameSize = 40 };
	enum { RampLinear, RampInOut };		// RampInOut goes to the death colour and back

	swPtxBirthRule();
	~swPtxBirthRule();

	virtual void FileIO(datParser &parser);
	virtual const char *GetDirName();
	virtual const char *GetClassName() { return "ptx"; }

	void SetTexture(const char *name, unsigned short columns, unsigned short rows);
	void SetTexture(gfxTexture *texture, unsigned short columns, unsigned short rows);
	void Release();
	bool Load(const char *name) { SetName(name); return parFileIO::Load(); }

	void ComputeKeys();
	void ComputeRadius();
	void ComputeColor();
	void ComputeGravity();
	void ComputeDamping();
	void ComputeRotation();

	static swPtxBirthRule *Get(const char *name, bool unused);
	Vector4 GetColorBirth() const { return ColorBirth; }
	Vector4 GetColorDeath() const { return ColorDeath; }
	void SetColorBirth(const Vector4 &color) { ColorBirth = color; }
	void SetColorDeath(const Vector4 &color) { ColorDeath = color; }
	static HashTable &GetTable();                        // our name

	swPtxKey Keys[KeyCount];                             // +0x0C
	char Dir[DirSize];                                   // +0x180C
	bool RotatePtx;                                      // +0x184C
	bool Recycle;                                        // +0x184D, the oldest particles make place for new ones
	float Life;                                          // +0x1850, in seconds
	float LifeVar;                                       // +0x1854
	Vector3 PositionVar;                                 // +0x1858
	Vector3 Velocity;                                    // +0x1864
	Vector3 VelocityVar;                                 // +0x1870
	Vector3 VelocityDamping;                             // +0x187C
	short StartTextureTile;                              // +0x1888
	short EndTextureTile;                                // +0x188A
	short Columns;                                       // +0x188C, of tiles in the texture
	short Rows;                                          // +0x188E
	datCallback *RadiusCallback;                         // +0x1890
	datCallback *ColorCallback;                          // +0x1894
	datCallback *GravityCallback;                        // +0x1898
	datCallback *DampingCallback;                        // +0x189C
	datCallback *RotationCallback;                       // +0x18A0
	Vector2 RadiusBirth;                                 // +0x18A4
	float RadiusDeathPercent;                            // +0x18AC
	float Gravity;                                       // +0x18B0
	Vector4 ColorBirth;                                  // +0x18B4
	Vector4 ColorDeath;                                  // +0x18C4
	float RotateSpeed;                                   // +0x18D4
	int ColorRamp;                                       // +0x18D8
	int Type;                                            // +0x18DC
	float FrameRate;                                     // +0x18E0
	Vector3 Freq;                                        // +0x18E4
	Vector3 FreqVar;                                     // +0x18F0
	float RadiusVar;                                     // +0x18FC
	float RotateVar;                                     // +0x1900
	bool CycleFrames;                                    // +0x1904
	int RefCount;                                        // +0x1908
	float Rate;                                          // +0x190C, new particles per second
	int NumInitialParticles;                             // +0x1910
	char TextureName[TextureNameSize];                   // +0x1914
	int BlendSet;                                        // +0x193C
	bool ColorMod;                                       // +0x1940
	float MinShadowClamp;                                // +0x1944
	bool Fog;                                            // +0x1948
	Vector2 *Tiles;                                      // +0x194C, two corners of each
	gfxTexture *Texture;                                 // +0x1950

private:
	void ComputeTiles();
	void CheckTiles();

	static HashTable Table;
};

#endif
