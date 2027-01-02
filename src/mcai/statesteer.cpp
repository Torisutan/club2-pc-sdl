// The file name and the names are ours.
#include "mcai/state.h"
#include "core/output.h"
#include "mcai/brain.h"
#include "mcai/steersource.h"
#include "mcgame/car.h"
#include "mcgame/carsim.h"
#include "mcgame/racestate.h"
#include "vector/geometry.h"


bool DebugSpheres;                                       // 0x00699344, a guess

// 0x004C2AD0
aiStateSteer::~aiStateSteer()
{
	delete Source;
}

// 0x004C2AF0
void aiStateSteer::Clear(bool resetSource)
{
	NumSpheres = 0;
	for (int i = 0; i < MaxSpheres; i++)
		Spheres[i].Clear();
	HasLast = false;
	Last.Clear();
	LastTime = -1.0f;
	LastHeight = 0.0f;
	HasResetPosition = false;
	ResetPosition.Zero();
	if (resetSource && Source)
		Source->Reset();
}

// 0x004C2B60
bool aiStateSteer::AddSphere()
{
	if (NumSpheres < MaxSpheres) {
		aiSteerSphere *sphere = Source->GetCurSS();
		if (sphere) {
			Spheres[NumSpheres].Copy(*sphere);
			NumSpheres++;
			Source->AdvanceSS();
			return true;
		}
	}
	return false;
}

// 0x004C2BA0
void aiStateSteer::RemoveSphere()
{
	Last.Copy(Spheres[0]);
	LastHeight = Brain->GetPosition().y;
	HasLast = true;
	LastTime = RACESTATE->GetTime();
	for (int i = 1; i < NumSpheres; i++)
		Spheres[i - 1].Copy(Spheres[i]);
	NumSpheres--;
	if (DebugSpheres)
		Displayf("packed steering spheres, %d", NumSpheres);
}

// 0x004C2C20
aiStateSteer::aiStateSteer(aiBrain *brain) : aiState(brain)
{
	Source = 0;
	Clear(true);
}

// 0x004C2CC0
void aiStateSteer::Start(bool resetSource)
{
	Clear(resetSource);
	bool more = AddSphere();
	while (more)
		more = AddSphere();
}

// Goes on to the next sphere if the car is in the first one, or on the way from it to the second one.
// 0x004C2CF0
bool aiStateSteer::Update()
{
	bool passed = false;
	if (NumSpheres > 0) {
		float distance2;
		if (!Spheres[0].GetUnknown19() && NumSpheres >= 2) {
			aiSteerPlace place = Spheres[0].GetPlace();
			Vector3 start;
			start.x = place.Center.x;
			start.y = 0.0f;
			start.z = place.Center.y;
			aiSteerPlace next = Spheres[1].GetPlace();
			Vector3 way;
			way.x = next.Center.x - place.Center.x;
			way.y = 0.0f;
			way.z = next.Center.y - place.Center.y;
			Vector3 position = Brain->GetPosition();
			position.y = 0.0f;
			distance2 = Distance2SegToPoint(start, way, position);
		} else {
			aiSteerPlace place = Spheres[0].GetPlace();
			const Vector3 &position = Brain->GetPosition();
			float x = position.x - place.Center.x;
			float z = position.z - place.Center.y;
			distance2 = x * x + z * z;
		}
		aiSteerPlace place = Spheres[0].GetPlace();
		if (distance2 < place.LeftRadius * place.LeftRadius || Spheres[0].GetUnknown1B() || (Brain->Line.IsValid() && Brain->Line.TakeUnknown3C())) {
			if (Brain->Type != aiBrain::TYPE_HOOKMAN && HasLast && !Last.Type) {
				if (HasResetPosition) {
					Brain->GetCar()->GetSim()->SetResetPosition(ResetPosition);
					Vector3 rotation;
					rotation.Zero();
					Brain->GetCar()->GetSim()->SetResetRotation(rotation);
				}
				aiSteerPlace last = Last.GetPlace();
				ResetPosition.Set(last.Center.x, 0.0f, last.Center.y);
				ResetPosition.y = LastHeight;
				HasResetPosition = true;
			}
			RemoveSphere();
			AddSphere();
			passed = true;
		}
	}
	if (NumSpheres == 0)
		AtEnd = true;
	return passed;
}
