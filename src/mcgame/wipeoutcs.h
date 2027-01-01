// The class name mcWipeoutCS is from the exe (GetClassName). The file name and the other names are ours, except for VelocityDecay (FileIO).
#ifndef MCGAME_WIPEOUTCS_H
#define MCGAME_WIPEOUTCS_H

#include "cam/basecs.h"

class vehSim;

// Rises over a wreck and looks down at it.
class mcWipeoutCS : public camBaseCS {
public:
	mcWipeoutCS();
	virtual ~mcWipeoutCS();

	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "mcWipeoutCS"; }	// 0x0046E560
	virtual void Reset();
	virtual void Update();

	void Init(vehSim *sim, const char *name);
	void SetPosition(const Vector3 &position);
	void SetVelocity(const Vector3 &velocity);

	Vector3 Top;                                         // +0x88, how high it rises, above the car
	float RiseSpeed;                                     // +0x94, for each frame
	vehSim *Sim;                                         // +0x98
	int CollideFlags;                                    // +0x9C, the kinds of instances, as in camTrackCS
	float RiseDecay;                                     // +0xA0
	Vector3 Velocity;                                    // +0xA4
	float VelocityDecay;                                 // +0xB0
};

#endif
