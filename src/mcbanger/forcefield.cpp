#include "mcbanger/forcefield.h"
#include "core/new.h"
#include "ph/level.h"
#include "ph/simulator.h"
#include "core/output.h"


mcForceFieldManager *mcForceFieldManager::Instance;


// 0x00477B20
mcForceField *mcForceFieldManager::GetActiveForceField(const Vector3 &position, bool unknownFC, float forceCoef, float minForceRadius, float minRadius,
	float maxRadius)
{
	mcForceField *field = GetFree();
	if (field) {
		Matrix34 matrix;
		matrix.Set(M34_IDENTITY);
		matrix.d.Set(position);
		field->Matrix.Set(matrix);
		if (PHLEVEL->AddStaticObject(field, false) != phInst::NoLevelIndex) {
			phBoundForceField &bound = field->Field;
			bound.ForceType = 1;
			bound.SetPosition(position);
			bound.ForceCoef = forceCoef;
			float start = minRadius > 0.0f ? minRadius : 1.0f;
			float stop = maxRadius > 0.0f ? maxRadius : 20.0f;
			Displayf("minRadius %f, maxRadius %f", start, stop);
			bound.Grow(start, stop, 160.0f);
			if (minForceRadius > 0.0f)
				bound.MinForceRadius = minForceRadius;
			bound.Start(1.0f);
			field->UnknownFC = unknownFC;
		} else {
			Warningf("mcForceFieldManager::GetActiveForceField couldn't add forcefield to physics level.");
			return 0;
		}
	}
	return field;
}

// 0x00477DE0
mcForceField::mcForceField()
{
	Field.AddRef();
	OwnArchetype.AddRef();
	LevelIndex = NoLevelIndex;
	OwnArchetype.SetBound(&Field);
	OwnArchetype.SetIncludeFlags(0x1, false);
	OwnArchetype.SetIncludeFlags(0x10, false);
	OwnArchetype.SetIncludeFlags(0x8000, true);
	OwnArchetype.SetTypeFlags(0x10, false);
	OwnArchetype.SetTypeFlags(0x4000, true);
	SetArchetype(&OwnArchetype);
	UnknownFC = true;
}

// 0x00477970
mcForceField::~mcForceField()
{
	SetArchetype(0);
	OwnArchetype.SetBound(0);
	Field.Release(false);
	OwnArchetype.Release(false);
}

// 0x004779C0
int mcForceField::GetType() const
{
	return FORCE_FIELD;
}

// 0x004779D0
bool mcForceField::Update()
{
	if (Field.IsActive()) {
		if (Field.Update()) {
			PHLEVEL->DeleteObject(LevelIndex);
		} else {
			PHSIM->AddCollision(LevelIndex);
			return true;
		}
	}
	return false;
}

// 0x00477A20
void mcForceField::Reset()
{
	Field.Reset();
	if (LevelIndex != NoLevelIndex)
		PHLEVEL->DeleteObject(LevelIndex);
	UnknownFC = true;
}

// 0x00477D00
void mcForceField::SetPosition(const Vector3 &position)
{
	Matrix34 matrix;
	matrix.Set(M34_IDENTITY);
	matrix.d.Set(position);
	Matrix.Set(matrix);
	Field.SetPosition(position);
}

// 0x00477EB0
mcForceFieldManager::mcForceFieldManager()
{
	Active = false;
}

// 0x00477EE0
mcForceFieldManager::~mcForceFieldManager()
{
	Reset();
}

// 0x00477F20
mcForceFieldManager *mcForceFieldManager::Create()
{
#line 93
	Instance = NEW mcForceFieldManager;
	return Instance;
}

// 0x00477A50
void mcForceFieldManager::Destroy()
{
	delete Instance;
	Instance = 0;
}

// 0x00477A70
mcForceFieldManager *mcForceFieldManager::Get()
{
	return Instance;
}

// 0x00477A80
void mcForceFieldManager::Update()
{
	if (Active) {
		Active = false;
		for (int i = 0; i < MaxFields; i++)
			if (Fields[i].Update())
				Active = true;
	}
}

// 0x00477AC0
void mcForceFieldManager::Reset()
{
	for (int i = 0; i < MaxFields; i++)
		Fields[i].Reset();
	Active = false;
}

// 0x00477AF0
mcForceField *mcForceFieldManager::GetFree()
{
	for (int i = 0; i < MaxFields; i++) {
		if (!Fields[i].Field.IsActive()) {
			Active = true;
			Fields[i].Flags = 0;
			return &Fields[i];
		}
	}
	return 0;
}
