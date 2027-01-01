#include "mcgame/driverpovcs.h"

#include "data/parser.h"
#include "data/timemgr.h"
#include "mcgame/car.h"
#include "mcgame/cardamage.h"
#include "vector/mathutil.h"
#include "vehicle/gyro.h"
#include "vehicle/wheel.h"


// 0x0046F810
mcPovCS::mcPovCS()
{
	PitchFactor = 0.25f;
	PitchRate = 0.2f;
	NormalFOV = 40.0f;
	JoltAmplitude = 0.4f;
}

// 0x0046F860
mcPovCS::~mcPovCS()
{
}

// 0x0046F870
void mcPovCS::AfterLoad()
{
	camPovCS::AfterLoad();
	NormalFOV = GetFOV();

	// Not in front of the front wheels and not behind the back wheels.
	float front = Sim->Wheels[0].Center.z;
	if (front > Offset.z)
		Offset.z = front;
	float back = Sim->Wheels[Sim->WheelCount - 1].Center.z;
	if (back < Offset.z)
		Offset.z = back;
}

// 0x0046F8E0
void mcPovCS::Reset()
{
	Pitch = 0.0f;
}

// 0x0046F8F0
void mcPovCS::Update()
{
	float pitch = 0.0f;
	vehGyro *gyro = GetSim()->Damage->Car->Gyro;
	if (gyro && gyro->PitchSign) {
		float slope = 0.0f;
		int count = 0;
		for (int i = 0; i < Sim->WheelCount; i++) {
			if (Sim->Wheels[i].OnGround) {
				slope += Sim->Wheels[i].ContactMatrix.c.y;
				count++;
			}
		}
		if (count)
			slope /= count;
		pitch = (Target->c.y - slope) * PitchFactor * PI;
	}
	Approach(Pitch, pitch, PitchRate, datTimeManager::GetSeconds());

	float fov = NormalFOV;
	if (GetSim()->SSTurbo)
		fov += GetSim()->SSTurbo->FOV;
	if (GetSim()->Nitro)
		fov += GetSim()->Nitro->FOV;
	CameraFOV = fov;
	camPovCS::Update();
}

// 0x0046F9E0
void mcPovCS::FileIO(datParser &parser)
{
	parser.AddValue("PitchFactor", &PitchFactor);
	parser.AddValue("PitchRate", &PitchRate);
	camPovCS::FileIO(parser);
}
