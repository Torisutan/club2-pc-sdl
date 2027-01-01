// Names: camTrackCS in OpenMM2, code/midtown2/cam/camtrackcs.h (GPL-3.0), the Midtown Madness 2 linker map and the names of the
// values in the exe. trackcs.c is in the exe.
#ifndef CAM_TRACKCS_H
#define CAM_TRACKCS_H

#include "cam/carcs.h"
#include "vector/vector2.h"
#include "vector/vector4.h"

// How far the camera has turned around the car. Our names.
struct camSwing {
	camSwing() { Reset(); }
	void Reset() { Unknown00 = 0; Angles.Zero(); Unknown14 = 0; }

	int Unknown00;
	Vector4 Angles;                                      // +0x04, y is the turn to look back
	int Unknown14;
};

// The camera behind a car.
class camTrackCS : public camCarCS {
public:
	camTrackCS();
	~camTrackCS();

	virtual void FileIO(datParser &parser);
	virtual void AfterLoad();
	virtual const char *GetClassName() { return "camTrackCS"; }
	virtual void Reset();
	virtual void Update();

	float GetMaxAppXZPos() const { return MaxAppXZPos; }
	float GetAppInc() const { return AppInc; }
	float GetAppDec() const { return AppDec; }
	float GetRevOnApp() const { return RevOnApp; }       // these two are our names
	float GetRevOffApp() const { return RevOffApp; }

	int Unknown104;                                      // +0x104, copies Goal to Camera once
	Vector3 Offset;                                      // +0x108
	int CollideType;                                     // +0x114, 1 with a sphere, 2 with a segment
	float CollideHeight;                                 // +0x118
	int MinMaxOn;                                        // +0x11C
	int TrackBreak;                                      // +0x120
	float MinAppXZPos;                                   // +0x124
	float MaxAppXZPos;                                   // +0x128
	float MinSpeed;                                      // +0x12C
	float MaxSpeed;                                      // +0x130
	float AppInc;                                        // +0x134
	float AppDec;                                        // +0x138
	float MinHardSteer;                                  // +0x13C
	float DriftDelay;                                    // +0x140
	float VertOffset;                                    // +0x144
	float FrontRate;                                     // +0x148
	float RearRate;                                      // +0x14C
	float FlipDelay;                                     // +0x150
	int SteerOn;                                         // +0x154
	float SteerMin;                                      // +0x158
	float SteerAmt;                                      // +0x15C
	float HillMin;                                       // +0x160
	float HillMax;                                       // +0x164
	float HillLerp;                                      // +0x168
	float RevDelay;                                      // +0x16C
	float RevOnApp;                                      // +0x170
	float RevOffApp;                                     // +0x174

protected:
	// Our names from here on.
	camSwing *Swing;                                     // +0x178
	float AirTime;                                       // +0x17C
	float GroundTime;                                    // +0x180
	int OnGround;                                        // +0x184
	int Loose;                                           // +0x188, the car turns over or flies
	int Unknown18C;
	Vector3 Unknown190;
	int Unknown19C;
	Vector4 Tilt;                                        // +0x1A0, z follows the slope of the ground
	Vector3 Unknown1B0;
	Vector2 Unknown1BC;
	float Steering;                                      // +0x1C4
	float Speed;                                         // +0x1C8
	float Unknown1CC;
	bool Reversing;                                      // +0x1D0
	float ReverseTime;                                   // +0x1D4
	float ReverseSide;                                   // +0x1D8, 1 or -1
	int HitFrames;                                       // +0x1DC, counts down after something was in the way
	float HitDist2;                                      // +0x1E0
	float Dist2;                                         // +0x1E4
	Vector3 Unknown1E8;
	Vector3 Unknown1F4;
	Vector3 LastLookAt;                                  // +0x200
	int Unknown20C;

public:
	int CollideFlags;                                    // +0x210

private:
	void UpdateCar();
	void UpdateHill();
	void UpdateTrack();
	void PreApproach();
	void MinMax(Matrix34 last);
	void Collide(Vector3 position);
};

#endif
