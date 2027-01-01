// The names are ours. The code is after that of steersphere.cpp.
#ifndef MCAI_DRIVEGOAL_H
#define MCAI_DRIVEGOAL_H

#include "vector/vector3.h"

// Where a car of the computer drives next, and how.
class aiDriveGoal {
public:
	aiDriveGoal();                                       // 0x004B7770

	void Clear();                                        // 0x004B51B0
	void Copy(const aiDriveGoal &goal);                  // 0x004B5200

	bool GetUnknown24() const { return Unknown24 != 0; }

	Vector3 Position;                                    // +0x00
	Vector3 Direction;                                   // +0x0C
	float Speed;                                         // +0x18
	float Unknown1C;                                     // +0x1C, -1
	float Unknown20;                                     // +0x20
	char Unknown24;                                      // +0x24
	Vector3 Unknown28;                                   // +0x28
	float Unknown34;                                     // +0x34
};

#endif
