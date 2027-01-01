// The file name is mcrain.cpp, the class name and Update are in the exe, and so are the names of the settings (m_ and the member's
// name). The other names are ours.
#ifndef MCEFFECTS_MCRAIN_H
#define MCEFFECTS_MCRAIN_H

#include "data/fileio.h"
#include "vector/vector3.h"
#include "vector/vector4.h"

class Matrix34;
class gfxTexture;
class sndControl;

// The water that the wheels of a car throw up on a wet road. mcCarModel moves and draws it.
class mcWaterSpray {
public:
	enum { MaxParticles = 170 };

	struct Particle {
		Particle() { Unknown0C.Set(0.0f, 0.0f, 0.0f); Unknown18 = 0.0f; }

		Vector3 Unknown00;
		Vector3 Unknown0C;
		float Unknown18;
	};

	mcWaterSpray();                                      // 0x0050C8E0
	~mcWaterSpray();                                     // empty, merged by LINK with others at 0x005C3560

	Particle Particles[MaxParticles];
	int Unknown1298;
	int Unknown129C[4];
};

// The parts of the city where it rains, whatever the weather is.
void ClearRainAreas();                                      // 0x0050CB20
void AddRainArea(const Vector3 &center, const float &radius, const float &amount);	// 0x0050CB30

// The rain in the view of a player.
class mcRain : public parFileIO {
public:
	enum { NumDrops = 400, NumSplashes = 255 };

	struct Drop {
		Drop();                                      // 0x0050CA70

		Vector3 StartPosition;
		Vector3 Position;                            // +0x0C
		Vector3 Velocity;                            // +0x18
		float Unknown24;
		bool Unknown28;                              // it was below y = 0
	};
	struct Splash {
		Splash();                                    // 0x0050D4B0

		Vector3 Position;
		float Size;                                  // +0x0C
		float Alpha;                                 // +0x10
	};
	// A part of the road around the camera, where drops splash.
	struct Ground {
		enum { TYPE_NONE, TYPE_TRIANGLE, TYPE_QUAD };

		int Type;
		Vector3 Triangle1[3];                        // +0x04
		Vector3 Triangle2[3];                        // +0x28
	};
	enum { NumGrounds = 5 };

	mcRain();                                            // 0x0050D700
	virtual ~mcRain();                                   // 0x0050CAA0

	virtual void FileIO(datParser &parser);              // 0x0050D4C0
	virtual const char *GetClassName();                  // 0x0050CB10
	virtual const char *GetDirName() { return "tune/effects"; }

	void Draw();                                         // 0x0050DA50
	void Update(const Matrix34 *matrix);                 // 0x0050DC50

	Vector4 Color;                                       // +0x000C
	Vector3 Wind;                                        // +0x001C
	int NextDrop;                                        // +0x0028
	float EmitRate;                                      // +0x002C
	float EmitRadius;                                    // +0x0030
	Drop Drops[NumDrops];                                // +0x0034
	Splash Splashes[NumSplashes];                        // +0x44F4
	sndControl *Sound;                                   // +0x58E0
	float SoundVolume;                                   // +0x58E4, falls under a roof
	float EmitSpeed;                                     // +0x58E8
	Vector3 RandVel;                                     // +0x58EC
	Vector3 EmitRand;                                    // +0x58F8
	int Unknown5904;
	int GustRate;                                        // +0x5908
	float GustWidth;                                     // +0x590C
	bool Unknown5910;
	int Unknown5914;
	float WindDir;                                       // +0x5918
	float WindStrength;                                  // +0x591C
	float CurrentWindStrength;                           // +0x5920
	float GustStrength;                                  // +0x5924
	float WindChangeRate;                                // +0x5928
	float Amount;                                        // +0x592C, of the area where the camera is
	bool DrawsSplashes;                                  // +0x5930
	bool HasSplashTexture;                               // +0x5931
	float SplashYScale;                                  // +0x5934
	float SplashRate;                                    // +0x5938
	float SplashStartSize;                               // +0x593C
	float SplashEndSize;                                 // +0x5940
	float SplashSizeRate;                                // +0x5944
	float SplashAlphaRate;                               // +0x5948
	int NextSplash;                                      // +0x594C
	float SplashStartAlpha;                              // +0x5950
	float Speed;                                         // +0x5954, of the car
	float CameraVelocityMax;                             // +0x5958
	float MoveForward;                                   // +0x595C
	Vector3 Unknown5960;
	float Unknown596C;
	bool Covered;                                        // +0x5970, something is above the camera
	gfxTexture *SplashTexture;                           // +0x5974
	gfxTexture *DropTexture;                             // +0x5978
	int Player;                                          // +0x597C
	bool Active;                                         // +0x5980, the weather is rainy
	bool Unknown5981;
	float Length;                                        // +0x5984, of a drop, in time

private:
	void UpdateAmount();                                 // 0x0050CB80
	void DrawSplashes();                                 // 0x0050CC20
	bool IsAboveGround(const Ground &ground, const Vector3 &position, float &height);	// 0x0050CD60
	void UpdateSplashes(const Vector3 &position, const Matrix34 &matrix, float speed, bool active, const Ground *grounds);	// 0x0050CE80
};

extern mcRain *RAIN;                                         // 0x006B1284, of the last player

#endif
