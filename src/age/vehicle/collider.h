#ifndef VEHICLE_COLLIDER_H
#define VEHICLE_COLLIDER_H

#include "ph/collider.h"

class vehSim;

// The collider of a vehicle, which updates its simulation as well. The names are ours.
class vehCollider : public phCollider {
public:
	vehCollider(vehSim *sim) { Sim = sim; }

	virtual void Virtual04();
	virtual void Virtual08();

	vehSim *Sim;                                         // +0x78
};

#endif
