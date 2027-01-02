// The file name is ours.
#include "mcped/pedinst.h"

#include <math.h>
#include "core/output.h"
#include "cranimation/animation.h"
#include "cranimation/frame.h"
#include "cranimation/ragdoll.h"
#include "cranimation/ragdollmgr.h"
#include "cranimation/ragdolltype.h"
#include "data/timemgr.h"
#include "mcped/ped.h"
#include "ph/impact.h"
#include "ph/level.h"
#include "vector/sumorder.h"


extern phCollider *BreakColliders[];                     // 0x006C9060, those that an instance breaks into, for the level

// 0x00542C90
mcPedStaticInst::~mcPedStaticInst()
{
	SetArchetype(0);
}

// 0x00542CD0
void mcPedStaticInst::InitArchetype()
{
	SetArchetype(Ped->Model.GetType()->Data->Archetype);
}

// 0x00542CF0
void mcPedStaticInst::Remove()
{
	if (LevelIndex != NoLevelIndex)
		PHLEVEL->DeleteObject(LevelIndex);
}

// 0x00542D10
void mcPedStaticInst::UpdatePosition()
{
	Matrix.d.Set(Ped->Model.GetPosition());
	if (LevelIndex != NoLevelIndex)
		PHLEVEL->UpdateObject(LevelIndex);
}

// 0x00542D50
void mcPedStaticInst::Restore(phLevel *level)
{
	SetArchetype(Ped->Model.GetType()->Data->Archetype);
	Matrix.FUN_00607280(0.99f);
	level->PutBack(LevelIndex, StartLevelIndex);
}

// 0x00542DA0
void mcPedStaticInst::PutBack(phLevel *level)
{
	Restore(level);
}

// 0x00542DB0
bool mcPedStaticInst::ActivateRagdoll()
{
	if (!Ragdoll) {
		crRagdollType *type = Ped->Model.GetType()->Data->Ragdoll;
		if (type) {
			Ragdoll = RAGDOLLMGR->GetFree(type);
			if (Ragdoll) {
				const mcPed *ped = Ped;
				Matrix34 matrix;
				matrix.Set3x3(ped->Model.Matrix);
				matrix.d.Set(type->RootMatrix.d);
				TransformInOrder<231, 132, 132>(matrix.d, matrix.d, ped->Model.Skeleton.Globals[type->RootBone]);
				SetMatrix(matrix);
				Ragdoll->InertialCS->Unknown1EC = false;
				Ragdoll->Activate(&Ped->Model.Skeleton, this, false);
				Ragdoll->Archetype->SetIncludeFlags(2, true);
				return true;
			}
			Warningf("mcPedStaticInst::ActivateRagdoll() -- out of ragdolls");
		} else {
			Warningf("mcPedStaticInst::ActivateRagdoll() -- no ragdoll type");
		}
	}
	return false;
}

// 0x00542EB0
bool mcPedStaticInst::Virtual18(phImpact *impact, phInst *other)
{
	if (Ped->Brain.State == mcPedBrain::STATE_LYING) {
		Ped->Animator.Play(mcPedModelData::ANIM_HIT_GROUND, false, 0, true);
		impact->NumContacts = 0;
		return true;
	}
	if (Ped->Brain.State != mcPedBrain::STATE_RAGDOLL) {
		if (RagdollActive) {
			if (Ragdoll) {
				Vector3 velocity;
				velocity.Scale(Ped->Mover.Direction, Ped->Mover.Speed);
				Ragdoll->InertialCS->SetVelocity(velocity);
			}
			Ped->Brain.NextState = mcPedBrain::STATE_RAGDOLL;
		}
		Up.Set(YAXIS);
		return true;
	}
	if (PHLEVEL->States[other->LevelIndex] == phLevel::STATE_FIXED) {
		// The average of the normals, or the first one if they point against each other.
		const Vector3 &first = impact->Contacts[0].Normal;
		Vector3 normal = first;
		int i;
		for (i = 1; i < impact->NumContacts; i++)
			normal.Add(impact->Contacts[i].Normal);
		if (i > 1) {
			float mag = normal.Mag();
			if (mag > 0.001f)
				normal.Scale(1.0f / mag);
			else
				normal = first;
		}
		Up.Negate(normal);
		if (Up.y > 0.9f)
			Ped->Brain.HitGround();
	}
	return true;
}

// 0x00543060
mcPedStaticInst::mcPedStaticInst()
{
	Ped = 0;
	RagdollActive = false;
	Ragdoll = 0;
	Up.Set(0.0f, 1.0f, 0.0f);
}

// 0x005430B0
void mcPedStaticInst::Activate()
{
	Up.Set(0.0f, 1.0f, 0.0f);
	Matrix.Identity();
	UpdatePosition();
	if (Archetype)
		PHLEVEL->AddStaticObject(this, false);
	else
		Errorf("mcPedStaticInst:Activate - missing archetype");
}

// 0x00543120
void mcPedStaticInst::FreeRagdoll()
{
	if (RagdollActive) {
		if (Ragdoll) {
			Ragdoll->Deactivate(&Ped->Model.Skeleton, false);
			Ragdoll->SetInst(0);
			Ragdoll = 0;
		}
		Restore(PHLEVEL);
		RagdollActive = false;
	}
}

// 0x00543170
void mcPedStaticInst::UpdateRagdoll()
{
	if (!Ragdoll)
		return;
	if (Ragdoll->Collider.Sleep->IsReady()) {
		FreeRagdoll();
		Ped->Brain.NextState = mcPedBrain::STATE_LYING;
		Ped->Brain.StartLying();
		return;
	}

	// It does not turn as easily as it should.
	phArchetypePhys *archetype = (phArchetypePhys *)Ragdoll->Archetype;
	archetype->CalcAngInertia();
	Vector3 angInertia;
	angInertia.Set(archetype->GetAngInertia());
	angInertia.Scale(10.0f);
	archetype->SetAngInertia(angInertia);
	phInertialCS *inertialCS = Ragdoll->InertialCS;
	inertialCS->Init(archetype->GetMass(), archetype->GetInvMass(), archetype->GetAngInertia(), archetype->GetInvAngInertia());

	// It turns slowly until it lies flat on the ground.
	Matrix34 matrix(Ragdoll->Collider.InertialCS->GetMatrix());
	matrix.b.Approach(Up, 1.0f, datTimeManager::GetSeconds());
	matrix.b.Normalize();
	matrix.a.Cross(matrix.b, matrix.c);
	matrix.a.Normalize();
	matrix.c.Cross(matrix.a, matrix.b);
	matrix.c.Normalize();
	Ragdoll->Collider.InertialCS->SetMatrix(matrix);
	Ped->Model.SetMatrix(Matrix);

	mcPedModel &model = Ped->Model;
	crSkeleton &skeleton = model.Skeleton;
	const crAnimation *animation = model.GetType()->Data->GetAnimation(model.GetAnimation());
	int frame = model.GetFrame();
	animation->Frames[frame].Pose(skeleton, false);
	skeleton.Update();
	Ragdoll->Update(skeleton);
}

// 0x00543390
bool mcPedStaticInst::Break(phImpact *impact, phLevel *level, phBreakResult &result)
{
	if (!RagdollActive) {
		if (Ped->Brain.State == mcPedBrain::STATE_LYING) {
			result.Type = phBreakResult::ANIMATED;
			return false;
		}
		if (ActivateRagdoll()) {
			result.Type = phBreakResult::COLLIDER;
			BreakColliders[0] = &Ragdoll->Collider;
			result.Count = 1;
			RagdollActive = true;
			Ped->Brain.NextState = mcPedBrain::STATE_RAGDOLL;
			return true;
		}
		result.Type = phBreakResult::ANIMATED;
		if (impact)
			impact->NumContacts = 0;
	}
	return false;
}
