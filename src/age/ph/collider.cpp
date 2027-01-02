#include "ph/collider.h"
#include "data/timemgr.h"
#include "ph/sleep.h"
#include "ph/tolerance.h"
#include "vector/mathutil.h"
#include "vector/sumorder.h"


// Stands for no instance in PushInst and LastPushInst, where 0 is an instance that is not known.
#define NO_PUSH_INST ((const phInst *)-1)

static const float Gravity = -9.8f;

// 0x00591450
phCollider::phCollider()
{
	Inst = 0;
	Matrix = 0;
	LevelIndex = phInst::NoLevelIndex;
	Bound = 0;
	InertialCS = 0;
	Sleep = 0;
}

// 0x00591470
phCollider::~phCollider()
{
}

// 0x00591480
void phCollider::SetInst(phInst *inst)
{
	Inst = inst;
	if (inst && inst->Archetype)
		Bound = inst->Archetype->Bound;
	else
		Bound = 0;

	if (inst) {
		if (InertialCS) {
			InertialCS->SetMatrix(inst->Matrix);
			if (Bound) {
				if (!Bound->HasCentroid) {
					Matrix = &InertialCS->Matrix;
				} else {
					Matrix = &Inst->Matrix;
					Vector3 offset;
					Transform3x3InOrder<231, 123, 123>(offset, Bound->Centroid, Inst->Matrix);
					offset.Add(InertialCS->Matrix.d);
					InertialCS->Matrix.d.Set(offset);
				}
			} else {
				Matrix = &InertialCS->Matrix;
			}
		} else {
			Matrix = &inst->Matrix;
		}
	} else {
		Matrix = 0;
	}
}

// 0x00591550
void phCollider::InitInertia()
{
	phArchetype *archetype = Inst->Archetype;
	InertialCS->Init(archetype->GetMass(), archetype->GetInvMass(), archetype->GetAngInertia(), archetype->GetInvAngInertia());
}

// 0x00591590
void phCollider::Reset()
{
	ResetLast();
	if (Matrix && InertialCS && &InertialCS->Matrix != Matrix) {
		InertialCS->SetMatrix(*Matrix);
		if (Bound && Bound->HasCentroid) {
			Vector3 offset;
			offset.Set(Bound->Centroid);
			Transform3x3InOrder<231, 132, 132>(offset, offset, *Matrix);
			offset.Add(InertialCS->Matrix.d);
			InertialCS->Matrix.d.Set(offset);
		}
	}
	if (Sleep)
		Sleep->Restart();
}

// 0x00591630
void phCollider::ResetLast()
{
	if (Matrix)
		LastMatrix.Set(*Matrix);
	else if (Inst)
		LastMatrix.Set(Inst->Matrix);
	else
		LastMatrix.Identity();

	if (InertialCS) {
		LastVelocity.Set(InertialCS->Velocity);
		LastAngVelocity.Set(InertialCS->AngVelocity);
	} else {
		LastVelocity.Zero();
		LastAngVelocity.Zero();
	}
	IsSlow = false;
	IsOversampled = false;
	MaxPush2 = 0.0f;
	PushInst = 0;
	LastPushInst = 0;
	IsReset = true;
	MaxMove = FLT_MAX;
}

// 0x00591740
void phCollider::UpdateInst()
{
	if (InertialCS && Matrix != &InertialCS->Matrix) {
		Matrix->Set(InertialCS->Matrix);
		if (Bound && Bound->HasCentroid) {
			Vector3 offset;
			Transform3x3InOrder<231, 123, 123>(offset, Bound->Centroid, *Matrix);
			offset.Negate();
			Matrix->d.Add(offset);
		}
	}
}

// 0x005917C0
void phCollider::MoveByPush()
{
	if (InertialCS) {
		InertialCS->MoveICS();
		UpdateInst();
	}
}

// 0x005917E0
void phCollider::SaveLast()
{
	if (InertialCS) {
		LastVelocity.Set(InertialCS->Velocity);
		LastAngVelocity.Set(InertialCS->AngVelocity);
		InertialCS->MoveICS();
	}
	LastMatrix.Set(*Matrix);
	LastPushInst = PushInst;
	MaxPush2 = 0.0f;
	PushInst = 0;
	IsReset = false;
}

// 0x00591890
void phCollider::UpdateOversample(float seconds)
{
	if (!IsOversampled)
		SaveLast();
	if (InertialCS)
		InertialCS->UpdateOversample(seconds);
	IsOversampled = true;
}

// 0x005918C0
void phCollider::GetLastMatrix(Matrix34 &matrix, const phCollider *other) const
{
	if (!IsReset) {
		matrix.Set(LastMatrix);
		if (InertialCS && other->Inst == LastPushInst)
			matrix.d.Add(InertialCS->LastFramePush, matrix.d);
	} else {
		matrix.Set(*Matrix);
	}
}


// 0x005919A0
bool phCollider::ComputeMaxMove()
{
	Vector3 size(Max(Bound->Max.x, -Bound->Min.x), Max(Bound->Max.y, -Bound->Min.y), Max(Bound->Max.z, -Bound->Min.z));
	Vector3 velocity;
	velocity.Set(InertialCS->AngVelocity);
	velocity.Abs(velocity);
	MaxMove = (size.y + size.z) * velocity.x + (size.x + size.z) * velocity.y + (size.x + size.y) * velocity.z;
	InertialCS->GetFilteredVelocity(velocity);
	float speed2 = (velocity.x * velocity.x + velocity.y * velocity.y) + velocity.z * velocity.z;
	if (speed2 > 0.0f)
		MaxMove += sqrtf(speed2);
	MaxMove *= datTimeManager::GetSeconds();
	bool slow = MaxMove < ContactTolerance;
	IsSlow = slow;
	return slow;
}

// 0x00591AC0
void phCollider::GetSphere(Vector3 &center, float &radius) const
{
	Bound->GetWorldOffset(*Matrix, center);
	radius = Bound->GetRadius();
}

// 0x00591AF0
void phCollider::TakeInstVelocity()
{
	Vector3 velocity;
	Inst->GetLocalVelocity(Matrix->d, velocity);
	InertialCS->SetVelocity(velocity);
}

// 0x00591B20
void phCollider::GetLocalFilteredDisp(const Vector3 &position, Vector3 &displacement, int part) const
{
	if (InertialCS && !IsReset)
		InertialCS->GetLocalFilteredDisp(position, displacement, part);
	else
		displacement.Zero();
}

// 0x00591B50
void phCollider::GetInvMassMatrix(const phImpactContact &contact, Matrix34 &matrix, bool isA) const
{
	if (InertialCS)
		InertialCS->GetInvMassMatrix(contact, matrix, isA);
	else
		matrix.Zero();
}

// 0x00591B90
void phCollider::GetInvMassMatrix(const phImpactContact &contact, const Vector3 &pushPosition, Matrix34 &matrix, bool isA) const
{
	if (InertialCS)
		InertialCS->GetInvMassMatrix(contact, pushPosition, matrix, isA);
	else
		matrix.Zero();
}

// 0x00591BD0
void phCollider::SetMaxPush(const Vector3 &push, const phCollider *other)
{
	float push2 = push.Length2();
	if (push2 > MaxPush2) {
		MaxPush2 = push2;
		PushInst = other ? other->Inst : NO_PUSH_INST;
	}
}

// 0x00591C20
void phCollider::ApplyGravity()
{
	float gravity = Inst->Archetype->GetGravityScale() * Gravity;
	InertialCS->Force.y += gravity * InertialCS->Mass;
}

// 0x00591C50
void phCollider::ApplyForce(const Vector3 &force, const Vector3 &position, bool turn)
{
	if (InertialCS)
		InertialCS->ApplyForce(force, position, turn);
}

// 0x00591C60
void phCollider::ApplyImpulse(const Vector3 &impulse, const Vector3 &position, int part)
{
	if (InertialCS)
		InertialCS->ApplyImpulse(impulse, position, part);
}

// 0x00591C90
void phCollider::Init(phInst *inst, phInertialCS *inertialCS, phSleep *sleep)
{
	InertialCS = inertialCS;
	SetInst(inst);
	Sleep = sleep;
	phCollider::Reset();
}

// 0x00591CC0
void phCollider::UpdateICS()
{
	if (!IsOversampled)
		SaveLast();
	if (InertialCS)
		InertialCS->Update(datTimeManager::GetSeconds());
	IsOversampled = false;
}

// 0x00591CF0
void phCollider::Impact(const phImpact *impact, int contact, const Vector3 &impulse, const Vector3 &position, int part, const Vector3 *push,
	const phCollider *other)
{
	if (InertialCS)
		InertialCS->ApplyImpulse(impulse, position, part);
	if (push) {
		if (InertialCS)
			InertialCS->Push(*push, position, part);
		SetMaxPush(*push, other);
	}
}

// 0x00591D40
void phCollider::ApplyContactForce(const Vector3 &force, const Vector3 &position, const Matrix34 *gradient, int part, const Vector3 *push,
	const phCollider *other)
{
	if (InertialCS)
		InertialCS->ApplyContactForce(force, position, gradient, 0);
	if (push) {
		if (InertialCS)
			InertialCS->Push(*push, position, part);
		SetMaxPush(*push, other);
	}
}

// 0x00591D90
void phCollider::Update()
{
	UpdateICS();
	UpdateInst();
}
