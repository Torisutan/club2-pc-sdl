// mcPedStaticInst is in the messages of the exe, as is Activate. The other names are ours.
#ifndef MCPED_PEDINST_H
#define MCPED_PEDINST_H

#include "ph/inst.h"

class crRagdoll;
class mcPed;

// A person for the physics.
class mcPedStaticInst : public phInstBreakable {
public:
	mcPedStaticInst();                                   // 0x00543060
	virtual ~mcPedStaticInst();                          // 0x00542C90
	virtual int GetType() const { return 10; }
	virtual bool OnImpact(phImpact *impact, phInst *other);
	virtual float GetBreakImpulse2() const { return 500.0f; }
	virtual bool Break(phImpact *impact, phLevel *level, phBreakResult &result);
	virtual void PutBack(phLevel *level);

	void InitArchetype();                                // 0x00542CD0
	void Remove();                                       // 0x00542CF0, from the level
	void UpdatePosition();                               // 0x00542D10
	void Activate();                                     // 0x005430B0
	void Restore(phLevel *level);                        // after it was broken loose
	bool ActivateRagdoll();
	void FreeRagdoll();                                  // 0x00543120
	void UpdateRagdoll();                                // 0x00543170

	mcPed *Ped;                                          // +0x50
	bool RagdollActive;                                  // +0x54
	crRagdoll *Ragdoll;                                  // +0x58
	Vector3 Up;                                          // +0x5C, away from the ground
};

#endif
