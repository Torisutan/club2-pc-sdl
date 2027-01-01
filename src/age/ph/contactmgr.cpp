#include "ph/contactmgr.h"

#include "core/new.h"
#include "data/timemgr.h"
#include "ph/tolerance.h"
#include "vector/mathutil.h"

#include <float.h>


// 0x00593080
phContactMgr::~phContactMgr()
{
	delete[] Contacts;
	delete[] HeldContacts;
}

// 0x005930A0
void phContactMgr::ClearContactList()
{
	for (int i = 0; i < HashSize; i++) {
		Contacts[i].Previous = phContact::NONE;
		Contacts[i].Next = phContact::NONE;
	}
	NumContacts = HashSize;
}

// 0x005930E0
int phContactMgr::CalcContactHash(int type, int indexA, int indexB, int instA, int instB) const
{
	int hash = 0;
	switch (type) {
	case phImpactContact::EDGE_EDGE:
		if (instA < instB)
			hash = indexA + indexB * 17 + instA * 307 + instB * 10007;
		else
			hash = indexB + indexA * 17 + instB * 307 + instA * 10007;
		break;
	case phImpactContact::POINT_FACE:
		hash = indexA + instA * 17 + instB * 307;
		break;
	case phImpactContact::FACE_POINT:
		hash = indexB + instB * 17 + instA * 307;
		break;
	}
	if (hash < 0)
		hash = -hash;
	return HashSize ? hash % HashSize : 0;
}

// Twice as many contacts, and twice as many lists.
// 0x00593180
void phContactMgr::Resize()
{
	int oldNumContacts = NumContacts;
	HashSize *= 2;
	MaxContacts *= 2;
	phContact *oldContacts = Contacts;
#line 160
	Contacts = NEW phContact[MaxContacts];
	ClearContactList();
	for (int i = 0; i < oldNumContacts; i++) {
		phContact &contact = oldContacts[i];
		if (contact.Next >= 0) {
			int hash = CalcContactHash(contact.Type, contact.IndexA, contact.IndexB, (int)contact.InstA, (int)contact.InstB);
			int index = AllocNewContact(hash);
			Contacts[index].Copy(contact);
			Contacts[index].Handle = contact.Handle;
			if (contact.Handle)
				*contact.Handle = index;
		}
	}
	delete[] oldContacts;
}

// 0x00593290
int phContactMgr::AllocNewContact(int list)
{
	if (NumContacts >= MaxContacts)
		Resize();
	phContact *first = &Contacts[list];
	if (first->Next >= 0) {
		int index = NumContacts++;
		phContact *contact = &Contacts[index];
		phContact *next = &Contacts[first->Next];
		contact->Next = first->Next;
		next->Previous = index;
		first->Next = index;
		contact->Previous = list;
		contact->Handle = 0;
		return index;
	}
	first->Previous = list;
	first->Next = list;
	first->Handle = 0;
	return list;
}

// The last contact takes the place of the one that is removed.
// 0x00593330
void phContactMgr::RemoveContact(int index)
{
	phContact *contact = &Contacts[index];
	if (index < HashSize) {
		if (contact->Next < HashSize) {
			contact->Previous = phContact::NONE;
			contact->Next = phContact::NONE;
			return;
		}
		int list = index;
		index = contact->Next;
		phContact *next = &Contacts[index];
		contact->Copy(*next);
		contact->Handle = next->Handle;
		if (contact->Handle)
			*contact->Handle = list;
		contact = next;
	}
	Contacts[contact->Previous].Next = contact->Next;
	Contacts[contact->Next].Previous = contact->Previous;
	NumContacts--;
	if (index != NumContacts) {
		phContact *last = &Contacts[NumContacts];
		Contacts[last->Previous].Next = index;
		Contacts[last->Next].Previous = index;
		*contact = *last;
		if (last->Handle)
			*contact->Handle = index;
	}
}

// 0x00593440
int phContactMgr::SeekContact(int list, const phImpact &impact, int index) const
{
	const phContact *contact = &Contacts[list];
	if (contact->Next < 0)
		return phContact::NONE;
	while (!contact->IsSame(impact, index)) {
		list = contact->Next;
		if (list < HashSize)
			return phContact::NONE;
		contact = &Contacts[list];
	}
	return list;
}

// How far any point of the two objects can have moved, if move is the difference of two matrices.
// 0x005934C0
float EstMaxMoved(const Matrix34 &move, phContactObject a, phContactObject b)
{
	float x = fabsf(move.a.x) + fabsf(move.a.y) + fabsf(move.a.z);
	float y = fabsf(move.b.x) + fabsf(move.b.y) + fabsf(move.b.z);
	float z = fabsf(move.c.x) + fabsf(move.c.y) + fabsf(move.c.z);
	float offset = fabsf(move.d.x) + fabsf(move.d.y) + fabsf(move.d.z);
	float radius = Min(a.GetBound()->GetRadius(), b.GetBound()->GetRadius());
	return Max(x, Max(y, z)) * radius + offset;
}

// Returns the place of these two, or -1 - the first free place.
// 0x005935B0
int phContactMgr::SeekHeldContact(int idA, int idB, int index) const
{
	int i = index;
	for (;;) {
		int id = HeldContacts[i].IdA;
		if (id == 0)
			return -1 - i;
		if (id == idA && HeldContacts[i].IdB == idB)
			return i;
		i++;
		if (i >= MaxHeldContacts)
			i = 0;
	}
}

// 0x00593610
void phContactMgr::ClearHeldContactTable()
{
	phHeldContact *held = HeldContacts;
	for (int i = 0; i < MaxHeldContacts; i++, held++)
		held->IdA = held->IdB = 0;
}


// 0x005936D0
bool phContactMgr::AddHCEntry(int held, int contact)
{
	phHeldContact &entry = HeldContacts[held];
	if (entry.NumContacts >= phHeldContact::MaxContacts)
		return false;
	entry.Contacts[entry.NumContacts] = contact;
	if (Contacts[contact].Handle)
		return false;
	Contacts[contact].Handle = &entry.Contacts[entry.NumContacts];
	entry.NumContacts++;
	return true;
}

// 0x00593720
bool phContactMgr::HCContactGone(const phHeldContact *held) const
{
	for (int i = 0; i < held->NumContacts; i++) {
		if (held->Contacts[i] == phContact::NONE)
			return true;
	}
	return false;
}

// 0x00593750
void phContactMgr::HeldContactResize()
{
	int oldMax = MaxHeldContacts;
	phHeldContact *old = HeldContacts;
	MaxHeldContacts *= 2;
#line 853
	HeldContacts = NEW phHeldContact[MaxHeldContacts];
	ClearHeldContactTable();
	for (int i = 0; i < oldMax; i++) {
		if (old[i].IdA) {
			int hash = GetHeldContactHash(old[i].IdA, old[i].IdB);
			int index = -1 - SeekHeldContact(old[i].IdA, old[i].IdB, hash);
			phHeldContact &held = HeldContacts[index];
			held = old[i];
			held.Hash = hash;
			for (int j = 0; j < held.NumContacts; j++) {
				if (held.Contacts[j] != phContact::NONE)
					Contacts[held.Contacts[j]].Handle = &held.Contacts[j];
			}
		}
	}
	delete[] old;
	CurrentA.Set(0, 0);
	CurrentB.Set(0, 0);
}

// 0x00593840
bool phContactMgr::GetNextHeldContact(int held, int &position, int &contact, bool &isFlipped) const
{
	const phHeldContact &entry = HeldContacts[held];
	if (entry.NumContacts <= position)
		return false;
	contact = entry.Contacts[position];
	isFlipped = entry.IdB < entry.IdA;
	position++;
	return true;
}

// 0x00593890
void phContactMgr::RemoveContacts(const phCollider *collider, const phInst *inst)
{
	phContact *contact = Contacts;
	for (int i = 0; i < NumContacts;) {
		if (contact->Next != phContact::NONE && contact->State != phContact::NONE && contact->State != phContact::OLD
			&& ((collider == contact->A.Collider && inst == contact->A.Inst)
			|| (collider == contact->B.Collider && inst == contact->B.Inst))) {
			RemoveContact(i);
		} else {
			i++;
			contact++;
		}
	}
}

// UsesOversampleTime is compared as a number.
// 0x005938F0
float phContactMgr::GetCMSeconds() const
{
	return UsesOversampleTime != 0.0f ? OversampleSeconds : datTimeManager::GetSeconds();
}

// 0x00593920
float phContactMgr::GetCMInvSeconds() const
{
	return UsesOversampleTime != 0.0f ? InvOversampleSeconds : datTimeManager::GetInvSeconds();
}

// 0x00593950
void phContactMgr::SetCMOversampleTime(float seconds)
{
	OversampleSeconds = seconds;
	UsesOversampleTime = true;
	InvOversampleSeconds = 1.0f / seconds;
}

// 0x00593970
void phContactMgr::Reset()
{
	ClearContactList();
	ClearHeldContactTable();
	NumHeldContacts = 0;
	UsesOversampleTime = false;
	phContact::LastSeconds = 0.0f;
	phContact::Unknown6C9028 = 0;
}


// 0x00593990
void phContactMgr::CalcNextOverSamples()
{
	phContact *contact = Contacts;
	Vector3 velocityA;
	Vector3 velocityB;
	Vector3 velocity;
	Vector3 force;
	Matrix34 gradient;
	float unused;
	for (int i = 0; i < NumContacts; i++, contact++) {
		if (contact->Next != phContact::NONE && contact->State != phContact::NONE && contact->State != phContact::OLD) {
			contact->A.GetLocalVelocity(*contact, velocityA);
			contact->B.GetLocalVelocity(*contact, velocityB);
			velocity.Subtract(velocityA, velocityB);
			bool isFirst = contact->State == phContact::STARTED;
			if (!contact->CalcContactForce(0, 0, velocity, velocityA, velocityB, isFirst, force, gradient, &unused, GetCMSeconds(),
				GetCMInvSeconds())) {
				if (contact->Handle) {
					*contact->Handle = phContact::NONE;
					contact->Handle = 0;
				}
				contact->State = phContact::OLD;
			} else {
				contact->A.ApplyForce(force, *contact, gradient);
				force.Negate();
				contact->B.ApplyForce(force, *contact, gradient);
				contact->State = phContact::HELD;
			}
		}
	}
}

// 0x00593AF0
bool phContactMgr::CalcContact(const phImpact &impact, int index, const Vector3 &velocity, const Vector3 &velocityA,
	const Vector3 &velocityB, const Vector3 &, Vector3 &force, Matrix34 &gradient)
{
	const phImpactContact &point = impact.Contacts[index];
	int idA = (int)GetInstA(impact);
	int idB = (int)GetInstB(impact);
	int hash = CalcContactHash(point.Type, point.IndexA, point.IndexB, idA, idB);
	int number = SeekContact(hash, impact, index);
	phContact *contact;
	if (number < 0) {
		number = AllocNewContact(hash);
		contact = &Contacts[number];
		contact->Init(impact, index);
	} else {
		contact = &Contacts[number];
	}
	contact->Unknown54 = false;

	bool isHeld;
	phInst *instA = impact.GetInstA(-1);
	if (impact.ColliderA == CurrentA.Collider && instA == CurrentA.Inst && impact.ColliderB == CurrentB.Collider
		&& impact.InstB == CurrentB.Inst) {
		isHeld = true;
		AddHCEntry(CurrentHeldContact, number);
	} else {
		isHeld = false;
	}

	float unused;
	if (!contact->CalcContactForce(&impact, index, velocity, velocityA, velocityB, false, force, gradient, &unused, GetCMSeconds(),
		GetCMInvSeconds())) {
		if (isHeld)
			HeldContacts[CurrentHeldContact].MaxMoved = FLT_MAX;
		contact->State = phContact::NONE;
		return false;
	}
	if (contact->LastState != phContact::HELD && contact->LastState != phContact::STARTED) {
		contact->Unknown70 = 0.0f;
		contact->Unknown6C = 0.0f;
		contact->Unknown68 = 0.0f;
		contact->State = phContact::STARTED;
		if (impact.ColliderA && impact.ColliderA->InertialCS)
			impact.ColliderA->InertialCS->HasContacts = true;
		if (impact.ColliderB && impact.ColliderB->InertialCS)
			impact.ColliderB->InertialCS->HasContacts = true;
		return false;
	}
	contact->State = phContact::HELD;
	return true;
}


// 0x00593CA0
void phContactMgr::RemoveHeldContact(int index)
{
	phHeldContact *held = &HeldContacts[index];
	for (int i = 0; i < held->NumContacts; i++) {
		if (held->Contacts[i] != phContact::NONE)
			Contacts[held->Contacts[i]].Handle = 0;
	}
	held->IdA = 0;
	NumHeldContacts--;

	// Those that follow and could not have their own place move up.
	int empty = index;
	int i = index;
	for (;;) {
		i++;
		if (i >= MaxHeldContacts)
			i = 0;
		phHeldContact *next = &HeldContacts[i];
		if (!next->IdA)
			return;
		int hash = next->Hash;
		if (empty < i ? hash <= empty || i < hash : i < hash && hash <= empty) {
			phHeldContact *to = &HeldContacts[empty];
			*to = *next;
			for (int j = 0; j < to->NumContacts; j++) {
				if (next->Contacts[j] != phContact::NONE)
					Contacts[to->Contacts[j]].Handle = &to->Contacts[j];
			}
			next->IdA = 0;
			empty = i;
		}
	}
}

// 0x00593DA0
int phContactMgr::AddHeldContact(phContactObject a, phContactObject b)
{
	if (NumHeldContacts * 4 >= MaxHeldContacts)
		HeldContactResize();
	phContactObject first;
	phContactObject second;
	if ((int)a.GetInst() <= (int)b.GetInst()) {
		first = a;
		second = b;
	} else {
		first = b;
		second = a;
	}
	int idA = (int)first.GetInst();
	int idB = (int)second.GetInst();
	int hash = GetHeldContactHash(idA, idB);
	NumHeldContacts++;
	int index = -1 - SeekHeldContact(idA, idB, hash);
	phHeldContact *held = &HeldContacts[index];
	CurrentA = a;
	CurrentB = b;
	held->IdA = idA;
	held->IdB = idB;
	CurrentHeldContact = index;
	held->Relative.Set(second.GetMatrix());
	Matrix34 inverse;
	inverse.Set(first.GetMatrix());
	inverse.FastInverse();
	held->Relative.Dot(inverse);
	held->MaxMoved = 0.0f;
	held->Hash = hash;
	held->NumContacts = 0;
	return index;
}

// 0x00593F80
void phContactMgr::CalcHeldContact(int held, const int &contact, const Vector3 &velocity, const Vector3 &velocityA,
	const Vector3 &velocityB, Vector3 &force, Matrix34 &gradient)
{
	phContact *entry = &Contacts[contact];
	entry->Unknown54 = true;
	float unused;
	if (!entry->CalcContactForce(0, 0, velocity, velocityA, velocityB, false, force, gradient, &unused, GetCMSeconds(),
		GetCMInvSeconds())) {
		HeldContacts[held].MaxMoved = FLT_MAX;
		entry->State = phContact::STARTED;
		return;
	}
	entry->State = phContact::HELD;
}

// 0x00594010
void phContactMgr::CalcImpact(phImpact *impact, int index, const Vector3 &velocityA, const Vector3 &velocityB)
{
	phInst *instA = impact->GetInstA(-1);
	if (!instA)
		instA = impact->Contacts[index].Inst;
	if (!(instA->Archetype->TypeFlags & 0x80) || !(impact->InstB->Archetype->TypeFlags & 0x80))
		return;
	phImpactContact &contact = impact->Contacts[index];
	contact.IsForce = false;
	Vector3 velocity;
	impact->GetDisplacement(index, velocity);
	float depth = contact.Depth;
	velocity.Scale(datTimeManager::GetInvSeconds());
	if (contact.Depth >= BoundTolerance)
		contact.Depth = BoundTolerance;
	Vector3 force;
	if (CalcContact(*impact, index, velocity, velocityA, velocityB, force, force, impact->Gradient)) {
		contact.IsForce = true;
		contact.Impulse.Set(force);
	}
	contact.Depth = depth;
}

// 0x00594120
phContactMgr::phContactMgr()
{
	HashSize = 200;
	MaxContacts = 400;
#line 44
	Contacts = NEW phContact[MaxContacts];
	MaxHeldContacts = 30;
#line 47
	HeldContacts = NEW phHeldContact[MaxHeldContacts];
	Reset();
}

// 0x005941B0
void phContactMgr::CalcHeldContacts(phContactObject a, phContactObject b, int held)
{
	int position = 0;
	int number;
	bool isFlipped;
	while (GetNextHeldContact(held, position, number, isFlipped)) {
		phContact *contact = &Contacts[number];
		bool isOther = a.GetInst() != contact->InstA;
		Vector3 velocityA;
		Vector3 velocityB;
		a.GetLocalVelocity(*contact, velocityA);
		b.GetLocalVelocity(*contact, velocityB);
		Vector3 velocity;
		velocity.Subtract(velocityA, velocityB);
		Vector3 force;
		Matrix34 gradient;
		if (!isOther) {
			CalcHeldContact(held, number, velocity, velocityA, velocityB, force, gradient);
		} else {
			velocity.Negate();
			CalcHeldContact(held, number, velocity, velocityB, velocityA, force, gradient);
			force.Negate();
		}
		a.ApplyForce(force, *contact, gradient);
		force.Negate();
		b.ApplyForce(force, *contact, gradient);
	}
}

// 0x00594350
void phContactMgr::Update()
{
	int i;
	phHeldContact *held = HeldContacts;
	for (i = 0; i < MaxHeldContacts;) {
		if (held->IdA && (held->MaxMoved > ContactTolerance || held->NumContacts == 0 || HCContactGone(held))) {
			RemoveHeldContact(i);
		} else {
			i++;
			held++;
		}
	}
	held = HeldContacts;
	for (i = 0; i < MaxHeldContacts; i++, held++)
		held->MaxMoved = FLT_MAX;
	CurrentA.Set(0, 0);
	CurrentB.Set(0, 0);

	phContact *contact = Contacts;
	for (i = 0; i < NumContacts;) {
		if (contact->Next >= 0 && contact->State == phContact::OLD) {
			RemoveContact(i);
		} else {
			i++;
			contact++;
		}
	}
	contact = Contacts;
	for (i = 0; i < NumContacts; i++, contact++) {
		if (contact->Next >= 0) {
			contact->LastState = contact->State;
			contact->State = phContact::OLD;
		}
	}
	phContact::LastSeconds = GetCMSeconds();
}

// Whether the two objects have contacts that are still good. If they have moved too far these are removed.
// 0x00594440
bool phContactMgr::TestHeldContact(phContactObject a, phContactObject b, int &held)
{
	phContactObject first;
	phContactObject second;
	if ((int)a.GetInst() <= (int)b.GetInst()) {
		first = a;
		second = b;
	} else {
		first = b;
		second = a;
	}
	int idA = (int)first.GetInst();
	int idB = (int)second.GetInst();
	held = SeekHeldContact(idA, idB, GetHeldContactHash(idA, idB));
	if (held >= 0) {
		Matrix34 relative;
		relative.Set(second.GetMatrix());
		Matrix34 inverse;
		inverse.Set(first.GetMatrix());
		inverse.FastInverse();
		relative.Dot(inverse);
		relative.Subtract(HeldContacts[held].Relative);
		float moved = EstMaxMoved(relative, first, second);
		if (moved < ContactTolerance) {
			HeldContacts[held].MaxMoved = moved;
			return true;
		}
		RemoveHeldContact(held);
		held = -1;
	}
	return false;
}
