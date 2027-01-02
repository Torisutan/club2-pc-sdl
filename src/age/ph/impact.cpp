#include "ph/impact.h"
#include "ph/material.h"
#include "vector/mathutil.h"
#include "vector/sumorder.h"


// Our name. The mass that two objects act with when they collide. A mass of 0 stands for one that is without end.
// 0x00591DA0
float GetReducedMass(float mass1, float mass2)
{
	if (mass1 == 0.0f || mass2 == 0.0f)
		return 0.0f;
	float invMass = 1.0f / mass1 + 1.0f / mass2;
	if (invMass == 0.0f)
		return FLT_MAX;
	return 1.0f / invMass;
}

// The same for two objects, where 0 stands for one that does not move. Our name.
// 0x00591E00
float GetReducedMass(const phInertialCS *a, const phInertialCS *b)
{
	float massA;
	if (a)
		massA = a->GetMass();
	else
		massA = FLT_MAX;
	float massB;
	if (b)
		massB = b->GetMass();
	else
		massB = FLT_MAX;
	return GetReducedMass(massA, massB);
}

// 0x00591E50
phInst *phImpact::SetColliderA(phCollider *collider)
{
	ColliderA = collider;
	phInst *old = InstA;
	InstA = collider->Inst;
	SetBoundA(collider->Bound);
	MatrixA = ColliderA->Matrix;
	LastMatrixA.Set(ColliderA->LastMatrix);
	AreBothActive = ColliderB != 0;
	return old;
}

// 0x00591F10
phInst *phImpact::SetColliderB(phCollider *collider)
{
	ColliderB = collider;
	phInst *old = InstB;
	InstB = collider->Inst;
	SetBoundB(collider->Bound);
	MatrixB = ColliderB->Matrix;
	LastMatrixB.Set(ColliderB->LastMatrix);
	AreBothActive = ColliderA != 0;
	return old;
}

// 0x00591FD0
void phImpact::SetInstA(phInst *inst, phBound *bound)
{
	ColliderA = 0;
	InstA = inst;
	SetBoundA(bound);
	MatrixA = &InstA->Matrix;
	LastMatrixA.Set(InstA->GetMatrix());
}

// 0x00592080
void phImpact::SetInstB(phInst *inst, phBound *bound)
{
	ColliderB = 0;
	InstB = inst;
	SetBoundB(bound);
	MatrixB = &InstB->Matrix;
	LastMatrixB.Set(InstB->GetMatrix());
}

// 0x00592130
void phImpact::ReplaceCollider(const phCollider *collider, phInst *inst)
{
	if (ColliderA == collider) {
		InstA = inst;
		ColliderA = 0;
		SetBoundA(inst->Archetype->Bound);
		MatrixA = &inst->Matrix;
		LastMatrixA.Set(inst->GetMatrix());
	} else {
		InstB = inst;
		ColliderB = 0;
		SetBoundB(inst->Archetype->Bound);
		MatrixB = &inst->Matrix;
		LastMatrixB.Set(inst->GetMatrix());
	}
}

// 0x00592290
phBound *phImpact::GetBoundA(int index) const
{
	if (InstA)
		return BoundA;
	return Contacts[index].Inst->Archetype->Bound;
}

// 0x005922C0
phMaterial *phImpact::GetMaterialA(int index) const
{
	const phImpactContact &contact = Contacts[index];
	int element = contact.IndexA;
	phBound *bound = GetBoundA(index);
	if (bound->IsPolygonal(contact.PartA) && (contact.Type == phImpactContact::EDGE_EDGE || contact.Type == phImpactContact::POINT_FACE))
		return bound->GetPartMaterial(contact.PartA);
	return bound->GetMaterial(element, contact.PartA);
}

// 0x00592320
phMaterial *phImpact::GetMaterialB(int index) const
{
	const phImpactContact &contact = Contacts[index];
	int element = contact.IndexB;
	if (BoundB->IsPolygonal(contact.PartB) && (contact.Type == phImpactContact::EDGE_EDGE || contact.Type == phImpactContact::FACE_POINT))
		return BoundB->GetPartMaterial(contact.PartB);
	return BoundB->GetMaterial(element, contact.PartB);
}

// 0x00592380
void phImpact::SetContactInsts()
{
	for (int i = NumOldContacts; i < NumContacts; i++)
		Contacts[i].Inst = InstA;
	InstA = 0;
}

// 0x005923B0
float phImpact::GetMass() const
{
	if (!ColliderA)
		return ColliderB->InertialCS->GetMass();
	if (!ColliderB)
		return ColliderA->InertialCS->GetMass();
	return GetReducedMass(ColliderA->InertialCS, ColliderB->InertialCS);
}

// 0x005923F0
bool phImpact::FindContacts()
{
	if (AreBothActive) {
		ColliderA->GetLastMatrix(LastMatrixA, ColliderB);
		ColliderB->GetLastMatrix(LastMatrixB, ColliderA);
	}
	return BoundA->TestImpact(this);
}

// Rounds to a multiple of 0.05.
static inline float RoundMaterial(float value)
{
	return (int)((value + 0.025f) * 20.0f) * 0.05f;
}

// 0x00592440
void phImpact::SetMaterials()
{
	for (int i = 0; i < NumContacts; i++) {
		phMaterial *a = GetMaterialA(i);
		phMaterial *b = GetMaterialB(i);
		phMaterial *materialA = GetMaterialA(i);
		phMaterial *materialB = GetMaterialB(i);
		if (a) {
			materialA->SetFriction(RoundMaterial(a->GetFriction()));
			materialA->SetElasticity(RoundMaterial(a->GetElasticity()));
		}
		if (b) {
			materialB->SetElasticity(RoundMaterial(b->GetElasticity()));
			materialB->SetFriction(RoundMaterial(b->GetFriction()));
		}
		if (a && b) {
			Contacts[i].Friction = Max(b->GetFriction() * a->GetFriction(), 0.0f);
			Contacts[i].Elasticity = Min(b->GetElasticity() * a->GetElasticity(), 1.0f);
		} else {
			Contacts[i].Friction = 0.0f;
			Contacts[i].Elasticity = 0.0f;
		}
	}
}

// 0x005925D0
void phImpact::GetVelocities(int index, Vector3 &velocityA, Vector3 &velocityB) const
{
	if (ColliderA) {
		if (ColliderA->InertialCS)
			ColliderA->InertialCS->GetLocalVelocity(Contacts[index].PositionA, velocityA, Contacts[index].PartA);
		else
			velocityA.Zero();
	} else if (InstA) {
		InstA->GetLocalVelocity(Contacts[index].PositionA, velocityA);
	} else {
		velocityA.Zero();
	}

	if (ColliderB) {
		if (ColliderB->InertialCS)
			ColliderB->InertialCS->GetLocalVelocity(Contacts[index].PositionB, velocityB, Contacts[index].PartB);
		else
			velocityB.Zero();
	} else {
		InstB->GetLocalVelocity(Contacts[index].PositionB, velocityB);
	}
}

// 0x005926A0
void phImpact::GetDisplacement(int index, Vector3 &displacement) const
{
	if (ColliderA)
		ColliderA->FUN_00591b20(Contacts[index].PositionA, displacement, Contacts[index].PartA);
	else
		displacement.Zero();
	if (ColliderB) {
		Vector3 displacementB;
		ColliderB->FUN_00591b20(Contacts[index].PositionB, displacementB, Contacts[index].PartB);
		displacement.Subtract(displacementB);
	}
}

// How far an impact has to push each of the two apart.
// 0x00592730
void phImpact::ComputePushes(phImpactContact &contact, const Matrix34 &matrixA, const Matrix34 &matrixB) const
{
	float depth = contact.Depth - Tolerance;
	if (depth <= 0.0f) {
		contact.PushA.Zero();
		contact.PushB.Zero();
		return;
	}
	Vector3 moveA(contact.Normal);
	moveA.Dot3x3(matrixA);
	float moveA2 = moveA.Mag2();
	Vector3 moveB(contact.Normal);
	moveB.Dot3x3(matrixB);
	float moveB2 = Dot132(moveB, moveB);
	float shareA, shareB;
	if (moveA2 > moveB2) {
		shareA = 1.0f / (sqrtf(moveB2 / moveA2) + 1.0f);
		shareB = 1.0f - shareA;
	} else if (moveB2 > moveA2) {
		shareB = 1.0f / (sqrtf(moveA2 / moveB2) + 1.0f);
		shareA = 1.0f - shareB;
	} else {
		shareA = shareB = 0.5f;
	}
	contact.PushA.Scale(contact.Normal, shareA * depth);
	contact.PushB.Scale(contact.Normal, -(shareB * depth));
	// Nothing is pushed down if the other one can go up.
	bool isLimitedA = ColliderA && ColliderA->Inst && ColliderA->Inst->Archetype && (ColliderA->Inst->Archetype->TypeFlags & 0x40);
	bool isLimitedB = ColliderB && ColliderB->Inst && ColliderB->Inst->Archetype && (ColliderB->Inst->Archetype->TypeFlags & 0x40);
	if (contact.PushA.y < 0.0f && moveB2 > 0.0f) {
		if (isLimitedB)
			contact.PushB.y += Min(-contact.PushA.y, contact.PushB.y);
		else
			contact.PushB.y -= contact.PushA.y;
		contact.PushA.y = 0.0f;
	} else if (contact.PushB.y < 0.0f && moveA2 > 0.0f) {
		if (isLimitedA)
			contact.PushA.y += Min(-contact.PushB.y, contact.PushA.y);
		else
			contact.PushA.y -= contact.PushB.y;
		contact.PushB.y = 0.0f;
	}
}

// 0x005929D0
void phImpact::ApplyImpulses()
{
	for (int i = 0; i < NumContacts; i++) {
		phImpactContact &contact = Contacts[i];
		if (!contact.IsForce) {
			if (ColliderA)
				ColliderA->Impact(this, i, contact.Impulse, contact.PositionA, contact.PartA, &contact.PushA, ColliderB);
			if (ColliderB) {
				contact.Impulse.Negate();
				ColliderB->Impact(this, i, contact.Impulse, contact.PositionB, contact.PartB, &contact.PushB, ColliderA);
			}
		} else {
			if (ColliderA)
				ColliderA->ApplyContactForce(contact.Impulse, contact.PositionA, &Gradient, contact.PartA, &contact.PushA, ColliderB);
			if (ColliderB) {
				contact.Impulse.Negate();
				ColliderB->ApplyContactForce(contact.Impulse, contact.PositionB, &Gradient, contact.PartB, &contact.PushB, ColliderA);
			}
		}
	}
}

// 0x00592AE0
void phImpact::ScaleImpulse(phImpactContact &contact, float speed, float maxSpeed) const
{
	float scale;
	if (speed > -maxSpeed && speed < 0.0f && maxSpeed > 1e-6f)
		scale = 1.0f - contact.Elasticity / maxSpeed * speed;
	else
		scale = contact.Elasticity + 1.0f;
	contact.Impulse.Scale(scale);
}

// 0x00592B50
void phImpact::GetTurn(Vector3 &turn, const phCollider *collider) const
{
	const phInst *inst = collider->Inst;
	Vector3 sum;
	sum.Set(ORIGIN);
	bool isA = collider == ColliderA;
	for (int i = 0; i < NumContacts; i++) {
		Vector3 offset;
		if (isA)
			offset.Subtract(Contacts[i].PositionA, ColliderA->InertialCS->Matrix.d);
		else
			offset.Subtract(Contacts[i].PositionB, ColliderB->InertialCS->Matrix.d);
		Vector3 impulse;
		GetImpulse(i, inst, impulse);
		offset.Cross(impulse);
		sum.Add(offset);
	}
	turn.Set(sum);
}

// 0x00592C90
void phImpact::GetInvMassMatrix(int index, Matrix34 &matrix, int pushIndex) const
{
	bool same;
	if (pushIndex == -1 || pushIndex == index)
		same = true;
	else
		same = false;
	if (ColliderA) {
		if (same)
			ColliderA->GetInvMassMatrix(Contacts[index], matrix, true);
		else
			ColliderA->GetInvMassMatrix(Contacts[index], Contacts[pushIndex].PositionA, matrix, true);
	} else {
		matrix.Zero3x3();
	}
	if (ColliderB) {
		Matrix34 matrixB;
		if (same)
			ColliderB->GetInvMassMatrix(Contacts[index], matrixB, false);
		else
			ColliderB->GetInvMassMatrix(Contacts[index], Contacts[pushIndex].PositionB, matrixB, false);
		matrix.FUN_00606470(matrixB);
	}
}

// 0x00592D70
void phImpact::Init(phCollider *a, phCollider *b)
{
	Reset();
	if (a->Bound->Type >= b->Bound->Type) {
		SetColliderA(a);
		SetColliderB(b);
	} else {
		SetColliderA(b);
		SetColliderB(a);
	}
}

// 0x00592DC0
void phImpact::Init(phCollider *a, phInst *b, phBound *boundB)
{
	Reset();
	if (a->Bound->Type >= boundB->Type) {
		SetColliderA(a);
		SetInstB(b, boundB);
	} else {
		SetInstA(b, boundB);
		SetColliderB(a);
	}
}

// 0x00592E20
void phImpact::Init(phInst *a, phBound *boundA, phInst *b, phBound *boundB)
{
	Reset();
	if (boundA->Type >= boundB->Type) {
		SetInstA(a, boundA);
		SetInstB(b, boundB);
	} else {
		SetInstA(b, boundB);
		SetInstB(a, boundA);
	}
}

// 0x00592E80
void phImpact::SetCollider(phCollider *collider)
{
	if (!ColliderA)
		SetColliderA(collider);
	else
		SetColliderB(collider);
}

// 0x00592EA0
void phImpact::ReplaceInst(phCollider *collider, const phInst *inst)
{
	if (inst == InstA)
		SetColliderA(collider);
	else
		SetColliderB(collider);
}

// 0x00592ED0
void phImpact::LimitImpulse(int index, const Matrix34 &matrix, const Vector3 &velocity, float speed, float share, float maxSpeed)
{
	phImpactContact &contact = Contacts[index];
	float normalImpulse = contact.Impulse.Dot(contact.Normal);
	Vector3 normalPart(contact.Normal);
	normalPart.Scale(normalImpulse);
	Vector3 tangent(contact.Impulse);
	tangent.Subtract(normalPart);
	float tangent2 = tangent.Dot(tangent);
	float limit = normalImpulse * contact.Friction;
	if (tangent2 > limit * limit) {
		Vector3 direction(contact.Normal), result;
		direction.AddScaled(tangent, contact.Friction / sqrtf(tangent2));
		matrix.Transform3x3(direction, result);
		float change = result.Dot(contact.Normal);
		if (fabsf(change) >= 1e-5f)
			contact.Impulse.Scale(direction, -(velocity.Dot(contact.Normal) / change * share));
		else
			contact.Impulse.Zero();
	}
	ScaleImpulse(contact, speed, maxSpeed);
}

// 0x005C3560
void phImpact::FUN_005c3560()
{
}
