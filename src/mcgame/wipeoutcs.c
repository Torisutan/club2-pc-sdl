#include "mcgame/wipeoutcs.h"

#include "data/parser.h"
#include "mcgame/racestate.h"
#include "ph/intersection.h"
#include "ph/level.h"
#include "vehicle/sim.h"


// 0x0046E4D0
mcWipeoutCS::mcWipeoutCS()
{
	Camera.Identity();
	Top.Zero();
	Sim = 0;
	RiseSpeed = 0.0f;
	RiseDecay = 0.05f;
	CollideFlags = 0x11;
	Velocity.Set(10.0f, 0.0f, 0.0f);
	VelocityDecay = 0.2f;
}

// 0x0046E570
mcWipeoutCS::~mcWipeoutCS()
{
}

// 0x0046E580
void mcWipeoutCS::Init(vehSim *sim, const char *name)
{
	Sim = sim;
	Target = &sim->GetMatrix();
	if (name) {
		SetName(name);
		Unknown08 |= 1;
		parFileIO::Load();
	}
}

// 0x0046E5C0
void mcWipeoutCS::Reset()
{
	RiseSpeed = 0.25f;
}

// 0x0046E5D0
void mcWipeoutCS::SetPosition(const Vector3 &position)
{
	Camera.d = position;
	Top = Target->d;
	Top.y += 3.0f;
}

// 0x0046E620
void mcWipeoutCS::SetVelocity(const Vector3 &velocity)
{
	Velocity.Set(velocity.x, 0.0f, velocity.z);
}

// 0x0046E650
void mcWipeoutCS::FileIO(datParser &parser)
{
	parser.AddValue("VelocityDecay", &VelocityDecay);
}

// 0x0046E690
void mcWipeoutCS::Update()
{
	Camera.d += Velocity * RACESTATE->GetSeconds();
	Camera.d.y += RiseSpeed;
	if (Camera.d.y > Top.y)
		Camera.d.y = Top.y;

	phIntersection intersection;
	if (PHLEVEL->TestSphere(Camera.d, 1.0f, &intersection, Sim->GetInst(), CollideFlags))
		Camera.d.AddScaled(intersection.Normal, intersection.Depth);
	Camera.LookAt(Camera.d, Target->d);

	if (RiseSpeed > 0.0f)
		RiseSpeed -= RiseDecay * RiseSpeed;
	if (Mag2(Velocity.x, Velocity.y, Velocity.z) > 0.0f)
		Velocity.SubtractScaled(Velocity, VelocityDecay);
}
