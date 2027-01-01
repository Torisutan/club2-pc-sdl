// The file name and the names are ours.
#include "mcai/cardamage.h"
#include "mcgame/car.h"
#include "ph/impact.h"


// 0x004C4090
aiCarDamage::aiCarDamage(aiOpponent *opponent) : Opponent(opponent)
{
}

// 0x004C40C0
aiCarDamage::~aiCarDamage()
{
}

// 0x004C40D0
void aiCarDamage::Virtual28(phImpact *impact, phInst *inst)
{
	mcCarDamage::Virtual28(impact, inst);
	Vector3 impulse = impact->GetTotalImpulse(Car);
}
