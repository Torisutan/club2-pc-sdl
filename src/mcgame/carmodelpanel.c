// The names are ours.
#include "mcgame/carmodelpanel.h"
#include "core/new.h"
#include "gfx/model.h"
#include "mceffects/mceffects.h"
#include "ph/level.h"


// 0x004E57B0
bool mcCarPanelInst::Virtual18(phImpact *impact, phInst *other)
{
	FUN_00506da0(*impact, this, Panel->InertialCS.Velocity, Panel->InertialCS.Matrix, -100000.0f, Panel->Collider);
	return false;
}

// 0x004E57F0
void mcCarPanel::SetArchetype(phArchetype *archetype)
{
	if (archetype)
		archetype->AddRef();
	if (Archetype)
		Archetype->Release();
	Archetype = archetype;
}

// 0x004E5830
mcCarPanel::mcCarPanel()
{
	for (int i = 0; i < NumModels; i++) {
		Models[i][0] = 0;
		Models[i][1] = 0;
		Models[i][2] = 0;
		Models[i][3] = 0;
	}
	Pivot.Identity();
	Matrix.Identity();
	Detached = false;
	Archetype = 0;
#line 41 "carmodelpanel.c"
	Collider = NEW phCollider;
	Inst = NEW mcCarPanelInst;
	Inst->Panel = this;
	LevelIndex = phInst::NoLevelIndex;
	Unknown288.Zero();
	Health = FullHealth;
}

// 0x004E5950
mcCarPanel::~mcCarPanel()
{
	if (LevelIndex != phInst::NoLevelIndex)
		PHLEVEL->DeleteObject(LevelIndex);
	for (int i = 0; i < NumModels; i++) {
		gfxReleaseModel(Models[i][0]);
		gfxReleaseModel(Models[i][1]);
		gfxReleaseModel(Models[i][2]);
		gfxReleaseModel(Models[i][3]);
	}
	SetArchetype(0);
	delete Inst;
	delete Collider;
}
