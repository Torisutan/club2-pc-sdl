// A person on the sidewalk. The class name follows mcPedStaticInst and mcPedMover, which are in the exe; all other names are ours.
#ifndef MCPED_PED_H
#define MCPED_PED_H

#include "mcai/railnetwork.h"
#include "mcped/pedbrain.h"
#include "mcped/pedinst.h"
#include "mcped/pedmodel.h"
#include "mcped/pedmover.h"

struct mcControlledPed;

class mcPed : public aiObstacle {
public:
	mcPed();
	virtual ~mcPed();

	virtual const Matrix34 &GetObstacleMatrix() { return Model.Matrix; }
	virtual const Vector3 &GetVelocity() { return Velocity; }
	virtual float GetSize(Vector2 &size)
	{
		size.Set(1.0f, 1.0f);
		return 2.0f;
	}
	virtual phInst *Virtual10() { return &Inst; }
	virtual int Virtual14() { return 4; }

	void Reset();
	void Update();
	bool Activate(mcPedModelType *type, unsigned short rail, float part);	// at a part of the length of a rail
	bool ActivateControlled();
	void Deactivate();
	void InitControlled(mcPedModelType *type, int variant, mcControlledPed *controlled);
	void ReleaseType();
	void DeactivateControlled();
	phInst *FindNearestInst();                           // around here, not the own one
	void ResetControlled();
	bool IsTriggerControlled() const;
	int GetStartNode() const;                            // where it waits for the start of the race
	void SkipStart();
	void StartRace();

	static Vector3 Velocity;                             // 0x006C38D8, always 0

	mcPedAnimator Animator;                              // +0x010
	mcPedBrain Brain;                                    // +0x020
	mcPedMover Mover;                                    // +0x064
	mcPedModel Model;                                    // +0x110
	mcPedStaticInst Inst;                                // +0x184
	unsigned short Active;                               // +0x1EC
	float GetRandom() const { return Random / 32768.0f; }	// 0 to 1

	short Random;                                        // +0x1EE
	mcControlledPed *Controlled;                         // +0x1F0, or 0
};

#endif
