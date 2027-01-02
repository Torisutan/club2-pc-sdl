// The file name is ours. For the names see the header.
#include "mcped/ped.h"

#include <math.h>
#include "cranimation/animation.h"
#include "data/random.h"
#include "mcgame/racepeds.h"
#include "ph/level.h"


Vector3 mcPed::Velocity;                                 // 0x006C38D8

// 0x00541350
mcPed::mcPed()
{
	Mover.Ped = this;
	Active = 0;
	Random = 0;
	Controlled = 0;
	Model.Ped = this;
	Inst.Ped = this;
}

// 0x00541420
mcPed::~mcPed()
{
}

// 0x00541460
void mcPed::Reset()
{
	Model.Reset();
	Brain.Reset();
	Animator.Reset();
}

// 0x00541480
void mcPed::Update()
{
	Animator.Update(Model.GetType());
	Brain.Update();
	Model.Update();
}

// 0x005414B0
bool mcPed::Activate(mcPedModelType *type, unsigned short rail, float part)
{
	Reset();
	Active = Mover.Start(rail, part);
	if (!Active)
		return false;
	Animator.Reset();
	Brain.Init(this);
	Brain.NextState = 2;
	Model.SetType(type);
	Model.SetVisible(true);
	Inst.InitArchetype();
	Inst.Activate();
	Random = (short)irand();
	return true;
}

// 0x00541560
bool mcPed::ActivateControlled()
{
	Reset();
	Animator.Reset();
	Brain.Init(this);
	Model.SetVisible(true);
	Model.Skeleton.Init(*Model.GetType()->Data->Skeleton, &Model.Matrix);
	Active = Mover.StartControlled(Controlled);
	Inst.InitArchetype();
	Inst.Activate();
	return true;
}

// 0x005415E0
void mcPed::Deactivate()
{
	RAILNETWORK->Obstacles->Remove(this);
	Inst.FreeRagdoll();
	Inst.Remove();
	Mover.Remove();
	Model.SetVisible(false);
	Model.SetType(0);
	Active = 0;
}


// 0x00541640
void mcPed::InitControlled(mcPedModelType *type, int variant, mcControlledPed *controlled)
{
	Model.SetType(type);
	Mover.SetControlled(controlled);
	if (variant != mcControlledPed::RandomVariant)
		Model.SetVariant(variant);
	Controlled = controlled;
	Random = (short)irand();
	if (controlled->NumVariants > 1) {
		if (controlled->NumNodes == 1) {
			Vector3 position;
			position.x = ::Random.frand(-5.0f, 5.0f);
			position.y = 0.0f;
			position.z = ::Random.frand(-5.0f, 5.0f);
			position += controlled->Nodes[0].Position;
			Mover.Path.SetPosition(position);
			Mover.Path.SetDirection(controlled->Nodes[0].Direction);
		} else if (controlled->NumNodes == 2) {
			Vector3 direction;
			direction.x = controlled->Nodes[1].Position.x - controlled->Nodes[0].Position.x;
			direction.y = 0.0f;
			direction.z = controlled->Nodes[1].Position.z - controlled->Nodes[0].Position.z;
			Vector3 position(0.0f, 0.0f, 0.0f);
			position.AddScaled(controlled->Nodes[0].Position, direction, ::Random.frand());
			Mover.Path.SetPosition(position);
			Mover.Path.SetDirection(controlled->Nodes[0].Direction);
		}
	}
}

// 0x00541830
void mcPed::ReleaseType()
{
	Model.SetType(0);
}

// 0x00541840
void mcPed::DeactivateControlled()
{
	Inst.FreeRagdoll();
	Inst.Remove();
	Mover.RemoveControlled();
	Model.SetVisible(false);
	Active = 0;
}

// 0x00541880
phInst *mcPed::FindNearestInst()
{
	PHLEVEL->SetCullSphere(Model.Matrix.d, 6.0f, 0xE);
	float nearest = 36.0f;
	phInst *found = 0;
	for (phInst *inst = PHLEVEL->GetFirstCulled(); inst; inst = PHLEVEL->GetNextCulled()) {
		if (inst == &Inst)
			continue;
		Vector3 offset;
		offset.Subtract(Model.Matrix.d, inst->GetPosition());
		float distance = offset.Mag2();
		if (distance < nearest) {
			nearest = distance;
			found = inst;
		}
	}
	return found;
}

// 0x00541950
void mcPed::ResetControlled()
{
	ActivateControlled();
}

// 0x00541960
bool mcPed::IsTriggerControlled() const
{
	return Controlled ? Controlled->TriggerControlled : false;
}

// 0x00541980
int mcPed::GetStartNode() const
{
	int node = 0;
	if (Controlled) {
		for (int i = 0; i < Controlled->NumNodes; i++) {
			if (Controlled->Nodes[i].IdleAnim == mcControlledPed::STATE_START)
				node = i;
		}
	}
	if (Model.GetType()->Data->GetAnimation(mcPedModelData::ANIM_START)->FrameCount <= 1)
		node = 0;
	return node;
}

// 0x005419E0
void mcPed::SkipStart()
{
	if (Controlled) {
		int node = Mover.Path.GetNode();
		if (GetStartNode() >= node) {
			Mover.SkipStart();
			Inst.UpdatePosition();
		}
	}
}

// 0x00541A20
void mcPed::StartRace()
{
	if (Controlled && Brain.State == mcPedBrain::STATE_START)
		Animator.Play(23, false, 0, true);
}
