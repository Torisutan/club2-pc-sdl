// The file name is ours: these functions of phImpact are in another place of the exe than those in impact.cpp.
#include "ph/impact.h"
#include "data/timemgr.h"
#include "ph/swap.h"
#include "ph/bound.h"
#include "vector/geometry.h"
#include "vector/mathutil.h"
#include "vector/sumorder.h"


// A bound that has another one for the impacts. We only know its type and this. All names are ours.
class phBoundHolder : public phBound {
public:
	virtual void UpdateBound();

	phBound *Bound;                      // +0x4C
};

// 0x0059FA40
void phImpact::UpdateTolerance()
{
	if (BoundA && BoundB)
		Tolerance = Min(BoundA->Tolerance, BoundB->Tolerance);
	else
		Tolerance = 0.0f;
}

// 0x0059FA90
phBound *phImpact::GetImpactBound(phBound *bound) const
{
	if (bound->Type == phBound::HOLDER) {
		phBoundHolder *holder = static_cast<phBoundHolder *>(bound);
		holder->UpdateBound();
		bound = holder->Bound;
	}
	if (bound->Type == phBound::COMPOSITE) {
		phBound *whole = static_cast<phBoundComposite *>(bound)->WholeBound;
		if (whole)
			return whole;
	}
	return bound;
}

// 0x0059FAC0
phCollider *phImpact::GetCollider(const phInst *inst) const
{
	if (inst == InstA)
		return ColliderA;
	if (inst == InstB)
		return ColliderB;
	return 0;
}

// 0x0059FAF0
phInst *phImpact::GetInstA(int index) const
{
	if (InstA)
		return InstA;
	if (index == -1)
		index = NumContacts - 1;
	return Contacts[index].Inst;
}

// 0x0059FB10
void phImpact::Reset()
{
	UseLastMatrices = false;
	HasImpulses = false;
	NumContacts = 0;
	NumOldContacts = 0;
	Tolerance = 0.0f;
	Gradient.Zero();
	AreBothActive = false;
	ColliderA = 0;
	ColliderB = 0;
	InstA = 0;
	InstB = 0;
	MatrixA = 0;
	MatrixB = 0;
	LastMatrixA.Identity();
	LastMatrixB.Identity();
	BoundA = 0;
	BoundB = 0;
}

// 0x0059FC40
void phImpact::StartContacts()
{
	NumOldContacts = NumContacts;
}

// 0x0059FC50
void phImpact::SetContact(phImpactContact *contact, const Vector3 &positionA, const Vector3 &positionB, const Vector3 &normal, float depth,
	int type, int indexA, int indexB, int partA, int partB) const
{
	contact->Type = type;
	contact->IndexA = indexA;
	contact->IndexB = indexB;
	contact->PartA = partA;
	contact->PartB = partB;
	contact->Depth = depth;
	contact->PositionA.Set(positionA);
	contact->PositionB.Set(positionB);
	contact->Normal.Set(normal);
}

// 0x0059FCC0
bool phImpact::IsFull() const
{
	return NumContacts == MaxContacts;
}

// Whether the new contact can stay. Contact index goes away if the new one is behind it in the same way as the other way round.
// 0x0059FCD0
bool phImpact::ReplaceContact(const phImpactContact *contact, int index)
{
	if (!IsPointBehindPlane(contact->PositionA, Contacts[index].PositionA, Contacts[index].Normal, 1e-6f))
		return true;
	if (!IsPointBehindPlane(Contacts[index].PositionA, contact->PositionA, contact->Normal, 1e-6f))
		return false;
	if (Contacts[index].PartA > contact->PartA || (Contacts[index].PartA == contact->PartA && Contacts[index].Depth >= contact->Depth))
		return false;
	NumContacts--;
	for (int i = index; i < NumContacts; i++)
		Contacts[i] = Contacts[i + 1];
	return true;
}

// 0x0059FD80
void phImpact::GetImpulse(int index, const phInst *inst, Vector3 &impulse) const
{
	if (inst == InstA)
		impulse.Set(Contacts[index].Impulse);
	else if (inst == InstB)
		impulse.Negate(Contacts[index].Impulse);
	else if (inst == Contacts[index].Inst)
		impulse.Set(Contacts[index].Impulse);
	else
		impulse.Zero();
	if (Contacts[index].IsForce)
		impulse.Scale(datTimeManager::GetSeconds());
}

// 0x0059FE40
void phImpact::GetNormal(int index, Vector3 &normal, const phInst *inst) const
{
	if (!inst || inst == InstA)
		normal.Set(Contacts[index].Normal);
	else if (inst == InstB)
		normal.Negate(Contacts[index].Normal);
	else if (inst == Contacts[index].Inst)
		normal.Set(Contacts[index].Normal);
	else
		normal.Zero();
}

// 0x0059FEF0
void phImpact::GetPushA(Vector3 &push) const
{
	push.Zero();
	for (int i = 0; i < NumContacts; i++)
		push.AddMissing(Contacts[i].PushA);
}

// 0x0059FF30
void phImpact::GetPushB(Vector3 &push) const
{
	push.Zero();
	for (int i = 0; i < NumContacts; i++)
		push.AddMissing(Contacts[i].PushB);
}

// 0x0059FF70
void phImpact::GetAveragePosition(Vector3 &position) const
{
	position.Zero();
	for (int i = 0; i < NumContacts; i++) {
		position.Add(Contacts[i].PositionA);
		position.Add(Contacts[i].PositionB);
	}
	position.Scale(1.0f / (2.0f * NumContacts));
}

// 0x0059FFF0
void phImpact::GetNormal(Vector3 &normal, const phInst *inst, bool skipForces) const
{
	normal.Zero();
	for (int i = 0; i < NumContacts; i++) {
		if (!skipForces || !Contacts[i].IsForce) {
			Vector3 contactNormal;
			GetNormal(i, contactNormal, inst);
			normal.Add(contactNormal);
		}
	}
	if (normal.Mag2() > 1e-6f)
		normal.Normalize();
	else
		normal.Set(0.0f, 1.0f, 0.0f);
}


// 0x005A00E0
void phImpact::RemoveOpposite(const Vector3 &direction)
{
	int count = NumOldContacts;
	if (NumContacts - count < 2)
		return;
	int i;
	for (int best = count; best < NumContacts; best++) {
		const Vector3 &normal = Contacts[best].Normal;
		if (((normal.z * direction.z + normal.x * direction.x) + normal.y * direction.y) * 1.5f > Contacts[best].Depth) {
			for (; count < best; count++) {
				if (((normal.x * Contacts[count].Normal.x + normal.z * Contacts[count].Normal.z) + normal.y * Contacts[count].Normal.y) < -1e-6f && ((direction.x * Contacts[count].Normal.x + direction.z * Contacts[count].Normal.z) + direction.y * Contacts[count].Normal.y) < 0.0f) {
					for (int j = count + 1; j < best; j++) {
						if (((normal.x * Contacts[j].Normal.x + normal.z * Contacts[j].Normal.z) + normal.y * Contacts[j].Normal.y) >= -1e-6f) {
							Contacts[count] = Contacts[j];
							count = j;
						}
					}
					if (count < best)
						Contacts[count] = Contacts[best];
					break;
				}
			}
			count++;
			for (i = best + 1; i < NumContacts; i++) {
				if (((direction.x * Contacts[i].Normal.x + direction.y * Contacts[i].Normal.y) + direction.z * Contacts[i].Normal.z) > 0.0f || ((normal.x * Contacts[i].Normal.x + normal.z * Contacts[i].Normal.z) + normal.y * Contacts[i].Normal.y) >= -1e-6f) {
					if (count != i)
						Contacts[count] = Contacts[i];
					count++;
				}
			}
			NumContacts = count;
			return;
		}
	}
}

// 0x005A04C0
int phImpact::FindContact(const phImpactContact *contact) const
{
	for (int i = NumOldContacts; i < NumContacts; i++) {
		if (contact->Type == Contacts[i].Type && contact->IndexA == Contacts[i].IndexA && contact->IndexB == Contacts[i].IndexB)
			return i;
	}
	return -1;
}

// The functions that look for redundant contacts have this written out.
// 0x005A0510
void phImpact::RemoveContact(int index)
{
	NumContacts--;
	for (int i = index; i < NumContacts; i++)
		Contacts[i] = Contacts[i + 1];
}

// 0x005A0550
Vector3 phImpact::GetTotalImpulse(const phInst *inst) const
{
	Vector3 total;
	total.Zero();
	for (int i = 0; i < NumContacts; i++) {
		Vector3 impulse;
		GetImpulse(i, inst, impulse);
		total.Add(impulse);
	}
	return total;
}

// 0x005A06D0
void phImpact::SetBoundA(phBound *bound)
{
	BoundA = bound;
	UpdateTolerance();
	BoundA = GetImpactBound(BoundA);
}

// 0x005A0700
void phImpact::SetBoundB(phBound *bound)
{
	BoundB = bound;
	UpdateTolerance();
	BoundB = GetImpactBound(BoundB);
}

// 0x005A0730
bool phImpact::SortBounds()
{
	if (BoundA->Type < BoundB->Type) {
		Swap(BoundA, BoundB);
		Swap(MatrixA, MatrixB);
		Swap(LastMatrixA, LastMatrixB);
		Swap(ColliderA, ColliderB);
		Swap(InstA, InstB);
		return true;
	}
	return false;
}

// 0x005A07B0
void phImpact::Flip(int first)
{
	Swap(BoundA, BoundB);
	Swap(MatrixA, MatrixB);
	Swap(LastMatrixA, LastMatrixB);
	Swap(ColliderA, ColliderB);
	Swap(InstA, InstB);
	for (int i = first; i < NumContacts; i++) {
		Contacts[i].Normal.Negate();
		Swap(Contacts[i].IndexA, Contacts[i].IndexB);
		Swap(Contacts[i].PartA, Contacts[i].PartB);
		Swap(Contacts[i].PositionA, Contacts[i].PositionB);
		Contacts[i].Type = (3 - Contacts[i].Type) % 3;
		if (HasImpulses) {
			Contacts[i].Impulse.Negate();
			Swap(Contacts[i].PushA, Contacts[i].PushB);
		}
	}
}

// 0x005A08D0
bool phImpact::ContactAdded()
{
	NumContacts++;
	return IsFull();
}

// 0x005A08E0
bool phImpact::RemoveRedundant(const phImpactContact *contact)
{
	int i;
	for (i = NumOldContacts; i < NumContacts; i++) {
		if ((BoundA->Type != phBound::HOTDOG || contact->IndexA == Contacts[i].IndexA)
			&& (BoundB->Type != phBound::HOTDOG || contact->IndexB == Contacts[i].IndexB)) {
			if (!ReplaceContact(contact, i))
				return false;
		}
	}
	for (i = NumOldContacts; i < NumContacts; i++) {
		if ((BoundA->Type != phBound::HOTDOG || contact->IndexA == Contacts[i].IndexA)
			&& (BoundB->Type != phBound::HOTDOG || contact->IndexB == Contacts[i].IndexB)) {
			if (IsPointBehindPlane(Contacts[i].PositionA, contact->PositionA, contact->Normal, 1e-6f)) {
				NumContacts--;
				for (int j = i; j < NumContacts; j++)
					Contacts[j] = Contacts[j + 1];
				i--;
			}
		}
	}
	return true;
}

// Only looks at the contacts on the same side of a plane.
// 0x005A0A70
bool phImpact::RemoveRedundant(const phImpactContact *contact, const Vector3 &position, const Vector3 &normal)
{
	Vector3 offset(contact->PositionA);
	offset.Subtract(position);
	float side = Dot132(offset, normal);
	int i;
	for (i = NumOldContacts; i < NumContacts; i++) {
		offset.Subtract(Contacts[i].PositionA, position);
		if (Dot132(offset, normal) * side <= 0.0f)
			continue;
		if (!ReplaceContact(contact, i))
			return false;
	}
	for (i = NumOldContacts; i < NumContacts; i++) {
		offset.Subtract(Contacts[i].PositionA, position);
		if (Dot132(offset, normal) * side <= 0.0f)
			continue;
		if (IsPointBehindPlane(Contacts[i].PositionA, contact->PositionA, contact->Normal, 1e-6f)) {
			NumContacts--;
			for (int j = i; j < NumContacts; j++)
				Contacts[j] = Contacts[j + 1];
			i--;
		}
	}
	return true;
}

// 0x005A0C10
bool phImpact::AddContact(const Vector3 &positionA, const Vector3 &positionB, const Vector3 &normal, float depth, int type, int indexA,
	int indexB)
{
	SetContact(&Contacts[NumContacts], positionA, positionB, normal, depth, type, indexA, indexB, -1, -1);
	return ContactAdded();
}

// 0x005A0C60
bool phImpact::AddForceContact(const Vector3 &positionA, const Vector3 &positionB, const Vector3 &normal, float depth, int type, int indexA,
	int indexB, const Vector3 &impulse, bool isForce)
{
	phImpactContact *contact = &Contacts[NumContacts];
	SetContact(contact, positionA, positionB, normal, depth, type, indexA, indexB, -1, -1);
	contact->Impulse.Set(impulse);
	contact->IsForce = isForce;
	contact->PushA.Zero();
	contact->PushB.Zero();
	return ContactAdded();
}

// 0x005A0CE0
bool phImpact::AddContact(int part, int redundancy, const Vector3 &positionA, const Vector3 &positionB, const Vector3 &normal, float depth,
	int type, int indexA, int indexB, bool isLocal, const Vector3 &position, const Vector3 &direction)
{
	phImpactContact *contact = &Contacts[NumContacts];
	SetContact(contact, positionA, positionB, normal, depth, type, indexA, indexB, part, -1);
	int found = FindContact(contact);
	if (part == 0 && found >= 0)
		return false;
	Vector3 worldPosition(position);
	Vector3 worldDirection(direction);
	if (isLocal) {
		Transform3x3InOrder<231, 123, 123>(contact->Normal, contact->Normal, *MatrixA);
		TransformInOrder<231, 123, 123>(contact->PositionA, contact->PositionA, *MatrixA);
		TransformInOrder<231, 123, 123>(contact->PositionB, contact->PositionB, *MatrixA);
		if (NumContacts > 0 && redundancy == 2) {
			TransformInOrder<231, 123, 123>(worldPosition, position, *MatrixA);
			Transform3x3InOrder<231, 123, 123>(worldDirection, direction, *MatrixA);
		}
	}
	if (part == 1 && found >= 0) {
		Contacts[found] = *contact;
		return false;
	}
	if (NumContacts > 0 && ((redundancy == 1 && !RemoveRedundant(contact))
		|| (redundancy == 2 && !RemoveRedundant(contact, worldPosition, worldDirection))))
		return false;
	if (contact != &Contacts[NumContacts])
		Contacts[NumContacts] = *contact;
	return ContactAdded();
}
