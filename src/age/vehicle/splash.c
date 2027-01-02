// Names: see splash.h.
#include "splash.h"
#include "sim.h"
#include "data/parser.h"
#include "data/random.h"
#include "vector/mathutil.h"
#include "vector/sumorder.h"


// 0x0056BC30
vehSplash::vehSplash()
{
	Flags = 0;
	WaterLevel = 0.0f;
	WaterVelocity.Zero();
	CarSim = 0;
	Damp = 0.1f;
	Buoyancy = 0.5f;
	Current = 2.0f;
	Reset();
}

// 0x0056B6F0
vehSplash::~vehSplash()
{
}

// 0x0056B700
void vehSplash::Reset()
{
	Flags &= ~FLAG_ACTIVE;
}

inline float RandomOffset()
{
	return irand() * (1.0f / 32768.0f) - 0.5f;
}

// 0x0056B710
void vehSplash::Init(vehSim *carSim, const Vector3 &min, const Vector3 &max)
{
	CarSim = carSim;
	for (int i = 0; i < 4; i++) {
		for (int j = 0; j < 4; j++) {
			for (int k = 0; k < 4; k++) {
				Vector3 &point = Points[i][j][k];
				float x = RandomOffset();
				float y = RandomOffset();
				float z = RandomOffset();
				point.Set(x, y, z);
				point.Scale(point.InvMag());
				point.Scale(1.5f);
				point.x = (max.x - min.x) * i * (1.0f / 3.0f) + min.x;
				point.y = (max.y - min.y) * j * (1.0f / 3.0f) + min.y;
				point.z = (max.z - min.z) * k * (1.0f / 3.0f) + min.z;
			}
		}
	}
}

// 0x0056B8E0
bool vehSplash::IsActive() const
{
	return (Flags & FLAG_ACTIVE) ? true : false;
}

// 0x0056B8F0
void vehSplash::Activate()
{
	Flags |= FLAG_ACTIVE;
}

// 0x0056B900
void vehSplash::Update()
{
	if (!(Flags & FLAG_ACTIVE))
		return;

	phInertialCS *inertialCS = CarSim->GetICS();
	Vector3 buoyancy(0.0f, inertialCS->GetMass() * Buoyancy, 0.0f);
	Vector3 center;
	center.Set(CarSim->CenterOfMass);
	TransformInOrder<231, 132, 132>(center, center, CarSim->GetInst()->Matrix);
	for (int i = 0; i < 4; i++) {
		for (int j = 0; j < 4; j++) {
			for (int k = 0; k < 4; k++) {
				Vector3 position;
				position.Set(Points[i][j][k]);
				TransformInOrder<231, 132, 132>(position, position, CarSim->GetInst()->Matrix);
				if (position.y > WaterLevel)
					continue;
				Vector3 velocity;
				velocity = inertialCS->AngVelocity % (position - inertialCS->Matrix.d);
				velocity += inertialCS->Velocity;
				velocity.Subtract(WaterVelocity);
				Vector3 force;
				force = buoyancy - velocity * Damp * inertialCS->GetMass();
				inertialCS->ApplyCenterForce(force, position);
				Vector3 torque;
				torque.Cross(position - center, force);
				inertialCS->AddTorque(torque);
			}
		}
	}
}

// 0x0056BBE0
void vehSplash::FileIO(datParser &parser)
{
	parser.AddValue("Damp", &Damp);
	parser.AddValue("Buoyancy", &Buoyancy);
	parser.AddValue("Current", &Current);
}

// LINK merged what follows with functions of other files.
// 0x0056B700
void vehSplash::Deactivate()
{
	Flags &= ~FLAG_ACTIVE;
}
