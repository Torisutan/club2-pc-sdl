// The file name is in the exe. aiStateDrive is in the messages of pathfind.cpp and steersource.cpp; the other names are ours.
#include "mcai/state.h"
#include "core/new.h"
#include "mcai/brain.h"
#include "mcai/steersources.h"
#include "vector/mathutil.h"


// 0x004BAE40
aiStateDrive::aiStateDrive(aiBrain *brain) : aiStateSteer(brain)
{
	GraphSource = NEW aiSteerSourceGraph(brain->PathGraph);
	Source = GraphSource;
	Clear(true);
}

// 0x004BAEB0
aiStateDrive::~aiStateDrive()
{
}

// 0x004BAEC0
void aiStateDrive::Restart()
{
	Start(true);
}

// 0x004BAED0
void aiStateDrive::Rewind()
{
	if (GraphSource) {
		GraphSource->Rewind(Brain->GetPosition());
		Start(false);
	}
}

// 0x004BAF00
void aiStateDrive::SetPathGraph(aiPathGraph *pathGraph)
{
	GraphSource->SetPathGraph(pathGraph);
}

// 0x004BAF10
void aiStateDrive::Enter()
{
	aiStateSteer::Enter();
}

// 0x004BAF20
bool aiStateDrive::GetSpheres(aiSteerSpheres &spheres, float &speed)
{
	Update();
	if (!AtEnd) {
		int count = Min(NumSpheres, (int)MaxSpheres);
		if (HasLast) {
			spheres.HasLast = true;
			spheres.Last.Copy(Last);
		} else {
			spheres.HasLast = false;
		}
		for (int i = 0; i < count; i++)
			spheres.Next[i].Copy(Spheres[i]);
		spheres.NumNext = (unsigned short)count;
		speed = 250.0f * 0.44704f;
		return true;
	}
	return false;
}


// 0x004BAFB0
bool aiStateDrive::GetGoal(Vector3 &position, Vector3 &direction, float &speed)
{
	Update();
	if (!AtEnd) {
		aiSteerPlace place = Spheres[0].Place;
		position.Set(place.Center.x, 0.0f, place.Center.y);
		if (NumSpheres > 1) {
			aiSteerPlace first = Spheres[0].Place;
			aiSteerPlace second = Spheres[1].Place;
			Vector2 way;
			way.Subtract(second.Center, first.Center);
			way.Normalize();
			direction.Set(way.x * 0.45f, 0.0f, way.y * 0.45f);
		} else {
			direction.Set(Brain->GetBackward());
			direction.Normalize();
			direction.Scale(0.45f);
		}
		speed = 250.0f * 0.44704f;
		return true;
	}
	return false;
}

