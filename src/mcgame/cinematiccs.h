// The file name, the class names and most member names are ours: GetClassName is that of camTrackCS, FileIO names the shots and the
// settings of each.
#ifndef MCGAME_CINEMATICCS_H
#define MCGAME_CINEMATICCS_H

#include "mcgame/trackingcs.h"

// Where the camera is for one of the shots.
class mcCinematicShot {
public:
	mcCinematicShot();
	virtual ~mcCinematicShot();

	void FileIO(datParser &parser);
	void Set(float trackX, float trackY, float trackZ, float x, float y, float z, float distMin, float distMax)
	{
		TrackTo.Set(trackX, trackY, trackZ);
		Offset.Set(x, y, z);
		DistMin = distMin;
		DistMax = distMax;
	}

	int Unknown04;                                       // +0x04, only set to -1
	Vector3 TrackTo;                                     // +0x08
	Vector3 Offset;                                      // +0x14
	float DistMin;                                       // +0x20
	float DistMax;                                       // +0x24
};

// Shows the tricks of the car from the side: the option "Cinematic Camera".
class mcCinematicCS : public mcTrackCS {
public:
	enum { SHOT_NONE = -1, SHOT_WHEELIE, SHOT_NOSIE, SHOT_SIDE, SHOT_BURNOUT, SHOT_AIR, SHOT_TURN, SHOT_REVERSE, NUM_SHOTS };

	mcCinematicCS();
	virtual ~mcCinematicCS();

	virtual void FileIO(datParser &parser);
	virtual void Reset() { mcTrackCS::Reset(); }         // 0x0046DF90
	virtual void Update() { mcTrackCS::Update(); }       // 0x0046DFA0

	// Some of the shots are for the distance 1.
	void SetShot(int shot, float distance);

	int Shot;                                            // +0x238
	mcCinematicShot Shots[NUM_SHOTS];                    // +0x23C
};

#endif
