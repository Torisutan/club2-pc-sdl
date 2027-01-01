#include "core/new.h"
#include "core/output.h"
#include "cranimation/ragdoll.h"
#include "cranimation/ragdollmgr.h"
#include "cranimation/ragdolltype.h"


crRagdollMgr *RAGDOLLMGR;

// 0x0057DCA0
crRagdollMgr::crRagdollMgr()
{
	Types = 0;
	Ragdolls = 0;
	Insts = 0;
	Archetypes = 0;
	TypeCount = 0;
	RagdollCount = 0;
}

// 0x0057DCC0
bool crRagdollMgr::RemoveType(crRagdollType *type)
{
	for (int i = 0; i < TypeCount; i++) {
		if (&Types[i] == type) {
			if (Types[i].Archetype) {
				Types[i].Archetype->Release();
				Types[i].Archetype = 0;
			}
			Types[i].Unload();
			return true;
		}
	}
	return false;
}

// 0x0057DD20
bool crRagdollMgr::ReleaseType(crRagdollType *type)
{
	type->Release();
	if (type->RefCount == 0)
		return RemoveType(type);
	return true;
}


// 0x0057DD50
crRagdollType *crRagdollMgr::AddType(const char *name, const crSkeletonData *skeleton)
{
	crRagdollType *type = 0;
	for (int i = 0; i < TypeCount; i++) {
		if (!Types[i].IsUsed()) {
			type = &Types[i];
			break;
		}
	}
	if (!type || !type->Load(skeleton, name))
		return 0;
	if (Ragdolls && (type->GetNumBounds() > Ragdolls[0].GetNumBounds() || type->Body.NumLinks > Ragdolls[0].InertialCS->MaxLinks)) {
		Warningf("crRagdollMgr::AddType failed to add %s because InitRagdolls was called too early", name);
		return 0;
	}
	type->AddRef();
	return type;
}

// 0x0057DE20
crRagdollType *crRagdollMgr::GetType(const char *name, const crSkeletonData *skeleton)
{
	for (int i = 0; i < TypeCount; i++) {
		if (Types[i].IsUsed() && strcmp(name, Types[i].Name) == 0) {
			Types[i].AddRef();
			return &Types[i];
		}
	}
	if (skeleton)
		return AddType(name, skeleton);
	return 0;
}

// 0x0057DEF0
bool crRagdollMgr::Init(int count, bool hasInsts, phInst **insts, phArchetypeDamp **archetypes, int boundCount, int linkCount)
{
	int maxBounds = boundCount;
	int maxLinks = linkCount;
	int i;
	if (maxBounds <= 0 || maxLinks <= 0) {
		for (i = 0; i < TypeCount; i++) {
			if (Types[i].IsUsed()) {
				int bounds = Types[i].GetBound()->NumBounds;
				if (maxBounds <= bounds)
					maxBounds = bounds;
				if (maxLinks <= Types[i].Body.NumLinks)
					maxLinks = Types[i].Body.NumLinks;
			}
		}
		if (maxBounds <= 0 || maxLinks <= 0)
			return false;
	}

	RagdollCount = count;
#line 304
	Ragdolls = NEW crRagdoll[count];
	if (hasInsts) {
		if (insts)
			Insts = insts;
		else {
#line 315
			Insts = NEW phInst *[RagdollCount];
			for (i = 0; i < RagdollCount; i++)
#line 318
				Insts[i] = NEW phInst;
		}
	} else
		Insts = 0;

	if (archetypes)
		Archetypes = archetypes;
	else {
#line 340
		Archetypes = NEW phArchetypeDamp *[RagdollCount];
		for (i = 0; i < RagdollCount; i++)
#line 343
			Archetypes[i] = NEW phArchetypeDamp;
	}
	if (phConfig::IsRefCountingEnabled()) {
		for (i = 0; i < RagdollCount; i++)
			Archetypes[i]->AddRef();
	}

	for (i = 0; i < RagdollCount; i++)
		Ragdolls[i].Init(maxBounds, maxLinks, Archetypes[i]);
	return true;
}

// 0x0057E140
void crRagdollMgr::Kill()
{
	delete[] Ragdolls;
	Ragdolls = 0;
	for (int i = 0; i < RagdollCount; i++) {
		if (Insts && Insts[i])
			delete Insts[i];
		if (Archetypes && phConfig::IsRefCountingEnabled())
			Archetypes[i]->Release();
	}
	delete[] Insts;
	Insts = 0;
	delete[] Archetypes;
	Archetypes = 0;
	RagdollCount = 0;
}

// 0x0057E200
crRagdoll *crRagdollMgr::GetFree(crRagdollType *type)
{
	if (type) {
		for (int i = 0; i < RagdollCount; i++) {
			if (!Ragdolls[i].InUse()) {
				Ragdolls[i].SetType(type);
				if (Insts)
					Ragdolls[i].SetInst(Insts[i]);
				else
					Ragdolls[i].SetInst(0);
				return &Ragdolls[i];
			}
		}
	}
	return 0;
}

// 0x0057E280
crRagdollMgr *crRagdollMgr::Create()
{
#line 23
	return RAGDOLLMGR = NEW crRagdollMgr;
}

// 0x0057E2B0
void crRagdollMgr::KillTypes()
{
	TypeCount = 0;
	delete[] Types;
	Types = 0;
}

// 0x0057E310
void crRagdollMgr::InitTypes(int count)
{
	KillTypes();
	TypeCount = count;
#line 64
	Types = NEW crRagdollType[count];
}
