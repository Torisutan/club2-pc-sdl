// A trigger that is a circle on the road. The names are ours, and so is the file name.
#include "mcgame/trigger.h"

#include "core/output.h"
#include "data/tokenizer.h"
#include "gfx/vgl.h"
#include "gfx/wiresphere.h"
#include "mcgame/car.h"
#include "mcgame/racer.h"
#include "ph/collider.h"


// 0x00516430
mcTriggerRadius::~mcTriggerRadius()
{
	Center.Zero();
	Radius = 0.0f;
}

// 0x00516450
bool mcTriggerRadius::LoadPlace(datBaseTokenizer &tokenizer)
{
	tokenizer.GetVector(Center);
	Radius = tokenizer.GetFloat();
	return true;
}

// 0x00516480
void mcTriggerRadius::Draw()
{
	vglColor(0xb2ff0000);
	DrawWireSphere(Radius, Center, 32, true);
}

// 0x005164A0
bool mcTriggerRadius::Test(mcRacer *racer)
{
	mcCar *car = racer->GetCar();
	const Vector3 &last = car->GetSim()->Collider->LastMatrix.d;
	if (Center.Dist(car->Matrix.d) < Radius && Center.Dist(last) > Radius) {
		Displayf("Trigger_Radius  Activated by player");
		Start(1);
		return true;
	}
	return false;
}
