#include "core/new.h"
#include "cranimation/ragdoll.h"
#include "cranimation/ragdolltype.h"
#include "cranimation/skeleton.h"
#include "ph/level.h"


// 0x0057E380
crRagdoll::crRagdoll()
{
	IsActive = false;
	Type = 0;
	Archetype = 0;
	Matrices = 0;
	Inst = 0;
	LastMatrices = 0;
	InertialCS = 0;
}

// 0x0057E3D0
crRagdoll::~crRagdoll()
{
	if (Inst && Inst->LevelIndex != phInst::NoLevelIndex)
		PHLEVEL->DeleteObject(Inst->LevelIndex);
	delete[] Matrices;
	delete[] LastMatrices;
	delete InertialCS;
}

// 0x0057E430
void crRagdoll::SetType(crRagdollType *type)
{
	Type = type;
	Archetype->Copy(type->Archetype);
	if (phConfig::IsRefCountingEnabled()) {
		Archetype->AddRef();
		Archetype->Bound->AddRef();
	}
	InertialCS->SetBody(&type->Body);
}

// 0x0057E490
void crRagdoll::SetInst(phInst *inst)
{
	if (inst == Inst)
		return;
	if (Inst)
		Inst->SetArchetype(0);
	Inst = inst;
	if (inst)
		inst->SetArchetype(Archetype);
}

// 0x0057E4D0
phBoundComposite *crRagdoll::GetBound() const
{
	return static_cast<phBoundComposite *>(Archetype->Bound);
}

// 0x0057E4E0
void crRagdoll::Deactivate(crSkeleton *skeleton, bool disable)
{
	skeleton->Bones[0].Local.d.Set(RootPosition);
	if (disable) {
		unsigned short levelIndex = Inst->LevelIndex;
		if (levelIndex != phInst::NoLevelIndex) {
			int state = PHLEVEL->States[levelIndex];
			if (state == phLevel::STATE_ACTIVE || state == phLevel::STATE_INACTIVE)
				PHLEVEL->DeleteObject(levelIndex);
		}
	}
	if (Archetype) {
		phBoundComposite *bound = static_cast<phBoundComposite *>(Archetype->Bound);
		for (int i = 0; i < bound->MaxBounds; i++)
			bound->SetBound(i, 0);
	}
	IsActive = false;
}

// 0x0057E580
void crRagdoll::Update(const crSkeleton &skeleton)
{
	for (int i = GetBound()->NumBounds - 1; i >= 0; i--) {
		int link = InertialCS->Body->BoundLinks[i];
		if (link < 0)
			continue;
		Matrix34 &matrix = Matrices[i];
		LastMatrices[i].Set(matrix);
		matrix.Dot(Type->Parts[link].Matrix, skeleton.Globals[Type->Parts[link].Bone]);
		matrix.DotTranspose(*skeleton.Root);
	}
}

// 0x0057E660
void crRagdoll::SaveMatrices()
{
	for (int i = GetBound()->NumBounds - 1; i >= 0; i--)
		LastMatrices[i].Set(Matrices[i]);
}

// 0x0057E6F0
void crRagdoll::Init(int maxBounds, int maxLinks, phArchetype *archetype)
{
	Archetype = archetype;
	phBoundComposite *bound = static_cast<phBoundComposite *>(archetype->Bound);
	if (!bound) {
#line 64
		bound = NEW phBoundComposite(maxBounds);
		Archetype->SetBound(bound);
	}
#line 74
	Matrices = NEW Matrix34[maxBounds];
	LastMatrices = NEW Matrix34[maxBounds];
	bound->Matrices = Matrices;
	bound->LastMatrices = LastMatrices;
#line 80
	InertialCS = NEW phLinkedICS;
	InertialCS->Init(maxLinks);
	if (Inst)
		Inst->SetArchetype(Archetype);
}

// 0x0057E7D0
void crRagdoll::UpdateLinks()
{
	int count = GetBound()->NumBounds;
	for (int i = 0; i < count; i++) {
		int link = InertialCS->Body->BoundLinks[i];
		if (link >= 0) {
			Transform local;
			local.FromMatrix34(Matrices[i]);
			Transform transform;
			transform.Dot(InertialCS->Inverse, local);
			InertialCS->SetLink(link, transform);
		}
	}
}

// 0x0057E860
void crRagdoll::Activate(crSkeleton *skeleton, phInst *inst, bool keepRoot)
{
	IsActive = true;
	if (keepRoot)
		RootPosition.Set(skeleton->Bones[0].Local.d);
	else
		RootPosition.Zero();
	skeleton->Bones[0].Local.d.Add(skeleton->Root->d);
	if (inst)
		SetInst(inst);
	else {
		Matrix34 matrix(Type->RootMatrix);
		matrix.Dot(skeleton->Globals[Type->RootBone]);
		Inst->SetMatrix(matrix);
	}
	skeleton->Bones[0].Local.d.Subtract(Inst->GetPosition());
	skeleton->Root = &Inst->Matrix;

	Sleep.Init(InertialCS);
	Collider.Init(Inst, InertialCS, &Sleep);
	static_cast<phInertialCS *>(InertialCS)->Init(Archetype->GetMass(), Archetype->GetInvMass(), Archetype->GetAngInertia(), Archetype->GetInvAngInertia());
	InertialCS->Zero();
	InertialCS->SetMatrix(Inst->Matrix);
	InertialCS->UpdateTransforms();

	phBoundComposite *bound = GetBound();
	int count = bound->NumBounds;
	for (int i = 0; i < count; i++) {
		int link = InertialCS->Body->BoundLinks[i];
		if (link >= 0) {
			const crRagdollPart &part = Type->Parts[link];
			Matrices[i].Dot(part.Matrix, skeleton->Globals[part.Bone]);
			Matrices[i].DotTranspose(Inst->Matrix);
			for (int j = 0; j < part.Bones.Count; j++)
				skeleton->Bones[part.Bones.Bones[j]].Local.Set(part.Bones.Matrices[j]);
		}
		else
			Matrices[i].Set(bound->FirstMatrices[i]);
	}
	SaveMatrices();
	bound->Update();
	UpdateLinks();
	PHLEVEL->AddActiveObject(&Collider, false);
}
