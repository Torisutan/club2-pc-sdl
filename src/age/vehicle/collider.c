#include "collider.h"
#include "sim.h"


// 0x00574E00
void vehCollider::Virtual08()
{
	phCollider::Virtual08();
	Sim->UpdateForces();
}

// 0x00574E20
void vehCollider::Virtual04()
{
	phCollider::Virtual04();
	Sim->Update();
}
