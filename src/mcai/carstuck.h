// The names are ours. The code is at 0x004BB590 to 0x004BBA0F.
#ifndef MCAI_CARSTUCK_H
#define MCAI_CARSTUCK_H

#include "vector/vector3.h"

class vehCarSim;

// Sees that a car of the computer hangs somewhere, and how it gets away.
class aiCarStuck {
public:
	enum { MODE_NONE, MODE_1, MODE_REVERSE, MODE_ON_SIDE, MODE_ON_SIDE_RIGHT };	// a guess
	enum { MaxStuck = 4 };

	aiCarStuck(vehCarSim *carSim);                       // 0x004BB810

	void Reset();                                        // 0x004BB590
	void Update();                                       // 0x004BB9F0
	bool TakeTeleport();                                 // 0x004BB690, true once if only the way back to the route is left

	vehCarSim *CarSim;                                   // +0x00
	int NextMode;                                        // +0x04
	int Mode;                                            // +0x08
	float ModeTime;                                      // +0x0C
	float NextModeTime;                                  // +0x10
	int NumStuck;                                        // +0x14, how often it was stuck near the same place
	bool IsCounted;                                      // +0x18, the current mode is in the list
	float StuckTimes[MaxStuck];                          // +0x1C, the last one first
	Vector3 StuckPositions[MaxStuck];                    // +0x2C
	bool Teleport;                                       // +0x5C

private:
	void SetNextMode(int mode);
	bool UpdateMode();
	void AddStuck();
	bool IsReallyStuck();
	void FindMode();
	void UpdateStuck();
};

#endif
