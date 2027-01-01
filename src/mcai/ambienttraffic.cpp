// The file name is in the exe. aiAmbientTraffic, GetVehicleIndex, SetVehiclePosition, ChangeLanes, SetNextRail, ActivateVehicle and
// NetworkingPostQuit are in its messages; the other names are ours.
#include "mcai/ambienttraffic.h"

#include <float.h>
#include <math.h>

#include "core/new.h"
#include "core/output.h"
#include "data/args.h"
#include "data/parser.h"
#include "data/random.h"
#include "mcai/ambientaudio.h"
#include "mcai/ambientvehicle.h"
#include "mcai/feedroadmanager.h"
#include "mcai/railmerge.h"
#include "mcai/railnetwork.h"
#include "mcgame/mcdata.h"
#include "mcgame/netmgr.h"
#include "mcgame/player.h"
#include "mcgame/playermgr.h"
#include "mcgame/racebase.h"
#include "ph/collider.h"
#include "ph/level.h"
#include "ph/simulator.h"
#include "vector/geometry.h"
#include "vector/mathutil.h"
#include "data/timemgr.h"
#include "gfx/rstate.h"
#include "mcgame/car.h"
#include "vehicle/gyro.h"
#include "vehicle/sim.h"


void operator delete[](void *block);

inline float Square(float x)
{
	return x * x;
}

// For Update.
inline aiAmbientVehicle *aiRaceVehiclePool::GetVehicles()
{
	return GetCount() ? &(*Vehicles)[0] : 0;
}

aiAmbientTraffic *TRAFFIC;                               // 0x0069947C
float MaxWayDistance = 65.0f;                            // 0x00662C00, behind the player
float MinWayDistance = 95.0f;                            // 0x00662C04
float MaxWayDot = -0.9965f;                              // 0x00662C08
float MaxWaySkill = 0.21f;                               // 0x00662C0C
float MaxHeightDifference = 1.5f;                        // 0x00662C10, our name
float Unknown00662C14 = 0.333f;                          // how far a change of lanes takes it, for its speed
bool Unknown00662C18 = true;                             // if they change lanes at all
float MinLaneChange2 = 169.0f;                           // 0x00662C1C
int PerFrameCreate = 2;                                  // 0x00662C20
int InitialCreate = 25;                                  // 0x00662C24
float MinGap = 15.0f;                                    // 0x00662C2C
int Unknown00662C30 = 25;
bool Unknown00662C34 = true;                             // it takes the roads in their order, not by chance
int MaxPlaces = 10;                                      // 0x00662C38, that FindPlace tries
int Unknown00662C3C = 10;
bool Paused;                                             // 0x00699480, for tests, a guess
static int FadeStep;                                     // 0x00699484, for this frame

// 0x004E5A20
bool aiAmbientCreator::IsFull()
{
	return NumCreated >= MaxCreated;
}

// 0x004E5A40
void aiAmbientCreator::SetNumRoads(unsigned char count)
{
	NumRoads = count;
}

// 0x004E5A50
void aiAmbientCreator::Reset()
{
	NumPasses = 0;
	NextRoad = 0;
	RoadsPerFrame = 3;
	NumRailsLeft = -1;
	LastRail = -1;
	NumCreated = 0;
	MaxCreated = 60;
	MaxLaneChanges = 1;
	NumLaneChanges = 0;
	for (unsigned char i = 0; i < NumRoads; i++)
		Types[i] = -1;
}

// 0x004E5AA0
void aiAmbientCreator::SetType(unsigned char road, int type)
{
	Types[road] = type;
}

// 0x004E5AB0
void aiAmbientCreator::NextPass()
{
	NextRoad = 0;
	NumPasses++;
}

// 0x004E5AC0
void aiRaceVehiclePool::ResetNext()
{
	Next = 0;
	Unknown04 = 0;
}

// 0x004E5AD0, the linker merged it with mcTrackPiece::Reset.
void aiRaceVehiclePool::Reset()
{
	Next = 0;
	Unknown04 = 0;
	Step = 0;
}

// 0x004E5AE0
void aiAmbientTraffic::Destroy()
{
	delete TRAFFIC;
	TRAFFIC = 0;
}

// 0x004E5B00
void aiAmbientTraffic::ClearCounts()
{
	for (int i = 0; i < NumDistances; i++)
		Counts[i] = 0;
}

// 0x004E5B20
void aiAmbientTraffic::NetworkingPostQuit(int peer)
{
	bool all = peer == 0;
	if (!all && !PLAYERMGR->IsValid(peer)) {
		Warningf("aiAmbientTraffic::NetworkingPostQuit - invalid player %d", peer);
		return;
	}
	for (int i = 0; i < NumVehicles; i++) {
		if (!Vehicles[i].Rail)
			continue;
		if (all) {
			Vehicles[i].ForgetPlayer(GetPlayer(peer));
		} else {
			for (int j = 0; j < PLAYERMGR->GetNumPlayers(); j++) {
				if (PLAYERMGR->IsValid(j))
					Vehicles[i].ForgetPlayer(GetPlayer(j));
			}
		}
	}
}

// 0x004E5C20
void aiAmbientTraffic::FileIO(datParser &parser)
{
	parser.AddValue("InitialCreate", &InitialCreate);
	parser.AddValue("PerFrameCreate", &PerFrameCreate);
}

// 0x004E5C60
bool aiAmbientTraffic::SetVehiclePosition(int index, const Vector3 &position)
{
	aiAmbientVehicle &vehicle = Vehicles[index];
	if (!vehicle.Rail) {
		Errorf("aiAmbientTraffic::SetVehiclePosition - vehicle %d not active", index);
		return false;
	}
	aiAmbientCollider *collider = vehicle.Collider;
	if (!collider) {
		if (vehicle.AcquireCollider()) {
			Warningf("aiAmbientTraffic::SetVehiclePosition - collider set for vehicle %d", index);
			collider = vehicle.Collider;
		} else {
			Errorf("aiAmbientTraffic::SetVehiclePosition - vehicle %d has no collider and none are available", index);
			return false;
		}
	}
	collider->OwnInertialCS.Matrix.d.Set(position);
	return true;
}

// 0x004E5D00
bool aiAmbientTraffic::ChangeLanes(int index, unsigned short fromRail, unsigned short toRail, float targetT)
{
	aiAmbientVehicle &vehicle = Vehicles[index];
	if (!vehicle.Rail) {
		Warningf("Tried to change lanes on an inactive vehicle");
		return false;
	}
	if (vehicle.Rail != RAILNETWORK->GetRail(fromRail)) {
		Warningf("aiAmbientTraffic::ChangeLanes() - fromRail doesn't match");
		return false;
	}
	vehicle.SetRail(toRail, targetT);
	vehicle.LaneChange = 2;
	return true;
}

// 0x004E5D80
bool aiAmbientTraffic::ChangeLanes(aiAmbientVehicle *vehicle, unsigned short rail, float part)
{
	vehicle->SetRail(rail, part);
	vehicle->LaneChange = 2;
	Creator.NumLaneChanges++;
	return true;
}

// 0x004E5DB0
bool aiAmbientTraffic::SetNextRail(int index, unsigned short rail, unsigned short nextRail)
{
	aiAmbientVehicle &vehicle = Vehicles[index];
	if (!vehicle.Rail) {
		Warningf("Tried to change lanes on inactive vehicle %d", index);
		return false;
	}
	if (vehicle.Rail != RAILNETWORK->GetRail(rail)) {
		Warningf("aiAmbientTraffic::SetNextRail() - currentRail for vehicle %d doesn't match", index);
		return false;
	}
	vehicle.NextRail = RAILNETWORK->GetRail(nextRail);
	return true;
}

// 0x004E5E30
int aiAmbientTraffic::GetVehicleIndex(const aiAmbientVehicle *vehicle)
{
	if (vehicle && vehicle >= Vehicles && vehicle <= &Vehicles[NumVehicles - 1])
		return ((unsigned int)vehicle - (unsigned int)Vehicles) / sizeof(aiAmbientVehicle);
	Warningf("Called GetVehicleIndex() on controlled vehicle?");
	return -1;
}


// 0x004E5E90
int aiAmbientTraffic::GetDistanceClass(const Vector3 &position)
{
	float dist2 = Square(gfxRenderState::GetCamera().d.x - position.x) + Square(gfxRenderState::GetCamera().d.z - position.z);
	if (dist2 < ViewDistances[0])
		return 0;
	if (dist2 < ViewDistances[1])
		return 1;
	if (dist2 < ViewDistances[2])
		return 2;
	return 3;
}

// 0x004E5F00
int aiAmbientTraffic::GetPlayerDistanceClass(const Vector3 &position)
{
	float nearest = FLT_MAX;
	Vector2 place(position.x, position.z);
	FeedRoadManager *roads = RAILNETWORK->FeedRoads;
	int count = roads->NumPlayers;
	for (int i = 0; i < count; i++) {
		float dist2 = roads->GetView(i)->Zones[0].Center.Dist2(place);
		if (dist2 < nearest)
			nearest = dist2;
	}
	if (nearest < PlayerDistances[0])
		return 0;
	if (nearest < PlayerDistances[1])
		return 1;
	if (nearest < PlayerDistances[2])
		return 2;
	return 3;
}


// 0x004E5FE0
bool aiAmbientTraffic::IsFree(const aiRail *rail, float part, const aiAmbientVehicleType *type)
{
	Vector3 position, direction;
	RAILNETWORK->GetPosition(rail, part, position);
	RAILNETWORK->GetDirection(rail, part, direction);
	direction.Normalize();
	float distance;
	aiObstacle *lists[9];
	unsigned short cell = RAILNETWORK->Obstacles->GetCell(position);
	RAILNETWORK->Obstacles->GetNeighbors(cell, lists);
	for (int i = 0; i < 9; i++) {
		for (aiObstacle *obstacle = lists[i]; obstacle; obstacle = obstacle->Next) {
			if (obstacle->Virtual14() == aiAmbientVehicle::OBSTACLE_TYPE) {
				aiAmbientVehicle *vehicle = (aiAmbientVehicle *)obstacle;
				if (vehicle->Rail == rail) {
					distance = (vehicle->RailPart - part) / vehicle->InvRailLength;
					if (vehicle->GetRadius() + type->Radius + MinGap > distance)
						return false;
				} else if (vehicle->NextRail == rail) {
					distance = sqrtf(position.Dist2(vehicle->GetObstacleMatrix().d));
					if (vehicle->GetRadius() + type->Radius + MinGap > distance)
						return false;
				} else {
					Vector2 size;
					vehicle->GetSize(size);
					Vector2 halfSize = type->HalfSize;
					if (FUN_00610240(position, direction, halfSize.y + MinGap, halfSize.x, vehicle->GetObstacleMatrix().d,
						vehicle->GetObstacleMatrix().c, size.y, size.x))
						return false;
				}
			} else {
				Vector2 size;
				float radius = obstacle->GetSize(size);
				distance = sqrtf(position.Dist2(obstacle->GetObstacleMatrix().d));
				if ((type->Radius + radius) + MinGap > distance)
					return false;
			}
		}
	}
	return true;
}

// 0x004E6220
aiObstacle *aiAmbientTraffic::FindObstacle(aiAmbientVehicle *vehicle, const Vector3 &position, const Vector3 &start,
	const Vector3 &direction, float distance, float width)
{
	if (vehicle->Collider)
		return 0;
	aiObstacle *lists[9];
	aiObstacleGrid *grid = RAILNETWORK->Obstacles;
	grid->GetNeighbors(grid->GetCell(position), lists);
	for (int i = 0; i < 9; i++) {
		for (aiObstacle *obstacle = lists[i]; obstacle; obstacle = obstacle->Next) {
			if (obstacle != vehicle && fabs(obstacle->GetObstacleMatrix().d.y - position.y) < MaxHeightDifference
				&& position.Dist2(obstacle->GetObstacleMatrix().d) < distance * distance
				&& FUN_00611450(start, direction, obstacle->GetObstacleMatrix().d) < width * width)
				return obstacle;
		}
	}
	return 0;
}

// 0x004E6350
bool aiAmbientTraffic::Deactivate(aiAmbientVehicle *vehicle)
{
	if (!vehicle->Rail) {
		Warningf("Tried to deactivate an inactive vehicle");
		return false;
	}
	vehicle->Deactivate();
	return true;
}

// 0x004E6380
bool aiAmbientTraffic::FadeIn(unsigned char &alpha)
{
	int value = alpha + FadeStep;
	alpha = value;
	return value > 255;
}

// 0x004E63A0
void aiAmbientTraffic::BreakLoose(aiAmbientVehicle *vehicle)
{
	if (PHLEVEL->States[vehicle->LevelIndex] == phLevel::STATE_STATIC)
		PHSIM->TryToBreak(vehicle, 0, 1e12f);
}

// 0x004E63D0
void aiAmbientTraffic::FUN_004e63d0(int unknown)
{
	Unknown00662C30 = unknown;
	RAILNETWORK->SetTrafficDensity(unknown);
}

// 0x004E63F0
void aiAmbientTraffic::FUN_004e63f0(float scale)
{
	ViewDistances[0] = Square(scale * 50.0f);
	ViewDistances[1] = Square(scale * 200.0f);
	ViewDistances[2] = Square(scale * 300.0f);
}

// 0x004E64B0
aiAmbientVehicle *aiAmbientVehicleList::Find(aiAmbientVehicle *vehicle)
{
	if (vehicle) {
		int index = -1;
		for (int i = 0; i < Vehicles.GetCount(); i++) {
			if (Vehicles[i] == vehicle) {
				index = i;
				break;
			}
		}
		if (index >= 0)
			return Vehicles[index];
	} else if (Vehicles.GetCount() > 0) {
		return Vehicles.Last();
	}
	return 0;
}

// 0x004E6500
aiAmbientCreator::aiAmbientCreator()
{
	NumRoads = MaxRoads;
	Reset();
}

// 0x004E6510
aiAmbientVehicleType *aiRaceVehiclePool::GetType(int index)
{
	return (*Types)[index];
}

// 0x004E6520
aiAmbientVehicleType *aiAmbientTraffic::GetType(int index)
{
	return Types[index];
}

// 0x004E6530
int aiAmbientTraffic::GetNumTypes()
{
	return Types.GetCount();
}

// 0x004E6540
void aiAmbientTraffic::FUN_004e6540()
{
	AMBIENTAUDIO->Reset();
	for (int i = 0; i < Types.GetCount(); i++) {
		bool unused = Types[i]->Loaded && !(Types[i]->Lists[aiAmbientVehicleType::LIST_TRAFFIC].Vehicles.GetSize() > 0)
			&& Types[i]->Lists[aiAmbientVehicleType::LIST_RACE].Vehicles.GetSize() > 0;
		if (unused)
			Types[i]->Release();
		Types[i]->Lists[aiAmbientVehicleType::LIST_RACE].Vehicles.Clear();
	}
	Displayf("Finished Releasing Race Layer Ambient Vehicle Pool");
}

// 0x004E65C0
void aiAmbientTraffic::LoadRaceTypes(mcRaceBase *race)
{
	Displayf("Started Loading Race Specific Ambient Types ..");
	int numAmbients = race->ControlledAmbients.GetCount();
	short counts[40] = { 0 };
	int i;
	for (i = 0; i < numAmbients; i++) {
		int type = Table.Find(race->ControlledAmbients[i].Model);
		counts[type]++;
	}
	for (i = 0; i < Types.GetCount(); i++) {
		short count = counts[i];
		if (count > 0) {
			Types[i]->Lists[aiAmbientVehicleType::LIST_RACE].Vehicles.Resize(count);
			if (!Types[i]->Loaded)
				Types[i]->Load(count);
		}
	}
	Displayf("Finished Loading Race Specific Ambient Types ..");
}

// 0x004E6680
void aiAmbientTraffic::DestroyTypes()
{
	for (int i = 0; i < Types.GetCount(); i++) {
		delete Types[i];
		Types[i] = 0;
	}
	Types.Clear();
}


// 0x004E6760
int aiAmbientTraffic::ChooseType(unsigned char road, int numTypes)
{
	float best = -FLT_MAX;
	int found = -1;
	for (int i = 0; i < numTypes; i++) {
		float weight = Table.GetWeight(road, i);
		if (weight > 0.0f) {
			float share = 0.0f;
			atArray<aiAmbientVehicle *> &vehicles = GetType(i)->Lists[aiAmbientVehicleType::LIST_TRAFFIC].Vehicles;
			if (NumActive > 0)
				share = (float)(vehicles.GetSize() - vehicles.GetCount()) / NumActive;
			weight = weight - share;
			if (weight > best && GetType(i)->Lists[aiAmbientVehicleType::LIST_TRAFFIC].Vehicles.GetSize() > 0) {
				best = weight;
				found = i;
			}
		}
	}
	if (found != -1 && GetType(found)->Lists[aiAmbientVehicleType::LIST_TRAFFIC].GetLast())
		return found;
	return -1;
}

// 0x004E6850
bool aiAmbientTraffic::FindPlace(unsigned short railIndex, float &part, const aiAmbientVehicleType *type, bool hidden)
{
	FeedRoadManager *roads = RAILNETWORK->FeedRoads;
	int numPlayers = roads->NumPlayers;
	float last = 0.9f;
	float first = 0.1f;
	aiRail *rail = RAILNETWORK->GetRail(railIndex);
	bool allInside = false;
	int numInside = 0;
	int i, j;
	if (hidden) {
		Vector3 points[3];
		RAILNETWORK->GetFlatPosition(rail, 0.0f, points[0]);
		RAILNETWORK->GetFlatPosition(rail, 1.0f, points[1]);
		RAILNETWORK->GetFlatPosition(rail, 0.5f, points[2]);
		for (i = 0; i < 3; i++) {
			Vector2 place(points[i].x, points[i].z);
			bool outside = true;
			for (j = 0; j < numPlayers; j++) {
				if (!roads->GetView(j)->IsOutside(0, place)) {
					outside = false;
					break;
				}
			}
			if (outside) {
				for (j = 0; j < numPlayers; j++) {
					if (roads->GetView(j)->Contains(2, place)) {
						numInside++;
						if (i == 2 && numInside == 0) {
							first = 0.25f;
							last = 0.75f;
						}
					} else if (i == 0) {
						first = 0.5f;
					} else if (i == 1) {
						last = 0.5f;
					}
				}
			}
		}
		if (numInside == 0)
			return false;
		if (numPlayers * 3 == numInside && !(rail->Flags & aiRail::FLAG_CURVE))
			allInside = true;
	}

	int count = Min(MaxPlaces, (int)(rail->Length / Spacing * 0.1f + 1.0f));
	float step = (last - first) / count;
	part = Max(Random.frand(), first);
	Creator.NumCreated++;
	for (i = 0; i < count; i++) {
		part += step;
		if (part > last)
			part = first;
		Vector3 position;
		RAILNETWORK->GetFlatPosition(rail, part, position);
		if (hidden && !allInside) {
			Vector2 place(position.x, position.z);
			bool outside = true;
			for (j = 0; j < numPlayers; j++) {
				if (!roads->GetView(j)->IsOutside(0, place)) {
					outside = false;
					break;
				}
			}
			if (outside) {
				for (j = 0; j < numPlayers; j++) {
					Vector2 place(position.x, position.z);
					if (roads->GetView(j)->Contains(2, place) && IsFree(rail, part, type))
						return true;
				}
			}
		} else if (IsFree(rail, part, type)) {
			return true;
		}
	}
	return false;
}

// 0x004E6BA0
void aiAmbientTraffic::UpdateRaceVehicles(aiRaceVehiclePool &pool, atArray<aiRaceVehicle> &vehicles)
{
	int count = vehicles.GetCount();
	for (int i = 0; i < count; i++)
		vehicles[i].Update();
}

// 0x004E6BD0
int aiAmbientTraffic::ActivateVehicle(int index, int type, unsigned short rail, float position, int variant)
{
	aiAmbientVehicle *wanted = index >= 0 ? &Vehicles[index] : 0;
	aiAmbientVehicle *vehicle = GetType(type)->Lists[aiAmbientVehicleType::LIST_TRAFFIC].Find(wanted);
	if (vehicle) {
		if (vehicle->GetIndex() == -1)
			Quitf("You tried to get an ambient vehilce which belongs to a Controlled pool");
		if (vehicle->Activate(rail, position, variant))
			return vehicle->GetIndex();
	} else {
		Warningf("aiAmbientTraffic::ActivateVehicle() - no available ambient vehicle with index %d of type %d", index, type);
	}
	return -1;
}

// 0x004E6C70
void aiAmbientTraffic::MakeWay(aiAmbientVehicle *vehicle, const Vector3 &position, const Vector3 &direction)
{
	Vector3 offset;
	offset.Subtract(position, vehicle->GetObstacleMatrix().d);
	Vector3 right = direction;
	right.RotateY(-PI / 2.0f);
	float side = right.DotProduct(offset);
	BreakLoose(vehicle);
	float limit = 1.0f;
	if (!(RAILNETWORK->Flags & aiRailNetwork::FLAG_LEFT_LANES))
		limit = -1.0f;
	if (side > limit)
		vehicle->Side = -1;
	else
		vehicle->Side = 1;
}


// 0x004E6D40
void aiAmbientTraffic::MakeWayForPlayer()
{
	mcPlayer *player = GetPlayer(0);
	if (player->Car->Gyro->RollSign)
		return;
	if (player->GetVelocity().Mag2() < Square(10.0f * MPH))
		return;
	const Vector3 &position = player->GetMatrix().d;
	Vector3 start, end, point, direction;
	start.Scale(player->GetMatrix().c, -MinWayDistance);
	start.Add(position);
	end.Scale(player->GetMatrix().c, -MaxWayDistance);
	end.Add(position);
	direction.Scale(player->GetMatrix().c, -MinWayDistance);
	unsigned short lastCell = 0xffff;
	for (float t = 0.0f; t < 1.0f; t += 0.1f) {
		point.Lerp(t, end, start);
		unsigned short cell = RAILNETWORK->Obstacles->GetCell(point);
		if (cell != lastCell && cell != 0xffff) {
			for (aiObstacle *obstacle = RAILNETWORK->Obstacles->GetFirst(cell); obstacle; obstacle = obstacle->Next) {
				if (obstacle->Virtual14() != aiAmbientVehicle::OBSTACLE_TYPE)
					continue;
				aiAmbientVehicle *vehicle = (aiAmbientVehicle *)obstacle;
				if (vehicle->List != aiAmbientVehicleType::LIST_TRAFFIC)
					continue;
				int kind = vehicle->Type->Kind;
				if ((kind == 0 || kind == 2 || kind == 3) && kind != 6 && vehicle->Speed > 10.0f * MPH && vehicle->Skill < MaxWaySkill
					&& fabs(vehicle->GetObstacleMatrix().d.y - position.y) < MaxHeightDifference) {
					float dot = player->GetMatrix().c.Dot(vehicle->GetObstacleMatrix().c);
					if (dot < MaxWayDot && dot > -1.0f) {
						float dist2 = position.Dist2(vehicle->GetObstacleMatrix().d);
						if (dist2 > MaxWayDistance * MaxWayDistance && dist2 < MinWayDistance * MinWayDistance) {
							float lineDist2 = FUN_00611450(position, direction, vehicle->GetObstacleMatrix().d);
							float width = 3.0f;
							if (vehicle->Rail)
								width = vehicle->Rail->Width * 0.05f;
							if (lineDist2 < width * width && !vehicle->Collider) {
								Vector3 back;
								back.Negate(vehicle->Matrix.c);
								MakeWay(vehicle, position, back);
							}
						}
					}
				}
			}
		}
		lastCell = cell;
	}
}

// 0x004E7110
void aiAmbientTraffic::TryToChangeLanes(aiAmbientVehicle *vehicles, int index, const Vector3 &direction, unsigned short rail, float angle, float part)
{
	float halfWidth = vehicles[index].Rail->Width * 0.05f;
	aiAmbientVehicle &vehicle = vehicles[index];
	Vector3 position = vehicle.Position;
	Vector3 right = direction;
	right.RotateY(angle);
	position.AddScaled(right, vehicle.Rail->Width * 0.1f);
	if (FindObstacle(&vehicle, position, position, direction, 25.0f, halfWidth))
		return;
	Vector3 start, end;
	RAILNETWORK->GetPosition(RAILNETWORK->GetRail(rail), part, start);
	RAILNETWORK->GetPosition(RAILNETWORK->GetRail(rail), 1.0f, end);
	if (start.Dist2(end) < MinLaneChange2)
		return;
	if (NETMGR->GetMyIndex() >= 0)
		NETMGR->SendAmbientChangeLanes(index, RAILNETWORK->GetIndex(vehicle.Rail), rail, part);
	ChangeLanes(&vehicle, rail, part);
}

// 0x004E72C0
bool aiAmbientTraffic::Deactivate(int index)
{
	return Deactivate(&Vehicles[index]);
}

// 0x004E72E0
void aiAmbientTraffic::FUN_004e72e0()
{
	FUN_004e63f0(1.0f);
}

// 0x004E7480
void aiAmbientCreator::ChooseTypes(aiAmbientTraffic *traffic)
{
	for (unsigned char i = 0; i < NumRoads; i++)
		SetType(i, traffic->ChooseType(i, traffic->GetNumTypes()));
}

// The last statement of the loop does nothing. The exe has the call (0x004E759B), probably of a debug message that was compiled out.
// 0x004E74D0
bool aiAmbientTraffic::LoadTypes(const char *city)
{
	Table.Load(city, CurrentRace.GetTimeOfDayName());
	short count = Table.GetCount();
	if (count > 0) {
		Types.SetCount(count);
		for (int i = 0; i < GetNumTypes(); i++) {
#line 0x353
			Types[i] = NEW aiAmbientVehicleType;
			GetType(i)->Load(Table.GetEntry(i)->Name, Table.GetEntry(i)->Count);
			NumVehicles += Table.GetEntry(i)->Count;
			Table.GetEntry(i);
		}
	}
	if (count < 1) {
		Types.SetCount(1);
#line 0x365
		Types[0] = NEW aiAmbientVehicleType;
		GetType(0)->Load("va_accord_l", 300);
		NumVehicles = 300;
	}
	return true;
}

// 0x004E7630
int aiAmbientTraffic::ChooseType(const aiRoad *road, int numTypes)
{
	unsigned char hood = road->Hood;
	int type = ChooseType(hood, numTypes);
	if (type == -1 && road->Type == aiRoad::TYPE_FREEWAY) {
		for (int i = 0; i < numTypes; i++) {
			if (GetType(i)->Lists[aiAmbientVehicleType::LIST_TRAFFIC].GetLast())
				return i;
			Displayf("VehType %s is not available", GetType(i)->Name);
		}
		return -1;
	}
	return type;
}


// 0x004E76C0
bool aiAmbientTraffic::CreateVehicle(int type, unsigned short road, bool hidden)
{
	const aiAmbientVehicleType *vehicleType = GetType(type);
	float length = vehicleType->HalfSize.y;
	const aiRoad *place = RAILNETWORK->GetRoad(road);
	if (place->Capacity - place->Occupied < length * 2.0f)
		return false;
	int numRails = place->NumRails;
	int i = 0;
	int index;
	if (Creator.LastRail != -1) {
		index = Creator.LastRail;
		i = numRails - Creator.NumRailsLeft;
		Creator.NumRailsLeft = -1;
		Creator.LastRail = -1;
	} else {
		index = Random.irand(0, numRails);
	}
	for (; i < numRails && !Creator.IsFull(); i++) {
		index++;
		if (index >= numRails)
			index = 0;
		unsigned short number = place->Rails[index];
		const aiRail *rail = RAILNETWORK->GetRail(number);
		float capacity = rail->Length * place->TrafficDensity * 0.1f;
		if (!(rail->Flags & (aiRail::FLAG_4 | aiRail::FLAG_SIDEWALK | aiRail::FLAG_MERGE)) && capacity > rail->Occupied.Get()) {
			float part = 0.0f;
			if (FindPlace(number, part, vehicleType, hidden)) {
				int variant = Random.irand(256);
				int vehicle = ActivateVehicle(-1, type, number, part, variant);
				if (vehicle >= 0) {
					if (NETMGR->GetMyIndex() >= 0)
						NETMGR->SendAmbientActivate(vehicle, type, variant, number, part);
					return true;
				}
			}
		}
	}
	if (road > Creator.NextRoad && i < numRails && Creator.IsFull()) {
		Creator.NumRailsLeft = numRails - i;
		Creator.LastRail = index;
	}
	return false;
}


// 0x004E7910
void aiAmbientTraffic::ChangeSomeLanes(aiAmbientVehicle *vehicles, int count, int first, int step, aiAmbientCreator &creator)
{
	int last = first + step;
	if (last > count)
		last = count;
	creator.NumLaneChanges = 0;
	for (int i = first; i < last; i++) {
		if (creator.NumLaneChanges >= creator.MaxLaneChanges)
			return;
		aiAmbientVehicle &vehicle = vehicles[i];
		const aiRail *rail = vehicle.Rail;
		if (!rail || vehicle.Distance > 1 || rail->Flags & aiRail::FLAG_MERGE)
			continue;
		float distance = vehicle.Type->FrontLength + 50.0f;
		Vector3 ahead = vehicle.Position;
		Vector3 start;
		start = vehicle.Matrix.d;
		const aiRailNode *node = RAILNETWORK->GetNode(rail->EndNode);
		Vector3 end = node->Position;
		Vector3 direction;
		direction.Subtract(end, start);
		direction.Normalize();
		ahead.AddScaled(direction, distance);
		float width = rail->Width * 0.05f;
		aiObstacle *obstacle = FindObstacle(&vehicle, ahead, start, direction, distance, width);
		if (vehicle.LaneChange)
			continue;
		const aiRoad *road = RAILNETWORK->GetRoad(rail->Road);
		if (road->Type != aiRoad::TYPE_ROAD && road->Type != aiRoad::TYPE_FREEWAY)
			continue;
		if (rail->Flags & aiRail::FLAG_CURVE || vehicle.RailPart < 0.05f)
			continue;
		bool left = rail->Left != 0xffff && !(RAILNETWORK->GetRail(rail->Left)->Flags & aiRail::FLAG_MERGE);
		bool right = rail->Right != 0xffff && !(RAILNETWORK->GetRail(rail->Right)->Flags & aiRail::FLAG_MERGE);
		if (!left && !right)
			continue;
		float margin = Random.frand(20.0f, 30.0f);
		float speed = vehicle.Speed;
		float room = vehicle.GetSpeedCoeff() * speed;
		float part = (room * Unknown00662C14 + margin) * vehicle.InvRailLength + vehicle.RailPart;
		if (part >= 1.0f)
			continue;
		if (!obstacle || obstacle->Virtual14() == 0 || obstacle->Virtual14() == 1)
			continue;
		const Vector3 &velocity = vehicle.GetVelocity();
		const Vector3 &obstacleVelocity = obstacle->GetVelocity();
		if (velocity.Dot(obstacleVelocity) > 0.0f && obstacle->GetVelocity().Mag2() > vehicle.GetVelocity().Mag2())
			continue;
		if (!vehicle.LaneChange && left)
			TryToChangeLanes(vehicles, i, direction, rail->Left, PI / 2, part);
		if (!vehicle.LaneChange && right)
			TryToChangeLanes(vehicles, i, direction, rail->Right, -PI / 2, part);
	}
}

// 0x004E7CC0
void aiAmbientTraffic::ChooseTypes()
{
	Creator.ChooseTypes(this);
}

// 0x004E7CD0
void aiRaceVehiclePool::Destroy()
{
	if (Vehicles) {
		bool allSpawned = true;
		for (int i = 0; i < Vehicles->GetCount(); i++) {
			if (!(*Vehicles)[i].Unknown079) {
				Displayf(" Controlled Vehicle is not spwaned");
				allSpawned = false;
			}
			if ((*Vehicles)[i].Collider)
				Displayf(" Controlled Vehicle %d has a collider", i);
		}
		if (!allSpawned)
			Quitf("Some Vehicles were not spawned");
		Vehicles->Clear();
		delete Vehicles;
		Vehicles = 0;
	}
	Types = 0;
	Table = 0;
}

// 0x004E7DC0
void aiAmbientTraffic::Reset()
{
	aiAmbientVehicle::FUN_004ec410();
	Creator.Reset();
	if (CurrentRace.AmbientDensity && CurrentRace.Unknown162) {
		int i;
		Unknown118 = 0;
		FadeStep = 0;
		for (i = 0; i < NumVehicles; i++)
			Vehicles[i].LeaveTraffic();
		for (i = 0; i < GetNumTypes(); i++)
			GetType(i)->SortLists();
		aiAmbientCollider::ResetAll();
		aiAmbientVehicle::ResetEffects();
		NumToCreate = InitialCreate;
		NextLaneChange = 0;
		Unknown114 = 0;
		Creator.Reset();
		ChooseTypes();
		Frame = 0;
		NumActive = 0;
		Unknown80 = 2;
		Unknown81 = 0;
		MergeMgr->Reset();
		Unknown84 = 0;
		Unknown88 = 15;
	}
	int count = RaceVehicles.GetCount();
	for (int i = 0; i < count; i++)
		RaceVehicles[i].Reset();
	RacePool.ResetNext();
	NumActive = 0;
	AMBIENTAUDIO->Reset();
	ClearCounts();
	Unknown8F = false;
	NextFar = 0;
	FarSeconds = 0.0f;
	Unknown8D = true;
	Unknown8E = true;
	FUN_004e72e0();
}

// 0x004E7F30
void aiAmbientTraffic::FUN_004e7f30()
{
	RacePool.Destroy();
	RaceVehicles.Clear();
	HasRaceVehicles = false;
}

// 0x004E7F80
bool aiAmbientTraffic::Load(const char *city, int)
{
	if (NumVehicles) {
		delete[] Vehicles;
		Vehicles = 0;
		NumVehicles = 0;
	}
	DestroyTypes();
	aiAmbientAudio::Create();
	if (CurrentRace.AmbientDensity && CurrentRace.Unknown162) {
		aiAmbientVehicle::CreateEffects();
		aiAmbientCollider::Create();
		parFileIO::Load();
		int numPerType = -1;                             // not used
		datArgParser::Get("npertraffictype", 0, numPerType);
		LoadTypes(city);
	}
	if (RAILNETWORK->NumRails) {
		if (NumVehicles)
#line 0x324
			Vehicles = NEW aiAmbientVehicle[NumVehicles];
		int number = 0;
		int type = 0;
		for (short i = 0; i < NumVehicles; i++) {
			number++;
			if (number > GetType(type)->Lists[aiAmbientVehicleType::LIST_TRAFFIC].Vehicles.GetSize()) {
				number = 1;
				do {
					type++;
				} while (GetType(type)->Lists[aiAmbientVehicleType::LIST_TRAFFIC].Vehicles.GetSize() < number);
			}
			Vehicles[i].Init(GetType(type), aiAmbientVehicleType::LIST_TRAFFIC, i);
		}
	} else {
		NumVehicles = 0;
	}
	Creator.SetNumRoads(Table.Densities.GetCount());
	ChooseTypes();
	Step = NumVehicles / 30 + 1;
	MergeMgr->Init();
	return true;
}


// 0x004E8140
void aiAmbientTraffic::CreateVehicles(int count, bool isFirst)
{
	FeedRoadManager *roads = RAILNETWORK->FeedRoads;
	if (isFirst)
		roads->FindAll();
	if (!roads->HasRoads())
		return;
	if (count == 0 || NETMGR->IsActive() && NETMGR->GetMyIndex() != 0)
		return;
	int done = 0;                                        // the vehicles, or the roads that it tried
	if (Unknown00662C34) {
		int numRoads = roads->Roads[0].GetCount();
		int limit = Creator.NextRoad + Creator.RoadsPerFrame + 1;
		bool isUsable[10] = { true, true, true, true, true, true, true, true, true, true };
		Creator.NumCreated = 0;
		int last = numRoads < limit ? numRoads : limit;
		int i;
		int k = 0;
		for (i = Creator.NextRoad; i < last && done < count; i++, k++) {
			if (isUsable[k]) {
				unsigned short number = roads->Roads[0][i];
				isUsable[k] = false;
				const aiRoad *road = RAILNETWORK->GetRoad(number);
				int type = ChooseType(road, GetNumTypes());
				if (type != -1 && CreateVehicle(type, number, !isFirst)) {
					unsigned char hood = road->Hood;
					Creator.SetType(hood, ChooseType(road, GetNumTypes()));
					done++;
					isUsable[k] = true;
				}
				if (Creator.IsFull() && done < count)
					break;
			}
		}
		if (i > Creator.NextRoad)
			Creator.NextRoad = i;
		if (roads->IsPassDone()) {
			if (numRoads == Creator.NextRoad)
				Creator.NextPass();
			if (Creator.NumPasses >= 1) {
				Creator.NumPasses = 0;
				Creator.NextPass();
				roads->NextPass();
			}
		}
	} else {
		int made = 0;
		for (; done < 4; done++) {
			if (made >= count)
				return;
			const aiRoad *road = RAILNETWORK->GetRoad(roads->GetRoad());
			unsigned char hood = road->Hood;
			int type = ChooseType(road, GetNumTypes());
			if (type != -1) {
				int numRoads = roads->Roads[0].GetCount();
				int index = Random.irand(0, numRoads);
				for (int i = 0; i < numRoads; i++) {
					index++;
					if (index >= numRoads)
						index = 0;
					unsigned short number = roads->Roads[0][index];
					if (RAILNETWORK->GetRoad(number)->Hood == hood && CreateVehicle(type, number, !isFirst)) {
						made++;
						break;
					}
				}
			}
		}
	}
}

// 0x004E8440
void aiAmbientTraffic::UpdateAll(aiAmbientVehicle *vehicles, int count, int &nextLaneChange, int &first, int step, int &next, int maxFar, float seconds, float &farSeconds)
{
	if (Paused)
		return;
	if (count) {
		int numLaneChanges = (int)(count * Unknown90);
		if (!numLaneChanges)
			numLaneChanges = 1;
		if (Unknown00662C18 && (!NETMGR->IsActive() || NETMGR->GetMyIndex() == 0)) {
			ChangeSomeLanes(vehicles, count, nextLaneChange, numLaneChanges, Creator);
			MakeWayForPlayer();
		}
		nextLaneChange += numLaneChanges + 1;
		if (nextLaneChange >= count)
			nextLaneChange = 0;
		UpdateVehicles(vehicles, count, first, step, next, maxFar, seconds, farSeconds);
	}
}


// 0x004E8500
void aiAmbientTraffic::Update()
{
	if (CurrentRace.Unknown159 && NETMGR->GetMyIndex() < 0)
		return;
	Frame++;
	NumActive = 0;
	Unknown84 = 0;
	ClearCounts();
	float seconds = datTimeManager::GetSeconds();
	UpdateAll(Vehicles, NumVehicles, NextLaneChange, Unknown118, Step, NextFar, MaxFar, seconds, FarSeconds);
	RAILNETWORK->FeedRoads->NumTested = Unknown84;

	int maxActive;
	bool isRaining = CurrentRace.Weather == 2;
	int numViews = CurrentRace.NumViews;
	if (CurrentRace.Unknown159)
		maxActive = isRaining ? MaxActive[3] : MaxActive[2];
	else
		maxActive = isRaining ? MaxActive[numViews] : MaxActive[numViews - 1];
	if (NumActive < maxActive) {
		Unknown8F = false;
		bool isMoving = false;
		int numPlayers = CurrentRace.NumPlayers;
		for (int i = 0; i < numPlayers; i++) {
			if (PLAYERMGR->IsValid(i) && GetPlayer(i)->Car->Sim->GetSpeed() > 0.5f) {
				isMoving = true;
				break;
			}
		}
		if (!isMoving && (Counts[0] > Unknown00662C3C || NumActive > 20))
			Unknown8F = true;
		if (Unknown8D && !Unknown8F)
			CreateVehicles(NumToCreate, NumToCreate == InitialCreate);
	}
	NumToCreate = PerFrameCreate;
	FadeStep = (int)(datTimeManager::GetSeconds() * 750.0f);

	UpdateRaceVehicles(RacePool, RaceVehicles);
	int next = 0;
	float farSeconds = seconds;
	UpdateAll(RacePool.GetVehicles(), RacePool.GetCount(), RacePool.Next, RacePool.Unknown04, RacePool.Step, next, RacePool.GetCount(),
		seconds, farSeconds);
	if (!Paused && NumVehicles) {
		AMBIENTAUDIO->Update();
		if (NETMGR->GetMyIndex() >= 0)
			NETMGR->SendAmbientEvents(true);
	}
}

// 0x004E8BA0
aiAmbientTraffic::aiAmbientTraffic()
{
	aiAmbientVehicleManager::Acquire();
	Unknown114 = 0;
	NumVehicles = 0;
	Vehicles = 0;
	Types.Clear();
	Step = 1;
	Unknown118 = 0;
	HasRaceVehicles = false;
	Frame = 0;
	Spacing = 10.0f;
	NumToCreate = InitialCreate;
	MaxActive[0] = 1000;
	MaxActive[1] = 76;
	MaxActive[2] = 40;
	MaxActive[3] = 30;
	NumActive = 0;
	Unknown80 = 2;
	Unknown81 = 0;
#line 0x1cf
	MergeMgr = NEW aiMergeMgr;
	Unknown84 = 0;
	Unknown88 = 20;
	Unknown8D = true;
	Unknown8E = true;
	Unknown8F = false;
	Unknown90 = 0.1f;
	MaxFar = 15;
	PlayerDistances[0] = 50.0f * 50.0f;
	PlayerDistances[1] = 200.0f * 200.0f;
	PlayerDistances[2] = 300.0f * 300.0f;
	FUN_004e72e0();
}

// 0x004E8D60
aiAmbientTraffic::~aiAmbientTraffic()
{
	delete[] Vehicles;
	DestroyTypes();
	if (CurrentRace.AmbientDensity && CurrentRace.Unknown162) {
		aiAmbientVehicle::DestroyEffects();
		aiAmbientCollider::Destroy();
	}
	aiAmbientAudio::Destroy();
	aiAmbientVehicleManager::Free();
	HasRaceVehicles = false;
	delete MergeMgr;
	MergeMgr = 0;
}

// 0x004E8F20
void aiRaceVehiclePool::Init(int count, aiAmbientTable *table, atArray<aiAmbientVehicleType *> *types)
{
	Reset();
	Destroy();
	Types = 0;
	if (count > 0) {
#line 0x11c
		Vehicles = NEW atArray<aiAmbientVehicle>;
		Vehicles->Resize(count);
		Types = types;
	}
	Table = table;
	Step = count / 30 + 1;
}

// 0x004E8FB0
int aiRaceVehiclePool::Add(aiRaceVehicle *raceVehicle, const mcControlledAmbient *ambient)
{
	if (!Types)
		Quitf("Ambient Vehciles is not suported for no traffic option , poAmbientTypeArr cannot be NULL ");
	Vehicles->Append();
	int index = Vehicles->GetCount() - 1;
	int type = Table->Find(ambient->Model);
	if (type == -1) {
		type = 0;
		Warningf("%s Vehicle type not found ", ambient->Model);
	}
	(*Vehicles)[index].Init(GetType(type), aiAmbientVehicleType::LIST_RACE, index);
	(*Vehicles)[index].SetRaceVehicle(raceVehicle);
	raceVehicle->Init(&(*Vehicles)[index], ambient);
	return index;
}

// 0x004E9070
aiAmbientTraffic *aiAmbientTraffic::Create()
{
#line 0x188
	TRAFFIC = NEW aiAmbientTraffic;
	return TRAFFIC;
}

// 0x004E90C0
void aiAmbientTraffic::SetNumRaceVehicles(int count)
{
	RaceVehicles.Clear();
	RaceVehicles.Resize(count);
	RacePool.Init(count, &Table, &Types);
	HasRaceVehicles = true;
}

// 0x004E9120
void aiAmbientTraffic::AddRaceVehicles(mcRaceBase *race)
{
	int count = race->ControlledAmbients.GetCount();
	int first = RacePool.GetCount();
	LoadRaceTypes(race);
	for (int i = 0; i < count; i++) {
		RaceVehicles.Append();
		RacePool.Add(&RaceVehicles[RaceVehicles.GetCount() - 1], &race->ControlledAmbients[i]);
	}
	race->SetNumAmbients(first);
}
