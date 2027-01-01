#include "ph/level.h"
#include "core/new.h"
#include "ph/collider.h"
#include "ph/intersection.h"
#include "ph/materialmgr.h"


phLevel *PHLEVEL;                                        // 0x006C8EB8

// 0x005805F0
phLevel::phLevel()
{
	IsInitialized = false;
	CulledActive = 0;
	CulledInactive = 0;
	CulledStatic = 0;
	CulledFixed = 0;
	MaxCulledActive = MaxCulled;
	MaxCulledInactive = MaxCulled;
	MaxCulledStatic = MaxCulled;
	MaxCulledFixed = MaxCulled;
	NumCulledActive = 0;
	NumCulledInactive = 0;
	NumCulledStatic = 0;
	NumCulledFixed = 0;
	Unknown58 = 0;
	CullTypes = AllTypes;
	CullCenter.Zero();
	CullRadius = 0.0f;
}

// 0x00580650
void phLevel::Init()
{
#line 77
	CulledActive = NEW unsigned short[MaxCulledActive];
	CulledInactive = NEW unsigned short[MaxCulledInactive];
	CulledStatic = NEW unsigned short[MaxCulledStatic];
	CulledFixed = NEW unsigned short[MaxCulledFixed];
}

// 0x005806B0
void phLevel::Shutdown()
{
	delete[] CulledActive;
	CulledActive = 0;
	delete[] CulledInactive;
	CulledInactive = 0;
	delete[] CulledStatic;
	CulledStatic = 0;
	delete[] CulledFixed;
	CulledFixed = 0;
}

// 0x005806F0
bool phLevel::IsNotStatic(int index) const
{
	return !(Static[index].Inst && States[Static[index].Inst->LevelIndex] == STATE_STATIC);
}

// 0x00580720
phCollider *phLevel::GetActiveCollider(int index) const
{
	if (index >= 0 && index <= MaxActive)
		return Active[index].Collider;
	return 0;
}

// 0x00580750
phCollider *phLevel::GetCollider(int levelIndex) const
{
	if (levelIndex >= 0 && levelIndex < MaxObjects && (States[levelIndex] == STATE_ACTIVE || States[levelIndex] == STATE_ASLEEP))
		return Active[Indices[levelIndex]].Collider;
	return 0;
}

// 0x00580790
phInst *phLevel::GetStaticInst(int index) const
{
	return Static[index].Inst;
}

// 0x005807B0
phInst *phLevel::GetCulledFixedInst(int index) const
{
	return Fixed[CulledFixed[index]].Inst;
}

// 0x005807D0
phInst *phLevel::GetCulledInactiveInst(int index) const
{
	return Inactive[CulledInactive[index]].Inst;
}

// 0x005807F0
phInst *phLevel::GetCulledStaticInst(int index) const
{
	return Static[CulledStatic[index]].Inst;
}

// 0x00580810
phCollider *phLevel::GetCulledCollider(int index) const
{
	return Active[CulledActive[index]].Collider;
}

// 0x00580830
int phLevel::GetCulledInactive(int index) const
{
	return CulledInactive[index];
}

// 0x00580840
bool phLevel::TestSegments(int count, const phSegment *const *segments, const Vector3 *, float, const Matrix34 *,
	phIntersection *const *intersections, const phInst *ignore, int includeFlags)
{
	bool hit = false;
	for (int i = 0; i < count; i++) {
		if (TestSegment(segments[i], intersections[i], ignore, includeFlags))
			hit = true;
	}
	return hit;
}

// 0x005808B0
phMaterial *phLevel::TestSegmentMaterial(const phSegment *segment, phIntersection *intersection, const phInst *ignore, int includeFlags)
{
	if (TestSegment(segment, intersection, ignore, includeFlags))
		return GetMaterial(intersection);
	return 0;
}

// 0x005808F0
phMaterial *phLevel::GetMaterial(const phIntersection *intersection)
{
	phMaterial *material = intersection->Inst->Archetype->Bound->GetMaterial(intersection->Index, intersection->Part);
	return material ? material : phMaterialMgr::Default;
}

// 0x00580920
phLevel::~phLevel()
{
	phLevel::Shutdown();
}
