// Where a car of the race is on its way. The file and the names are ours: only the message is in the exe.
#include <float.h>

#include "mcgame/controlledambient.h"


void Warningf(const char *format, ...);

// 0x004F3280
void mcControlledPath::Init(const mcControlledAmbient *ambient)
{
	Ambient = ambient;
	PathType = ambient->PathType;
}

// 0x004F32A0
void mcControlledPath::Reset()
{
	Node = 0;
	NextNode = 1;
	Backwards = false;
	Unknown10 = 0;
}

// 0x004F32C0
const Vector3 &mcControlledPath::GetStart() const
{
	return Ambient->Position;
}

// 0x004F32D0
float mcControlledPath::GetHeightOffset() const
{
	return Ambient->GetHeightOffset(Node);
}

// 0x004F32E0
float mcControlledPath::GetSpeed() const
{
	return Ambient->GetSpeed(Node);
}

// 0x004F32F0
mcControlledPath::mcControlledPath()
{
	Ambient = 0;
	PathType = mcControlledAmbient::PATH_START_TO_END;
	Reset();
}

// 0x004F3310
void mcControlledPath::Next()
{
	switch (PathType) {
	case mcControlledAmbient::PATH_TO_AND_FRO:
		Node = NextNode;
		if (Node >= Ambient->Positions.GetCount() - 1) {
			NextNode = Node = Ambient->Positions.GetCount() - 1;
			Backwards = true;
		} else if (Node == 0) {
			NextNode = 0;
			Backwards = false;
		}
		if (Backwards)
			NextNode--;
		else
			NextNode++;
		break;
	case mcControlledAmbient::PATH_LOOP:
		Node = NextNode;
		NextNode++;
		if (Node >= Ambient->Positions.GetCount() - 1)
			NextNode = 0;
		break;
	case mcControlledAmbient::PATH_START_TO_END:
		Node++;
		break;
	default:
		Node++;
		break;
	}
}

// 0x004F3390
const Vector3 &mcControlledPath::GetTarget() const
{
	return Ambient->Positions[Node];
}

// 0x004F33B0
bool mcControlledPath::IsAtEnd() const
{
	if (PathType == mcControlledAmbient::PATH_START_TO_END && Node >= Ambient->Positions.GetCount())
		return true;
	return false;
}

// 0x004F33D0
void mcControlledPath::GoToNearest(const Vector3 &position)
{
	int count = Ambient->Positions.GetCount();
	int nearest = 0;
	float nearestDist2 = FLT_MAX;
	for (int i = 0; i < count - 1; i++) {
		float x = position.x - Ambient->Positions[i].x;
		float y = position.y - Ambient->Positions[i].y;
		float z = position.z - Ambient->Positions[i].z;
		float dist2 = x * x + y * y + z * z;
		if (dist2 < nearestDist2) {
			nearestDist2 = dist2;
			nearest = i;
		}
	}
	Node = nearest;
	NextNode = nearest + 1;
	Backwards = false;
	Unknown10 = 0;
}

// 0x004F3460
const Vector3 &mcControlledPath::GetTargetDirection() const
{
	if (IsAtEnd())
		Warningf(" Already Reached the end of the path ");
	return Ambient->Directions[Node];
}
