// All names are ours, except phContact and phContactMgr, which are in the Midtown Madness 2 linker map.
#ifndef PH_CONTACT_H
#define PH_CONTACT_H

#include "ph/impact.h"

class phContact;

// One of the two objects of a contact.
struct phContactObject {
	phContactObject() { Collider = 0; Inst = 0; }
	phContactObject(phCollider *collider) { Collider = collider; Inst = 0; }
	phContactObject(phInst *inst) { Collider = 0; Inst = inst; }

	void Set(const phContactObject &object) { Collider = object.Collider; Inst = object.Inst; }
	void Set(phCollider *collider, phInst *inst) { Collider = collider; Inst = collider ? 0 : inst; }

	const phInst *GetInst() const;
	phInertialCS *GetInertialCS() const;
	void GetLocalVelocity(const phContact &contact, Vector3 &velocity) const;
	void ApplyForce(const Vector3 &force, const phContact &contact, const Matrix34 &gradient) const;
	const Matrix34 &GetMatrix() const;
	phBound *GetBound() const;

	phCollider *Collider;                // +0x00
	phInst *Inst;                        // +0x04, only if there is no Collider
};

// A contact that lasts for more than one frame.
class phContact {
public:
	enum { NONE = -1 };                  // for an index, and for State
	enum { STARTED, HELD, OLD };         // our names

	static void SetSamples(int samples);
	static void SetSamples(int samples, float ratio);

	phContact() { Handle = 0; }

	static void DisableContacts();       // the name is in the Midtown Madness 2 linker map

	void Copy(const phContact &contact);
	void Init(const phImpact &impact, int index);
	bool IsSame(const phImpact &impact, int index) const;
	// 0x00590630, not matched yet. CalcContactForce in the map. Returns whether the contact holds.
	bool CalcContactForce(const phImpact *impact, int index, const Vector3 &velocity, const Vector3 &velocityA, const Vector3 &velocityB,
		bool isFirst, Vector3 &force, Matrix34 &gradient, float *, float seconds, float invSeconds);

	static bool AreContactsEnabled() { return ContactsEnabledFlag; }
	static float GetSampleRatio() { return SampleRatio; }
	static float GetInvSamples() { return InvSamples; }
	static int GetNumSamples() { return NumSamples; }

	static float LastSeconds;            // the time of the last step
	static int Unknown6C9028;            // the simulator counts with it
	void Flip();
	Vector3 GetForce(const Vector3 *extra) const;

	phContactObject A;                   // +0x00
	phContactObject B;                   // +0x08
	int Type;                            // +0x10, as in phImpactContact
	int IndexA;                          // +0x14
	int IndexB;                          // +0x18
	const phInst *InstA;                 // +0x1C
	const phInst *InstB;                 // +0x20
	Vector3 Position;                    // +0x24
	Vector3 Normal;                      // +0x30
	float Friction;                      // +0x3C
	float Elasticity;                    // +0x40
	int PartA;                           // +0x44
	int PartB;                           // +0x48
	int State;                           // +0x4C, STARTED and so on
	int LastState;                       // +0x50, State in the last frame
	bool Unknown54;                      // +0x54
	float Unknown58;                     // +0x58, how far the objects are in each other along Normal
	Vector3 Unknown5C;                   // +0x5C, and how far they slid
	float Unknown68;                     // +0x68
	float Unknown6C;                     // +0x6C
	float Unknown70;                     // +0x70
	Vector3 Unknown74;                   // +0x74, one for each object
	Vector3 Unknown80;                   // +0x80
	float Unknown8C;                     // +0x8C
	float Spring;                        // +0x90
	float Damping;                       // +0x94
	int Previous;                        // +0x98, in the list of phContactMgr
	int Next;                            // +0x9C
	int *Handle;                         // +0xA0, kept equal to the index of this contact

private:
	static void ComputeInvSamples();

	static bool ContactsEnabledFlag;     // the name is in the linker map
	static float SampleRatio;
	static float InvSamples;
	static int NumSamples;
	static float DampingScale;
	static float SpringMove;
	static float SpringScale;
};

// The instances of an impact, whether they have a collider or not. In contact.cpp.
const phInst *GetInstA(const phImpact &impact);
const phInst *GetInstB(const phImpact &impact);

#endif
