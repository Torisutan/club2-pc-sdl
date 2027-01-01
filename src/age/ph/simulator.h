// The file name is simulator.cpp; the names of the class, its functions and its members are ours.
#ifndef PH_SIMULATOR_H
#define PH_SIMULATOR_H

class Vector3;
class mcLevelSimple;
class phArchetypeDamp;
class phCollider;
class phContactMgr;
class phImpact;
class phInertialCS;
class phInst;
class phInstBreakable;

class phSimulator {
public:
	enum { MaxCollisions = 120 };

	phSimulator();
	virtual ~phSimulator();
	virtual void Virtual04(phImpact *impact);            // 0x00584A00, tells the instances about it after the impulses are known
	virtual bool Virtual08();                            // 0x00580B60, moves all active objects; true if no time has passed
	virtual void Virtual0C();                            // 0x005871D0
	virtual void Virtual10();                            // 0x00586220, moves them by the pushes of the collisions
	virtual void Virtual14(phImpact *impact);            // 0x005869B0
	virtual void Virtual18(phImpact *impact);            // 0x00584970, tells the instances about it

	void Init(mcLevelSimple *level);                     // 0x00580A90
	bool Update();
	void Reset();
	bool AddCollision(int levelIndex);                   // 0x00580B20, a static object that can hit others in this frame
	void FUN_00586300(phImpact *impact, bool);
	// These two break a static object if the force is strong enough, and activate an inactive one. mass is that of the object that
	// pushes; ApplyForce changes force to what comes back to it and returns whether anything moves.
	bool ApplyForce(int levelIndex, Vector3 &force, const Vector3 &position, float mass);
	void ApplyImpulse(int levelIndex, const Vector3 &impulse, const Vector3 &position, int part);
	void FUN_00586c00(phImpact *impact);

	mcLevelSimple *Level;                                // +0x04
	phContactMgr *ContactMgr;                            // +0x08
	bool UsesSleep;                                      // +0x0C
	int NumSamples;                                      // +0x10, for each frame
	float SampleSeconds;                                 // +0x14
	float MaxSpeed;                                      // +0x18, an argument of phImpact::ScaleImpulse
	int NumActive;                                       // +0x1C, when the sample started
	int Unknown20;                                       // +0x20, a count for Unknown24
	int *Unknown24;                                      // +0x24
	int NumCollisions;                                   // +0x28
	int *Collisions;                                     // +0x2C, indices of static objects

private:
	void FUN_00580d40(phImpact *impact, int index, float share, bool);
	bool BreakInst(phImpact *impact, phInstBreakable *inst);	// 0x00581010
	void FUN_005811c0(phInst *inst, const Vector3 &impulse, const Vector3 &position);	// moves what an instance broke into
	void FUN_005816c0(phInst *inst, phInertialCS *inertialCS, phCollider *collider, phImpact *impact);	// makes an instance active
	bool FUN_00581790(phImpact *impact);
	bool RemoveDoubleContacts(phImpact *impact);         // 0x005839B0
	bool FUN_00583ab0(phImpact *impact, const Vector3 &impulse, const Vector3 &angImpulse, bool isA);	// where the contacts have to be
	bool FUN_005818a0(phImpact *impact);
	bool RemovePullingContacts(phImpact *impact);        // 0x00584730, returns whether there were none
	void FUN_005847a0(phImpact *impact, bool useContacts);
	void ApplyDamping(phArchetypeDamp *archetype, phCollider *collider);	// 0x00584A90
public:
	bool TryToBreak(phInstBreakable *inst, phImpact *impact, float impulse2);	// 0x00585080
private:
	void FUN_00585120(phImpact *impact, bool);
	void FUN_00585970(phImpact *impact, bool);
	void FUN_00586370(phInst *inst, phImpact *impact);
	void FUN_00586a10(phImpact *impact);
	void FUN_00586d00(phImpact *impact);
	void FUN_00586eb0(phImpact *impact);                 // finds what the static objects in Collisions hit
};

extern phSimulator *PHSIM;

#endif
