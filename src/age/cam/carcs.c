#include "cam/carcs.h"
#include "data/random.h"
#include "data/timemgr.h"
#include "ph/collider.h"
#include "ph/inst.h"
#include "vector/mathutil.h"
#include "vehicle/sim.h"


// 0x00579B90
camCarCS::camCarCS()
{
	Sim = 0;
	JoltTime = 0.0f;
	JoltAmplitude = 0.5f;
	JoltDuration = 0.4f;
}

// 0x00579BD0
camCarCS::~camCarCS()
{
}

// 0x00579BE0
void camCarCS::Init(vehSim *sim, const char *name)
{
	Sim = sim;
	Target = &sim->GetMatrix();
	if (name) {
		SetName(name);
		Unknown08 |= 1;
		parFileIO::Load();
	}
}

// 0x00579C20
void camCarCS::StartJolt()
{
	JoltTime = JoltDuration;
}

// 0x00579C30
void camCarCS::UpdateJolt()
{
	if (JoltTime > 0.0f) {
		float random = (EaseInOut(LocalRandom.frand()) - 0.5f) * 2.0f;
		float amount = random * (JoltTime / JoltDuration) * JoltAmplitude;
		Camera.d.AddScaled(Goal.a, amount);
		JoltTime -= datTimeManager::GetSeconds();
		if (JoltTime < 0.0f)
			JoltTime = 0.0f;
	}
}
