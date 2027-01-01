#include "cam/pointcs.h"


// 0x0057D020
camPointCS::camPointCS()
{
	Camera.Identity();
	Unknown88.Zero();
}

// 0x0057D070
void camPointCS::Update()
{
	Camera.LookAt(Camera.d, Target->d);
}
