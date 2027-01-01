// Only what other files use is declared. The class returns the class name of its base; its own name and the file name are ours.
#ifndef MCFE_VEHICLE3D_H
#define MCFE_VEHICLE3D_H

#include "mcui/vehicle3d.h"

// The car models in the colors of the front end, which the player can turn.
class mcFeVehicle3d : public mcUiVehicle3d {
public:
	mcFeVehicle3d(const char *name, int priority);       // 0x004264B0

	virtual void Update();                               // 0x00426700
	virtual float TurnBy(float angle);                   // 0x004266D0

private:
	float GetTurn();

	float TurnSpeed;                     // +0x75C, in radians per second
	int Unknown760;
	bool StickUsed;                      // +0x764, the player has turned the car with a stick
};

#endif
