// All names are ours, and so is the name of the file.
#include "mcai/railmerge.h"

#include "core/output.h"
#include "mcai/ambientvehicle.h"
#include "mcai/railnetwork.h"
#include "vector/mathutil.h"


float MergeSpace = 25.0f;                                // 0x00662D6C, besides the length of the two vehicles
float MaxMergeDistance = 45.0f;                          // 0x00662D70
float MinMergeDistance = 5.0f;                           // 0x00662D74

// 0x004F8CA0
void aiMerge::Reset()
{
	Rails[0] = Rails[1] = 0;
}

// 0x004F8CB0
bool aiMerge::AddRail(aiRail *rail)
{
	for (unsigned char i = 0; i < NumRails; i++) {
		if (!Rails[i]) {
			Rails[i] = rail;
			if (i == 1) {
				// Both have room for as much as the shorter one.
				short limit = (short)(Min(Rails[0]->SpeedLimit * 0.1f, Rails[1]->SpeedLimit * 0.1f) * 10.0f);
				Rails[0]->SpeedLimit = limit;
				Rails[1]->SpeedLimit = limit;
				Rails[0]->Flags |= aiRail::FLAG_MERGE;
				Rails[1]->Flags |= aiRail::FLAG_MERGE;
			}
			return true;
		}
	}
	const Vector3 &position = RAILNETWORK->GetNode(rail->EndNode)->Position;
	Warningf("Road %d , Dest Node pos <%f,%f,%f> has more than 2 rails merging ", Rails[0]->Road, position.x, position.y, position.z);
	return false;
}

// 0x004F8D90
void aiMergeNode::SetFirst(unsigned char rail, aiAmbientVehicle *vehicle)
{
	aiAmbientVehicle *&first = Vehicles[rail];
	if (!first || vehicle->GetRailPart() > first->GetRailPart())
		first = vehicle;
}

// 0x004F8DC0
void aiMergeNode::Reset()
{
	Vehicles[0] = Vehicles[1] = 0;
	aiMerge::Reset();
}

// 0x004F8DD0
void aiMergeNode::Enter(aiAmbientVehicle *vehicle, unsigned char &rail)
{
	for (rail = 0; rail < NumRails; rail++) {
		if (vehicle->Rail == Rails[rail]) {
			SetFirst(rail, vehicle);
			return;
		}
	}
	rail = NoRail;
}

// 0x004F8E20
void aiMergeNode::Leave(aiAmbientVehicle *vehicle)
{
	if (Vehicles[vehicle->MergeRail] == vehicle)
		Vehicles[vehicle->MergeRail] = 0;
}

// 0x004F8E40
int aiMergeNode::GetState(aiAmbientVehicle *vehicle, aiAmbientVehicle *&other)
{
	other = 0;
	SetFirst(vehicle->MergeRail, vehicle);
	if (GetNumVehicles() < NumRails)
		return STATE_FREE;

	unsigned char rivalRail = vehicle->MergeRail == 0;
	aiAmbientVehicle *rival = Vehicles[rivalRail];
	aiRailNode *node = RAILNETWORK->GetNode(vehicle->Rail->EndNode);
	float dist = node->Position.Dist(vehicle->GetPosition());
	float rivalDist = node->Position.Dist(rival->GetPosition());
	if (rival->GetPosition().Dist(vehicle->GetPosition()) < MinMergeDistance) {
		if (dist > rivalDist) {
			other = rival;
			return STATE_BLOCKED;
		}
		return STATE_FREE;
	}
	float space = dist - rivalDist;
	if (space > 1.5f && space < rival->Type->HalfSize.y + vehicle->Type->HalfSize.y + MergeSpace && dist < MaxMergeDistance) {
		other = rival;
		return STATE_FOLLOW;
	}
	if (vehicle == Vehicles[vehicle->MergeRail] && vehicle->Speed < 5.0f)
		return STATE_FIRST;
	return STATE_FREE;
}
