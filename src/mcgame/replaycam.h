// The file name is replaycam.c, and "followcar" is an argument of the game; the other names are ours.
#ifndef MCGAME_REPLAYCAM_H
#define MCGAME_REPLAYCAM_H

#include "cam/pointcs.h"
#include "data/base.h"

class camCarCS;
class camViewCS;
class mcCar;
class mcMovieDirector;
class mcTrackCS;

// Stands still and looks at its target, and can be turned around the line of sight.
class mcReplayPointCS : public camPointCS {
public:
	mcReplayPointCS();
	virtual ~mcReplayPointCS();

	virtual void Update();

	float Roll;                                          // +0x94, in degrees
};

// Films the replay of a race. While the race goes on it notes what the car does.
class mcReplayCam : public datBase {
public:
	mcReplayCam();
	~mcReplayCam();

	void Init(int index, mcCar *car, camViewCS *view, camCarCS *povCamera);
	void Reset();
	void Update();
	void UpdatePaused();

	enum { MaxPoints = 1 };

private:
	void Record();
	void UpdateReplay();
	void UpdateReplayPaused();

public:
	float Time;                                          // +0x04, since the last point
	int Unknown08[3];
	float Interval;                                      // +0x14, between two points
	int Unknown18;
	int Index;                                           // +0x1C, of the player
	unsigned int NumPoints;                              // +0x20
	int Unknown24;                                       // +0x24, the same number
	int Unknown28;
	bool Unknown2C;
	int Unknown30;
	Vector3 Points[MaxPoints];                           // +0x34, where the car was
	int PointWheels[MaxPoints];                          // +0x40, the wheels that were off the ground since the point before
	int Wheels;                                          // +0x44, the same since the last point, a bit for each
	bool Unknown48;
	bool Unknown49;
	Vector3 Unknown4C;
	Vector3 Unknown58;
	int Unknown64[3];
	int Unknown70;
	bool Unknown74;
	Vector3 Unknown78;
	Vector3 Unknown84;
	int Unknown90[3];
	float Unknown9C;
	float UnknownA0;
	mcCar *Car;                                          // +0xA4
	int UnknownA8;
	mcCar *UnknownAC;                                    // +0xAC, the same car
	int FollowCar;                                       // +0xB0, the argument "followcar"
	int NumOpponents;                                    // +0xB4
	mcReplayPointCS *PointCamera;                        // +0xB8
	Matrix34 PointTarget;                                // +0xBC, what PointCamera looks at
	camViewCS *View;                                     // +0xEC
	camCarCS *PovCamera;                                 // +0xF0
	mcTrackCS *ChaseCamera;                              // +0xF4
	mcMovieDirector *Director;                           // +0xF8
};

#endif
