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
	virtual void AfterImpact(phImpact *impact);          // 0x00584A00, tells the instances about it after the impulses are known
	virtual bool MoveActive();                           // 0x00580B60, moves all active objects; true if no time has passed
	virtual void TestCollisions();                       // 0x005871D0
	virtual void PushActive();                           // 0x00586220, moves them by the pushes of the collisions
	virtual void HandleImpact(phImpact *impact);         // 0x005869B0
	virtual void BeforeImpact(phImpact *impact);         // 0x00584970, tells the instances about it

	void Init(mcLevelSimple *level);                     // 0x00580A90
	bool Update();
	void Reset();
	bool AddCollision(int levelIndex);                   // 0x00580B20, a static object that can hit others in this frame
	void SolveContacts(phImpact *impact, bool);
	// These two break a static object if the force is strong enough, and activate an inactive one. mass is that of the object that
	// pushes; ApplyForce changes force to what comes back to it and returns whether anything moves.
	bool ApplyForce(int levelIndex, Vector3 &force, const Vector3 &position, float mass);
	void ApplyImpulse(int levelIndex, const Vector3 &impulse, const Vector3 &position, int part);
	void HandleStaticImpact(phImpact *impact);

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
	void SolveOneContact(phImpact *impact, int index, float share, bool);
	bool BreakInst(phImpact *impact, phInstBreakable *inst);	// 0x00581010
	void PushPieces(phInst *inst, const Vector3 &impulse, const Vector3 &position);	// moves what an instance broke into
	void MakeActive(phInst *inst, phInertialCS *inertialCS, phCollider *collider, phImpact *impact);	// makes an instance active
	bool FindSlideDirections(phImpact *impact);
	bool RemoveDoubleContacts(phImpact *impact);         // 0x005839B0
	bool DistributeImpulse(phImpact *impact, const Vector3 &impulse, const Vector3 &angImpulse, bool isA);	// where the contacts have to be
	bool SolveSliding(phImpact *impact);
	bool RemovePullingContacts(phImpact *impact);        // 0x00584730, returns whether there were none
	void LimitImpulses(phImpact *impact, bool useContacts);
	void ApplyDamping(phArchetypeDamp *archetype, phCollider *collider);	// 0x00584A90
public:
	bool TryToBreak(phInstBreakable *inst, phImpact *impact, float impulse2);	// 0x00585080
private:
	void SolveTwoContacts(phImpact *impact, bool);
	void SolveManyContacts(phImpact *impact, bool);
	void HandleBreak(phInst *inst, phImpact *impact);
	void SolveStaticContacts(phImpact *impact);
	void FUN_00586d00(phImpact *impact);
	void TestStaticCollisions(phImpact *impact);         // finds what the static objects in Collisions hit
};

extern phSimulator *PHSIM;

#endif
