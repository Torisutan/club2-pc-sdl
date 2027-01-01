#include "mcbanger/hingecollider.h"
#include "ph/level.h"
#include <float.h>


mcHingeColliderMgr HINGECOLLIDERMGR;

// 0x0047BC40
void mcHingeCollider::Reset()
{
	RestoreAxis.Zero();
	StartTime = 0.0f;
	phCollider::Reset();
}

// 0x0047BED0
mcHingeColliderMgr::mcHingeColliderMgr()
{
	for (int i = 0; i < MaxColliders; i++) {
		Sleeps[i].Init(&InertialCSs[i]);
		Colliders[i].Init(0, &InertialCSs[i], &Sleeps[i]);
	}
	Reset();
}

// 0x0047BE00
void mcHingeColliderMgr::Reset()
{
	int i;
	for (i = 0; i < MaxColliders; i++)
		Release(i);
	NumUsed = 0;
	for (i = 0; i < MaxColliders; i++) {
		Used[i] = false;
		Sleeps[i].Restart();
		Colliders[i].Reset();
		InertialCSs[i].Reset();
	}
}

// 0x0047BCB0
mcHingeCollider *mcHingeColliderMgr::Take(int index)
{
	NumUsed++;
	mcHingeCollider *collider = &Colliders[index];
	collider->Reset();
	Used[index] = true;
	return collider;
}

// 0x0047BCF0
void mcHingeColliderMgr::Release(int index)
{
	int levelIndex = Colliders[index].LevelIndex;
	if (levelIndex != phInst::NoLevelIndex)
		PHLEVEL->PutBack(levelIndex, ((phInstBreakable *)Colliders[index].Inst)->StartLevelIndex);
	if (Used[index]) {
		Used[index] = false;
		NumUsed--;
	}
}

// 0x0047BD50
mcHingeCollider *mcHingeColliderMgr::Get()
{
	int i;
	for (i = 0; i < MaxColliders; i++)
		if (!Used[i])
			return Take(i);

	float oldestTime = FLT_MAX;
	int oldest = -1;
	for (i = 0; i < MaxColliders; i++) {
		if (Colliders[i].StartTime < oldestTime) {
			oldest = i;
			oldestTime = Colliders[i].StartTime;
		}
	}
	Release(oldest);
	return Take(oldest);
}

// 0x0047BE90
void mcHingeColliderMgr::Update()
{
	for (int i = 0; i < MaxColliders; i++)
		if (Used[i] && Sleeps[i].IsReady())
			Release(i);
}
