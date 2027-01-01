#include "mcbanger/levelsimple.h"
#include "core/new.h"
#include "core/output.h"
#include "mcai/manager.h"
#include "mcbanger/banger.h"
#include "mcbanger/bangermgr.h"
#include "mcgame/car.h"
#include "mcgame/cardamage.h"
#include "mcgame/carmodel.h"
#include "mcgame/gamestate.h"
#include "mcgame/netmgr.h"
#include "mcgame/playermgr.h"
#include "mcgame/racemgr.h"
#include "mchud/hud.h"
#include "mchud/splash.h"
#include "ph/boundotgrid.h"
#include "ph/impact.h"
#include "ph/surface.h"
#include "text/stringdata.h"
#include "text/stringtable.h"
#include "vector/mathutil.h"
#include "ph/levelSimple.h"
#include "ph/collisionprim.h"
#include "ph/phmath.h"
#include <string.h>


// 0x006973B0
lvlMaterial *SavedMaterials[500];
// 0x00697B80
int NumSavedMaterials;
swPtxPool *BANGERPTX;                                    // 0x00697B84

// 0x004791A0
mcLevelSimple::mcLevelSimple()
{
}

// 0x004791E0
mcLevelSimple::~mcLevelSimple()
{
}

// 0x004791F0
void mcLevelSimple::MakeWet(lvlMaterial *material)
{
	if (material->SndFx == 0) {
		if (material->GetFriction() > 0.7f) {
			material->SetFriction(0.7f);
			material->Drag = 0.005f;
		}
		if (material->PtxIndex[0] != 6) {
			material->PtxIndex[0] = -1;
			material->PtxIndex[1] = -1;
		}
	}
}

// 0x00479280
void mcLevelSimple::FUN_00479280()
{
	MakeWet(lvlMaterialMgr::Default);
	for (int room = EVERYWHERE_ROOM; room < NumRooms; room++) {
		for (phLevelInst *inst = Rooms[room].GetFirstFixed(Fixed); inst; inst = inst->GetNext(Fixed)) {
			if (inst->Inst && inst->Inst->Archetype && inst->Inst->Archetype->Bound) {
				phBound *bound = inst->Inst->Archetype->Bound;
				if (bound->GetType() == phBoundOTGrid::GRID) {
					phBoundOTGrid *grid = (phBoundOTGrid *)bound;
					for (int x = grid->MinX; x <= grid->MaxX; x++) {
						for (int z = grid->MinZ; z <= grid->MaxZ; z++) {
							phBound *cell = grid->GetBound(x, z);
							int count = cell->GetNumMaterials();
							for (int i = 0; i < count; i++)
								MakeWet((lvlMaterial *)cell->GetMaterialByIndex(i));
						}
					}
				} else if (!(inst->Inst->Archetype->TypeFlags & 0x1000)) {
					for (int i = 0; i < bound->GetNumMaterials(); i++)
						MakeWet((lvlMaterial *)bound->GetMaterialByIndex(i));
				}
			}
		}
	}
}

// 0x00479420
void mcLevelSimple::FUN_00479420()
{
	int saved = 0;
#line 112
	SavedMaterials[saved] = NEW lvlMaterial;
	SavedMaterials[saved]->Copy(*lvlMaterialMgr::Default);
	saved++;
	for (int room = EVERYWHERE_ROOM; room < NumRooms; room++) {
		for (phLevelInst *inst = Rooms[room].GetFirstFixed(Fixed); inst; inst = inst->GetNext(Fixed)) {
			if (inst->Inst && inst->Inst->Archetype && inst->Inst->Archetype->Bound) {
				phBound *bound = inst->Inst->Archetype->Bound;
				if (bound->GetType() == phBoundOTGrid::GRID) {
					phBoundOTGrid *grid = (phBoundOTGrid *)bound;
					for (int x = grid->MinX; x <= grid->MaxX; x++) {
						for (int z = grid->MinZ; z <= grid->MaxZ; z++) {
							phBound *cell = grid->GetBound(x, z);
							int count = cell->GetNumMaterials();
							for (int i = 0; i < count; i++) {
#line 140
								SavedMaterials[saved] = NEW lvlMaterial;
								SavedMaterials[saved]->Copy(*cell->GetMaterialByIndex(i));
								saved++;
							}
						}
					}
				} else if (!(inst->Inst->Archetype->TypeFlags & 0x1000)) {
					for (int i = 0; i < bound->GetNumMaterials(); i++) {
#line 156
						SavedMaterials[saved] = NEW lvlMaterial;
						SavedMaterials[saved]->Copy(*bound->GetMaterialByIndex(i));
						saved++;
					}
				}
			}
		}
	}
	NumSavedMaterials = saved;
}

// 0x00479680
void mcLevelSimple::FUN_00479680()
{
	int saved = 0;
	lvlMaterialMgr::Default->Copy(*SavedMaterials[saved]);
	delete SavedMaterials[saved++];
	for (int room = EVERYWHERE_ROOM; room < NumRooms; room++) {
		for (phLevelInst *inst = Rooms[room].GetFirstFixed(Fixed); inst; inst = inst->GetNext(Fixed)) {
			if (inst->Inst && inst->Inst->Archetype && inst->Inst->Archetype->Bound) {
				phBound *bound = inst->Inst->Archetype->Bound;
				if (bound->GetType() == phBoundOTGrid::GRID) {
					phBoundOTGrid *grid = (phBoundOTGrid *)bound;
					for (int x = grid->MinX; x <= grid->MaxX; x++) {
						for (int z = grid->MinZ; z <= grid->MaxZ; z++) {
							phBound *cell = grid->GetBound(x, z);
							int count = cell->GetNumMaterials();
							for (int i = 0; i < count; i++) {
								cell->GetMaterialByIndex(i)->Copy(*SavedMaterials[saved]);
								delete SavedMaterials[saved++];
							}
						}
					}
				} else if (!(inst->Inst->Archetype->TypeFlags & 0x1000)) {
					for (int i = 0; i < bound->GetNumMaterials(); i++) {
						bound->GetMaterialByIndex(i)->Copy(*SavedMaterials[saved]);
						delete SavedMaterials[saved++];
					}
				}
			}
		}
	}
}

// 0x0066280C
float ImpulseScale = 1.0f;

// 0x00479870
bool mcSimulator::Virtual08()
{
	mcBangerManager::Get()->FUN_00478270();
	return phSimulator::Virtual08();
}

// 0x00479890
void mcSimulator::Virtual14(phImpact *impact)
{
	impact->SetMaterials();
	if (!impact->HasImpulses) {
		for (int i = 0; i < impact->NumContacts; i++)
			impact->Contacts[i].IsForce = false;

		bool push = true;
		if ((impact->ColliderA && impact->ColliderA->Inst->Flags & 4) || (impact->ColliderB && impact->ColliderB->Inst->Flags & 4)) {
			if (impact->ColliderA && impact->ColliderB) {
				// Two cars that are not both upright push each other less up and more to the side.
				float slope = 1.0f - fabsf(impact->MatrixB->b.y * impact->MatrixA->b.y);
				if (slope < 1.0f) {
					for (int i = impact->NumContacts - 1; i >= 0; i--) {
						Vector3 &normal = impact->Contacts[i].Normal;
						float flat2 = 1.0f - normal.y * normal.y;
						if (flat2 > 0.0f) {
							float y = normal.y * slope;
							normal.y = y;
							float scale = sqrtf((1.0f - y * y) / flat2);
							normal.x *= scale;
							normal.z *= scale;
						}
					}
				}
			} else {
				push = false;
			}
		}
		Virtual18(impact);
		FUN_00586300(impact, push);
	}
	if (impact->NumContacts > 0) {
		Virtual04(impact);
		impact->ApplyImpulses();
	}
}

// 0x004799D0
bool mcSimulator::IsDeepWater(phImpact *impact)
{
	phMaterial *material = impact->GetMaterialA(0);
	if (material && material->Type == lvlMaterial::TYPE && ((lvlMaterial *)material)->GetDepth() >= 1.0f)
		return true;
	return false;
}

// 0x00479A00
void mcSimulator::LimitCarVelocities()
{
	for (int i = 0; i < PHLEVEL->NumActive; i++) {
		for (int index = PHLEVEL->GetFirstActive(); index != phInst::NoLevelIndex; index = PHLEVEL->GetNextActive()) {
			phCollider *collider = PHLEVEL->GetActiveCollider(index);
			phInertialCS *ics = collider->InertialCS;
			if (collider->Inst->GetType() == 7) {
				float x = ics->Velocity.x;
				float z = ics->Velocity.z;
				float h = sqrtf(x * x + z * z);
				float cap = (h - 20.0f) * 0.75f + 20.0f;
				if (20.0f > cap)
					cap = 20.0f;
				if (ics->Velocity.y > cap) {
					Displayf("cap car velocity: h %f, v %f, cap %f", h, ics->Velocity.y, cap);
					ics->Velocity.Scale(cap / ics->Velocity.y);
				}
			}
		}
	}
}


void GetEllipsoidPoint(Vector3 &point, const Vector3 &radii, const Vector3 &direction);

void GetEllipsoidPoint(Vector3 &point, const Vector3 &radii, const Vector3 &direction);	// further down in the source

// 0x00479C40
void mcSimulator::FUN_00479c40()
{
	phCollider *colliders[mcRacerList::MaxRacers];
	bool isBike[mcRacerList::MaxRacers];
	int count = 0;
	for (int i = 0; i < PLAYERMGR->GetNumPlayers(); i++) {
		if (PLAYERMGR->IsValid(i)) {
			mcCar *car = PLAYERMGR->GetPlayer(i)->GetCar();
			if (car->GetModel() && !car->GetModel()->UnknownA161) {
				colliders[count] = car->GetSim()->Collider;
				isBike[count] = car->GetSim()->IsBike();
				count++;
			}
		}
	}
	for (int i = 0; i < OPPONENTMGR->GetNumOpponents(); i++) {
		mcCar *car = OPPONENTMGR->GetOpponent(i)->GetCar();
		if (car->GetModel() && !car->GetModel()->UnknownA161) {
			colliders[count] = car->GetSim()->Collider;
			isBike[count] = car->GetSim()->IsBike();
			count++;
		}
	}

	// Each car is an ellipsoid.
	for (int i = 0; i < count; i++) {
		phInertialCS *a = colliders[i]->InertialCS;
		Vector3 radiiA;
		if (isBike[i])
			radiiA.Set(0.3f, 0.5f, 0.9f);
		else
			radiiA.Set(0.85f, 0.6f, 1.65f);
		for (int j = i + 1; j < count; j++) {
			phInertialCS *b = colliders[j]->InertialCS;
			Vector3 radiiB;
			if (isBike[j])
				radiiB.Set(0.3f, 0.5f, 0.9f);
			else
				radiiB.Set(0.85f, 0.6f, 1.65f);

			Vector3 direction;
			direction.Subtract(b->GetMatrix().d, a->GetMatrix().d);
			float distance = direction.Mag();
			direction.InvScale(distance);
			if (distance < 3.2f) {
				Vector3 directionA;
				directionA.Dot3x3Transpose(direction, a->GetMatrix());
				directionA.Abs(directionA);
				Vector3 directionB;
				directionB.Dot3x3Transpose(direction, b->GetMatrix());
				directionB.Abs(directionB);
				Vector3 pointA;
				Vector3 pointB;
				GetEllipsoidPoint(pointA, radiiA, directionA);
				GetEllipsoidPoint(pointB, radiiB, directionB);
				float minDistance = pointB.Mag() + pointA.Mag();
				if (distance < minDistance) {
					Vector3 push;
					push.Subtract(b->GetMatrix().d, a->GetMatrix().d);
					push.Normalize();
					float half = (minDistance - distance) * 0.5f;
					push.Scale(half);
					b->Push(push, Vector3(0.0f, 0.0f, 0.0f), -1);
					push.Negate();
					a->Push(push, Vector3(0.0f, 0.0f, 0.0f), -1);
				}
			}
		}
	}
}

// 0x0047A0F0
void mcSimulator::Virtual10()
{
	phSimulator::Virtual10();
	LimitCarVelocities();
	FUN_00479c40();
}

// 0x00479B40
void GetEllipsoidPoint(Vector3 &point, const Vector3 &radii, const Vector3 &direction)
{
	if (fabsf(direction.x) > 1e-6f) {
		float invX = 1.0f / direction.x;
		float y = direction.y * invX;
		float z = direction.z * invX;
		float a = 1.0f / radii.x;
		float b = y / radii.y;
		float c = z / radii.z;
		point.x = sqrtf(1.0f / (a * a + b * b + c * c));
		point.y = y * point.x;
		point.z = z * point.x;
	} else if (fabsf(direction.y) > 1e-6f) {
		float z = direction.z / direction.y;
		point.x = 0.0f;
		float a = 1.0f / radii.y;
		float b = z / radii.z;
		float y = sqrtf(1.0f / (a * a + b * b));
		point.y = y;
		point.z = z * y;
	} else {
		point.x = 0.0f;
		point.y = 0.0f;
		point.z = radii.z;
	}
}

// 0x0047A110
void mcSimulator::Virtual04(phImpact *impact)
{
	if (IsDeepWater(impact)) {
		if (impact->ColliderB) {
			mcCar *car = (mcCar *)impact->ColliderB->Inst;
			if (car->Flags & 4) {
				vehSplash *splash = car->GetSim()->Fluid;
				if (splash && !splash->IsActive()) {
					if (!car->IsOpponent) {
						mcRaceBase *race = RACEMGR->Race;
						if (CurrentRace.NumViews < 2 && !IsDropRace(race->Type) && !NETMGR->IsActive() && !race->Players[car->Player].Finished) {
							hudSplashMgr *message = GetPlayer(car->Player)->GetHud()->GetSplash();
							message->SetText(hudSplashMgr::LOSE, STRINGTABLE.Get("hud_you_lose")->GetText());
							message->Start(hudSplashMgr::LOSE);
						}
					}
					Vector3 position;
					impact->FUN_0059ff70(position);
					splash->WaterLevel = position.y;
					splash->Activate();
					if (splash->IsActive()) {
						car->GetSim()->ProbeFlags &= ~1;
						Vector3 impulse(0.0f, 1e8f, 0.0f);
						mcCarDamage *damage = car->GetDamage();
						damage->DamageScale = 1.0f;
						damage->Unknown4C = 1.0f;
						car->GetDamage()->AddDamage(1e7f);
						car->GetDamage()->Hit(position, impulse, impact->ColliderB, true, true);
						if (car->GetFeedback() && !GAMESTATE->PausedLocally)
							car->GetFeedback()->Play(3);
					}
				}
			}
		}
		impact->NumContacts = 0;
		return;
	}

	phInst *inst = 0;
	if (impact->ColliderA) {
		if (impact->ColliderB) {
			if (ImpulseScale != 1.0f && impact->ColliderA->Inst->Flags & 4 && impact->ColliderB->Inst->Flags & 4) {
				for (int i = impact->NumContacts - 1; i >= 0; i--)
					impact->Contacts[i].Impulse.Scale(ImpulseScale);
			}
		} else
			inst = impact->ColliderA->Inst;
	} else if (impact->ColliderB)
		inst = impact->ColliderB->Inst;
		if (inst && inst->Archetype->TypeFlags & 0x200 && inst->Flags & 0x18) {
			mcBanger *banger = inst->Flags & 8 ? (mcBanger *)inst : ((mcBangerPart *)inst)->Parent;
			if (banger)
				banger->PlayImpactSound(impact, inst);
		}
	phSimulator::Virtual04(impact);
}

