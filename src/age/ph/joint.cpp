#include "ph/joint.h"
#include "data/timemgr.h"
#include "vector/sumorder.h"


// 0x00599620
phJoint::phJoint()
{
	Offset1.Zero();
	Offset2.Zero();
	ICS1 = 0;
	ICS2 = 0;
	PremultipliedOffset.Zero();
	PremultipliedOffset1.Zero();
	InvMassMatrix.Identity();
}

// 0x00599680
void phJoint::Reset()
{
	InvMassMatrix.Identity();
	PremultipliedOffset.Set(PremultipliedOffset1);
}


// 0x00599A10
void phJoint::Init(phJointedInertialCS *ics1, phJointedInertialCS *ics2, const Vector3 &offset1, const Vector3 &offset2)
{
	ICS1 = ics1;
	ICS2 = ics2;
	ICS1->Joint = this;
	ICS2->Joint = this;
	Offset1.Set(offset1);
	Offset2.Set(offset2);
	TransformInOrder<231, 123, 123>(PremultipliedOffset1, Offset1, ICS1->GetMatrix());
	Reset();
}

// 0x005D6AB0
void phJoint::ComputeInvMassMatrix(const phInertialCS *ics, Matrix34 &matrix, const Vector3 &position) const
{
}

// 0x00599AC0
void phJoint::ComputeInvMassMatrix()
{
	TransformInOrder<231, 123, 123>(PremultipliedOffset, Offset1, ICS1->GetMatrix());
	ICS2->GetJointedInvMassMatrix(PremultipliedOffset, InvMassMatrix);
	Matrix34 matrix;
	ICS1->GetJointedInvMassMatrix(PremultipliedOffset, matrix);
	InvMassMatrix.Add(matrix);
	InvMassMatrix.Inverse();
	InvMassMatrix.Transpose();
}

// 0x005996C0
void phJoint::ComputeJointForce()
{
	Vector3 velocity1, velocity2;
	ICS1->GetLocalVelocity(PremultipliedOffset, velocity1, 0);
	ICS2->GetLocalVelocity(PremultipliedOffset, velocity2, 0);
	velocity2.Subtract(velocity1);

	Vector3 acceleration1, acceleration2;
	ICS1->GetLocalAcceleration(PremultipliedOffset, acceleration1);
	ICS2->GetLocalAcceleration(PremultipliedOffset, acceleration2);
	acceleration2.Subtract(acceleration1);
	acceleration2.AddScaled(velocity2, datTimeManager::GetInvSeconds());

	Vector3 force;
	force.Dot3x3(acceleration2, InvMassMatrix);
	ICS1->ApplyForce(force, PremultipliedOffset, true);
	force.Negate();
	ICS2->ApplyForce(force, PremultipliedOffset, true);
}

// 0x00599820
void phJoint::ComputeJointPush()
{
	Vector3 offset;
	const Matrix34 &matrix = ICS2->GetMatrix();
	TransformInOrder<231, 132, 132>(offset, Offset2, matrix);
	offset.Subtract(PremultipliedOffset);
	if (offset.IsNonZero()) {
		float mass = ICS1->GetMass();
		float invMass = 1.0f / (mass + ICS2->GetMass());
		Vector3 push;
		push.Scale(offset, mass * invMass);
		ICS1->Push(push, Vector3(0.0f, 0.0f, 0.0f), -1);
		push.Negate(offset);
		push.Scale(mass * invMass);
		ICS2->Push(push, Vector3(0.0f, 0.0f, 0.0f), -1);
	}
}

// 0x005999A0
phJointedInertialCS::phJointedInertialCS()
{
	Joint = 0;
}

// 0x005999C0
void phJointedInertialCS::GetJointedInvMassMatrix(const Vector3 &position, Matrix34 &matrix) const
{
	if (Joint && !Joint->IsBroken())
		Joint->ComputeInvMassMatrix(this, matrix, position);
	else
		phInertialCS::GetInvMassMatrix(position, matrix, true);
}
