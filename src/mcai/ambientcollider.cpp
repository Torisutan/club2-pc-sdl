// The file name is in the exe, the names are ours.
#include "mcai/ambientvehicle.h"

#include "core/new.h"
#include "core/output.h"
#include "data/timemgr.h"
#include "mcgame/netmgr.h"
#include "ph/bound.h"
#include "ph/intersection.h"
#include "ph/level.h"
#include "vector/sumorder.h"


unsigned char Unknown00662C48 = 3;                       // the positions are sent once in this many frames

// The segments that the wheels of a vehicle test the ground with.
static phSegment Segments[aiAmbientCollider::MaxWheels];
static Vector3 WheelStarts[aiAmbientCollider::MaxWheels];	// the top of the suspension of each wheel
static phIntersection Hits[aiAmbientCollider::MaxWheels];
static phSegment *SegmentPointers[aiAmbientCollider::MaxWheels];
static phIntersection *HitPointers[aiAmbientCollider::MaxWheels];

aiAmbientCollider *aiAmbientCollider::FirstFree;
aiAmbientCollider *aiAmbientCollider::Colliders;

inline bool aiAmbientCollider::IsTrailerWheel(int index) const
{
	return Vehicle->Trailer && index >= Vehicle->Type->GetNumTractorWheels();
}

// 0x004E98E0
void aiAmbientCollider::ClearFree()
{
	FirstFree = 0;
}

// 0x004E98F0
void aiAmbientCollider::Destroy()
{
	if (Colliders) {
		for (int i = 0; i < NumColliders; i++) {
			if (Colliders[i].LevelIndex != phInst::NoLevelIndex)
				PHLEVEL->DeleteObject(Colliders[i].LevelIndex);
		}
		delete[] Colliders;
		Colliders = 0;
	}
}

// 0x004E9970
int aiAmbientCollider::GetNumUnusedWheels() const
{
	int count = !Vehicle->Trailer ? Vehicle->Type->NumWheels : Vehicle->Type->GetNumTractorWheels();
	int unused = 0;
	for (int i = 0; i < count; i++) {
		if (Wheels[i].IsUnused)
			unused++;
	}
	return unused;
}


// 0x004E99C0
void aiAmbientCollider::MoveByPush()
{
	aiAmbientVehicle *vehicle = Vehicle;
	bool hasTrailer = vehicle->Trailer != 0;
	const aiAmbientVehicleType *type = vehicle->Type;
	int numWheels = type->NumWheels;
	int numHits = 0;
	int i;
	if (vehicle->Matrix.b.y > 0.0f || hasTrailer) {
		const Matrix34 *trailerMatrix = 0;
		if (hasTrailer)
			trailerMatrix = &vehicle->Trailer->Inst.Matrix;
		for (i = 0; i < numWheels; i++) {
			if (Wheels[i].IsUnused)
				continue;
			Vector3 position(type->WheelPositions[i].x, 0.0f, type->WheelPositions[i].z);
			phSegment &segment = Segments[numHits];
			if (IsTrailerWheel(i)) {
				if (i >= type->NumWheels - 2)
					position.z = 0.0f;
				TransformInOrder<132, 132, 132>(WheelStarts[numHits], position, *trailerMatrix);
				segment.StartPos = trailerMatrix->b;
			} else {
				TransformInOrder<132, 132, 132>(WheelStarts[numHits], position, vehicle->Matrix);
				segment.StartPos = vehicle->Matrix.b;
			}
			segment.EndPos = segment.StartPos;
			segment.StartPos.Scale(0.5f);
			segment.StartPos.Add(WheelStarts[numHits]);
			segment.EndPos.Scale(-(type->SuspensionTravel + 0.05f));
			segment.EndPos.Add(WheelStarts[numHits]);
			numHits++;
		}
		Matrix34 box = vehicle->Matrix;
		Vector3 center = type->BoundCenter;
		box.Transform(center);
		box.d = type->BoundHalfSize;
		PHLEVEL->TestSegments(numHits, SegmentPointers, &center, type->BoundRadius, &box, HitPointers, Vehicle, 0x11);
		int hit = 0;
		for (i = 0; i < numWheels; i++) {
			if (!Wheels[i].IsUnused) {
				Wheels[i].Update(Hits[hit], WheelStarts[hit], i < 2, IsTrailerWheel(i));
				hit++;
			}
		}
	}
	int hit = 0;
	for (i = 0; i < numWheels; i++) {
		if (!Wheels[i].IsUnused) {
			Vector3 position = Hits[hit].Position;
			position.y += 0.1f;
			Tracks[i].Update(position, Hits[hit].Normal, Wheels[i].IsSkidding ? lvlTrackTire : lvlTrackNone);
			hit++;
		}
	}
	FramesToSend = (FramesToSend + 1) % Unknown00662C48;
	if (FramesToSend == 0 && NETMGR->GetMyIndex() == 0)
		NETMGR->SendAmbientPosition(Vehicle->GetIndex(), OwnInertialCS.GetMatrix().d);
	Time += datTimeManager::GetSeconds();
}

// 0x004EA700
void aiAmbientCollider::AddToFree()
{
	Next = FirstFree;
	if (FirstFree)
		Next->Previous = this;
	FirstFree = this;
	Previous = 0;
}

// 0x004EA730
void aiAmbientCollider::RemoveFromFree()
{
	if (Previous)
		Previous->Next = Next;
	else
		FirstFree = Next;
	if (Next)
		Next->Previous = Previous;
	Next = 0;
	Previous = 0;
}

// 0x004EA780
aiAmbientCollider *aiAmbientCollider::GetFree()
{
	if (!FirstFree) {
		Displayf("*** Out of ambient colliders!");
		return 0;
	}
	return FirstFree;
}

// 0x004EA7A0
aiAmbientCollider::aiAmbientCollider()
{
	Vehicle = 0;
	Previous = 0;
	Next = 0;
	for (int i = 0; i < MaxWheels; i++)
		Tracks[i].Init(M34_IDENTITY, 0.3f, 32);
	AddToFree();
}

// 0x004EA840
aiAmbientCollider::~aiAmbientCollider()
{
	if (Vehicle)
		RemoveFromFree();
}

// 0x004EA890
void aiAmbientCollider::Create()
{
	Colliders = NEW aiAmbientCollider[NumColliders];
	int i;
	for (i = 0; i < NumColliders; i++)
		PHLEVEL->AddActiveObject(&Colliders[i], true);
	for (i = 0; i < MaxWheels; i++) {
		SegmentPointers[i] = &Segments[i];
		Segments[i].Flag = 0;
		HitPointers[i] = &Hits[i];
	}
}

// 0x004EA9D0
void aiAmbientCollider::ResetAll()
{
	aiAmbientCollider *collider = Colliders;
	for (int i = 0; i < NumColliders; i++, collider++) {
		collider->RemoveFromFree();
		collider->AddToFree();
	}
}

// 0x004EAA00
void aiAmbientCollider::Attach(aiAmbientVehicle *vehicle)
{
	Vehicle = vehicle;
	Vehicle->SetBrakeLight(false);
	phArchetype *archetype = Vehicle->Archetype;
	OwnInertialCS.Reset();
	OwnInertialCS.Init(archetype->GetMass(), archetype->GetInvMass(), archetype->GetAngInertia(), archetype->GetInvAngInertia());
	OwnInertialCS.SetVelocity(Vehicle->GetVelocity());
	OwnSleep.Init(&OwnInertialCS);
	Time = 0.0f;
	for (int i = 0; i < Vehicle->Type->NumWheels; i++) {
		Wheels[i].Init(&OwnInertialCS, Vehicle);
		Tracks[i].Reset();
	}
	Init(Vehicle, &OwnInertialCS, &OwnSleep);
	LastMatrix = Vehicle->GetMatrix();
	PHLEVEL->NotifyInstChange(LevelIndex);
	PHLEVEL->EnableObject(LevelIndex, 0);
	RemoveFromFree();
}

// 0x004EAB80
void aiAmbientCollider::Detach()
{
	PHLEVEL->DisableObject(LevelIndex);
	Vehicle = 0;
	SetInst(0);
	AddToFree();
}

// 0x004EABB0
void aiAmbientCollider::AttachTractor(aiAmbientVehicle *vehicle)
{
	Vehicle = vehicle;
	Vehicle->SetBrakeLight(false);
	phArchetype *whole = Vehicle->Archetype;
	Vehicle->Trailer->SetWholeArchetype(whole);
	OwnInertialCS.Reset();

	phBoundComposite *bound = (phBoundComposite *)whole->GetBound();
	phArchetypePhys *archetype = &Vehicle->Trailer->TractorArchetype;
	archetype->SetBound(bound->GetBound(0));
	bound->SetBound(0, 0);
	Vector3 centroid = archetype->GetBound()->Offset;
	centroid.y = Vehicle->Type->CenterHeight;
	archetype->GetBound()->SetCentroid(centroid);
	archetype->SetGravityScale(whole->GetGravityScale());
	float share = 1.0f - Vehicle->Trailer->MassShare;
	archetype->SetMass(whole->GetMass() * share);
	archetype->CalcAngInertia();

	OwnInertialCS.Init(archetype->GetMass(), archetype->GetInvMass(), archetype->GetAngInertia(), archetype->GetInvAngInertia());
	OwnInertialCS.SetVelocity(Vehicle->GetDrivingVelocity());
	OwnSleep.Init(&OwnInertialCS);
	Time = 0.0f;
	for (int i = 0; i < Vehicle->Type->NumWheels; i++) {
		if (i < Vehicle->Type->GetNumTractorWheels())
			Wheels[i].Init(&OwnInertialCS, Vehicle);
		else
			Wheels[i].IsUnused = true;
		Tracks[i].Reset();
	}
	Vehicle->SetArchetype(archetype);
	Init(Vehicle, &OwnInertialCS, &OwnSleep);
	LastMatrix = Vehicle->GetMatrix();
	PHLEVEL->NotifyInstChange(LevelIndex);
	PHLEVEL->EnableObject(LevelIndex, 0);
	RemoveFromFree();
}

// 0x004EAE40
void aiAmbientCollider::DetachTractor()
{
	phArchetype *whole = Vehicle->Trailer->WholeArchetype;
	((phBoundComposite *)whole->GetBound())->SetBound(0, Vehicle->Archetype->GetBound());
	Vehicle->SetArchetype(whole);
	Vehicle->Trailer->SetWholeArchetype(0);
	Detach();
}

// 0x004EAE90
void aiAmbientCollider::AttachTrailer(aiAmbientVehicle *vehicle)
{
	Vehicle = vehicle;
	phArchetype *whole = Vehicle->Trailer->WholeArchetype;
	phArchetypePhys *archetype = &Vehicle->Trailer->Archetype;
	phBoundComposite *bound = (phBoundComposite *)whole->GetBound();
	archetype->SetBound(bound);
	int i;
	for (i = 0; i < bound->MaxBounds; i++)
		bound->FirstMatrices[i] = M34_IDENTITY;
	bound->SetOffset(bound->GetBound(1)->Offset);
	Vector3 centroid = bound->Offset;
	centroid.y = Vehicle->Type->CenterHeight;
	archetype->GetBound()->SetCentroid(centroid);
	archetype->SetGravityScale(whole->GetGravityScale());
	float share = Vehicle->Trailer->MassShare;
	archetype->SetMass(whole->GetMass() * share);
	archetype->CalcAngInertia();

	phInst *inst = &Vehicle->Trailer->Inst;
	inst->Flags = Vehicle->Flags;
	inst->SetArchetype(archetype);
	OwnInertialCS.Reset();
	OwnInertialCS.Init(archetype->GetMass(), archetype->GetInvMass(), archetype->GetAngInertia(), archetype->GetInvAngInertia());
	OwnInertialCS.SetVelocity(Vehicle->GetDrivingVelocity());
	OwnSleep.Init(&OwnInertialCS);
	Time = 0.0f;
	for (i = 0; i < Vehicle->Type->NumWheels; i++) {
		if (i >= Vehicle->Type->GetNumTractorWheels())
			Wheels[i].Init(&OwnInertialCS, Vehicle);
		else
			Wheels[i].IsUnused = true;
		Tracks[i].Reset();
	}
	Init(inst, &OwnInertialCS, &OwnSleep);
	LastMatrix = inst->GetMatrix();
	PHLEVEL->NotifyInstChange(LevelIndex);
	PHLEVEL->EnableObject(LevelIndex, 0);
	RemoveFromFree();
}

// 0x004EB190
void aiAmbientCollider::DetachTrailer()
{
	PHLEVEL->DisableObject(LevelIndex);
	phBoundComposite *bound = (phBoundComposite *)Vehicle->Archetype->GetBound();
	bound->SetBound(0, Vehicle->Trailer->TractorArchetype.GetBound());
	bound->CalculateOffset();
	Vector3 centroid = bound->Centroid;
	centroid.x = 0.0f;
	centroid.z = 0.0f;
	bound->SetCentroid(centroid);
	Vehicle->BendBound();
	Vehicle = 0;
	SetInst(0);
	AddToFree();
}
