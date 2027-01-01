// The rest of aiAmbientTraffic: what each vehicle does in a frame. All names are ours, and so is the name of the file.
#include "mcai/ambienttraffic.h"

#include "mcai/ambientvehicle.h"
#include "mcai/feedroadmanager.h"
#include "mcai/railnetwork.h"
#include "mcgame/netmgr.h"


bool RemoveWaitingVehicles = true;                       // 0x00662C28
float MaxWaitTime = 25.0f;                               // 0x00662C70

// 0x004F6740
void aiAmbientTraffic::UpdateVehicle(aiAmbientVehicle *vehicle, float seconds)
{
	if (vehicle->Collider) {
		vehicle->UpdateCollider(seconds);
		return;
	}
	if (vehicle->Damage < aiAmbientVehicle::DAMAGE_WRECK &&
		((vehicle->Rail && vehicle->NextRail) || vehicle->List == aiAmbientVehicleType::LIST_RACE)) {
		vehicle->Update(seconds);
		if (vehicle->Speed == 0.0f && !vehicle->Collider && vehicle->List != aiAmbientVehicleType::LIST_RACE)
			vehicle->UpdateStopped(seconds);
	}
}

// 0x004F67D0
bool aiAmbientTraffic::TryToDeactivate(aiAmbientVehicle *vehicle)
{
	if (!vehicle->IsShown())
		return false;

	bool isFar = true;
	bool isHidden = true;
	FeedRoadManager *roads = RAILNETWORK->FeedRoads;
	int numPlayers = roads->NumPlayers;
	for (int i = 0; i < numPlayers; i++) {
		Vector2 position(vehicle->Position.x, vehicle->Position.z);
		bool outside;
		if (vehicle->Damage >= aiAmbientVehicle::DAMAGE_STOP)
			outside = roads->GetView(i)->IsOutside(1, position);
		else
			outside = roads->GetView(i)->IsOutside(2, position);
		if (!outside)
			isFar = false;
		if (!roads->GetView(i)->IsOutside(0, position))
			isHidden = false;
	}

	// One that has waited for too long.
	bool isWaiting = false;
	if (Unknown81 < Unknown80 && isHidden && RemoveWaitingVehicles) {
		aiRailNode *node = vehicle->GetEndNode();
		if (node && (!node->NumRails || !(node->Flags & aiRailNode::FLAG_WAIT)) && vehicle->WaitTime > MaxWaitTime)
			isWaiting = true;
	}
	if (!isFar && !isWaiting)
		return false;

	if (NETMGR->IsActive())
		NETMGR->SendAmbientDeactivate(vehicle->GetIndex());
	Deactivate(vehicle);
	if (isWaiting)
		Unknown81++;
	return true;
}

// 0x004F6940
void aiAmbientTraffic::UpdateVehicles(aiAmbientVehicle *vehicles, int count, int &next, int maxFar, float seconds, float &farSeconds)
{
	farSeconds += seconds;
	for (int i = 0; i < count; i++) {
		aiAmbientVehicle *vehicle = &vehicles[i];
		if ((vehicle->Rail && vehicle->Distance != 2) || vehicle->List == aiAmbientVehicleType::LIST_RACE) {
			UpdateVehicle(vehicle, seconds);
			vehicle->UpdateDistance();
		}
	}

	int last = next;
	int index = next;
	int numFar = 0;
	for (int j = 0; numFar < maxFar && j < count; j++) {
		aiAmbientVehicle *vehicle = &vehicles[index];
		if (vehicle->Rail && vehicle->Distance == 2 && vehicle->List != aiAmbientVehicleType::LIST_RACE) {
			numFar++;
			last = index;
			UpdateVehicle(vehicle, farSeconds);
			vehicle->UpdateDistance();
		}
		index++;
		if (index >= count) {
			index = 0;
			farSeconds = seconds;
		}
	}
	next = last + 1;
	if (next >= count)
		next = 0;
}

// 0x004F6A50
void aiAmbientTraffic::UpdateVehicles(aiAmbientVehicle *vehicles, int count, int &first, int, int &next, int maxFar, float seconds,
	float &farSeconds)
{
	UpdateVehicles(vehicles, count, next, maxFar, seconds, farSeconds);

	int index = first;
	Unknown81 = 0;
	int numDeactivated = 0;
	for (int i = 0; i < count; i++) {
		if (index >= count)
			index = 0;
		aiAmbientVehicle *vehicle = &vehicles[index];
		if (vehicle->Rail && vehicle->Distance < NumDistances)
			Counts[vehicle->Distance]++;
		if (vehicle->List != aiAmbientVehicleType::LIST_RACE && vehicle->Rail) {
			NumActive++;
			const aiRail *rail = vehicle->Rail;
			if (RAILNETWORK->GetRoad(rail->Road)->Type == aiRoad::TYPE_FREEWAY)
				Unknown84++;
		}
		if (vehicle->Damage < aiAmbientVehicle::DAMAGE_WRECK && vehicle->Rail && !vehicle->NextRail)
			vehicle->FindNextRail();
		if (numDeactivated < NumToCreate && (!NETMGR->IsActive() || NETMGR->GetMyIndex() == 0) && vehicle->IsShown() && Unknown8E &&
			!vehicle->Unknown079 && TryToDeactivate(vehicle))
			numDeactivated++;
		vehicle->UpdateWaiting();
		index++;
	}
}
