// The names are ours, and those of the files. FileIO has the name of one setting. The code is at 0x004DBA20 to 0x004DBF2F.
#ifndef MCGAME_CARSTUCK_H
#define MCGAME_CARSTUCK_H

#include "vehicle/stuck.h"

class vehCarSim;
class vehInput;

// Puts the car of a player on its wheels again.
class mcCarStuck : public vehStuck {
public:
	mcCarStuck();

	virtual void FileIO(datParser &parser);
	virtual void Update();
	virtual void Reset();

	void Init(vehCarSim *carSim, vehInput *input, const char *name);	// 0x004DBA80
	vehCarSim *GetCarSim();                              // 0x004DBAC0

	float TimeFlipThresh;                                // +0x48
	float FlipInterval;                                  // +0x4C, the shortest time between two flips
	float FlipTimer;                                     // +0x50
	vehInput *Input;                                     // +0x54
};

#endif
