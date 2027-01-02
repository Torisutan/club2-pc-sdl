#include "collider.h"
#include "sim.h"


// 0x00574E00
void vehCollider::MoveByPush()
{
	phCollider::MoveByPush();
	Sim->UpdateForces();
}

// 0x00574E20
void vehCollider::Update()
{
	phCollider::Update();
	Sim->Update();
}
