// The names of the classes and functions are those of Midtown Madness 2 (docs/reference/web/mm2_beta2.map, contactmgr.obj), the
// members and phContactMgr::GetHeldContactHash and RemoveContacts are ours.
#ifndef PH_CONTACTMGR_H
#define PH_CONTACTMGR_H

#include "ph/contact.h"

// The contacts between two objects that hardly move against each other. They are used again as long as that is so. The compiler makes
// the operator= at 0x00593640.
class phHeldContact {
public:
	enum { MaxContacts = 24 };

	int IdA;                             // +0x00, the address of the instance, 0 for an empty entry
	int IdB;                             // +0x04, never less than IdA
	Matrix34 Relative;                   // +0x08, where B was, seen from A
	float MaxMoved;                      // +0x38, FLT_MAX if the contacts have to be computed again
	int Hash;                            // +0x3C
	int NumContacts;                     // +0x40
	int Contacts[MaxContacts];           // +0x44, indices in phContactMgr, or phContact::NONE
};

// Finds the contacts of the last frame again. The first HashSize contacts are the ends of the lists.
class phContactMgr {
public:
	phContactMgr();
	~phContactMgr();

	void Reset();
	void CalcHeldContacts(phContactObject a, phContactObject b, int held);
	void CalcNextOverSamples();
	void Update();
	bool CalcContact(const phImpact &impact, int index, const Vector3 &velocity, const Vector3 &velocityA, const Vector3 &velocityB,
		const Vector3 &position, Vector3 &force, Matrix34 &gradient);
	bool TestHeldContact(phContactObject a, phContactObject b, int &held);
	int AddHeldContact(phContactObject a, phContactObject b);
	void AddHeldContact(const phImpact *impact)	// not inlined at 0x005809E0
	{
		phContactObject a, b;
		b.Set(impact->ColliderB, impact->InstB);
		a.Set(impact->ColliderA, impact->GetInstA(-1));
		AddHeldContact(a, b);
	}
	void CalcImpact(phImpact *impact, int index, const Vector3 &velocityA, const Vector3 &velocityB);
	void RemoveContacts(const phCollider *collider, const phInst *inst);
	float GetCMSeconds() const;
	float GetCMInvSeconds() const;
	void SetCMOversampleTime(float seconds);

private:
	void ClearContactList();
	int CalcContactHash(int type, int indexA, int indexB, int instA, int instB) const;
	void Resize();
	int AllocNewContact(int list);
	void RemoveContact(int index);
	int SeekContact(int list, const phImpact &impact, int index) const;

	int GetHeldContactHash(int idA, int idB) const
	{
		int hash = idA + idB * 10007;
		if (hash < 0)
			hash = -hash;
		return hash % MaxHeldContacts;
	}
	int SeekHeldContact(int idA, int idB, int index) const;
	void ClearHeldContactTable();
	void RemoveHeldContact(int index);
	bool AddHCEntry(int held, int contact);
	bool HCContactGone(const phHeldContact *held) const;
	void HeldContactResize();
	bool GetNextHeldContact(int held, int &position, int &contact, bool &isFlipped) const;
	void CalcHeldContact(int held, const int &contact, const Vector3 &velocity, const Vector3 &velocityA, const Vector3 &velocityB,
		Vector3 &force, Matrix34 &gradient);

	int NumContacts;                     // +0x00, with the ends of the lists
	int HashSize;                        // +0x04
	int MaxContacts;                     // +0x08
	phContact *Contacts;                 // +0x0C
	int MaxHeldContacts;                 // +0x10
	phHeldContact *HeldContacts;         // +0x14
	int NumHeldContacts;                 // +0x18
	phContactObject CurrentA;            // +0x1C, the objects of CurrentHeldContact
	phContactObject CurrentB;            // +0x24
	int CurrentHeldContact;              // +0x2C
	bool UsesOversampleTime;             // +0x30
	float OversampleSeconds;             // +0x34
	float InvOversampleSeconds;          // +0x38
};

#endif
