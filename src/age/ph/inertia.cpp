// The file name is that of the Midtown Madness 2 linker map (inertia.obj), and so are most of the functions; see collider.h.
#include "data/random.h"
#include "data/timemgr.h"
#include "ph/impact.h"
#include "ph/mathinertia.h"
#include "vector/mathutil.h"
#include "vector/sumorder.h"
#include "vector/wide.h"
#include "ph/collider.h"


// Shared with mcRaceState::SetState, which also only calls slot 3.
// 0x0053DEF0
void phInertialCS::Reset()
{
	Zero();
}

// 0x00594720
phInertialCS::~phInertialCS()
{
}

// 0x00594730
void phInertialCS::Zero()
{
	Matrix.Identity();
	Freeze();
	LastFramePush.Zero();
}

// 0x00594780
void phInertialCS::ZeroForces()
{
	Force.Zero();
	Torque.Zero();
	ContactForce.Zero();
	ContactTorque.Zero();
	HasContacts = false;
	Impulse.Zero();
	AngImpulse.Zero();
	LastFramePush = FramePush;
	LastFramePush.Add(LastPush);
	FramePush.Zero();
	LastPush.Zero();
	LastTurn.Zero();
	UsesGradients = 0;
	ForceGradient.Zero();
	TorqueGradient.Zero();
	AngTorqueGradient.Zero();
	OversampleTime = 0.0f;
	NumUpdates = 0;
}

// 0x00594960
void phInertialCS::Init(float mass, float x, float y, float z)
{
	Mass = mass;
	InvMass = mass > 0.0f ? 1.0f / mass : FLT_MAX;
	AngInertia.Set(x, y, z);
	LimitAngInertia(AngInertia);
	InvAngInertia.x = AngInertia.x > 1e-12f ? 1.0f / AngInertia.x : FLT_MAX;
	InvAngInertia.y = AngInertia.y > 1e-12f ? 1.0f / AngInertia.y : FLT_MAX;
	InvAngInertia.z = AngInertia.z > 1e-12f ? 1.0f / AngInertia.z : FLT_MAX;
}

// 0x00594A30
void phInertialCS::Init(float mass, float invMass, const Vector3 &angInertia, const Vector3 &invAngInertia)
{
	Mass = mass;
	InvMass = invMass;
	AngInertia = angInertia;
	InvAngInertia = invAngInertia;
}

// 0x00594A80
void phInertialCS::InitBoxMass(float mass, float x, float y, float z)
{
	float x2 = x * x;
	float y2 = y * y;
	float z2 = z * z;
	Init(mass, (y2 + z2) * mass * (1.0f / 12.0f), (x2 + z2) * mass * (1.0f / 12.0f), (x2 + y2) * mass * (1.0f / 12.0f));
}

// 0x00594AE0
void phInertialCS::Rotate(const Vector3 &turn)
{
	float mag2 = turn.Length2();
	if (mag2 != 0.0f) {
		float mag = sqrtf(mag2);
		Vector3 axis;
		axis.Scale(turn, 1.0f / mag);
		Matrix.RotateUnitAxis(axis, mag);
	}
}

// 0x00594B60
void phInertialCS::GetForce(float invSeconds, Vector3 &force) const
{
	force.Set(Force);
	if (invSeconds > 0.0f)
		force.AddScaled(Impulse, invSeconds);
}

// 0x00594BC0
void phInertialCS::GetTorque(float invSeconds, Vector3 &torque) const
{
	torque.Set(Torque);
	if (invSeconds > 0.0f)
		torque.AddScaled(AngImpulse, invSeconds);
}

// 0x00594C20
void phInertialCS::GetImpulse(float seconds, Vector3 &impulse) const
{
	impulse.Set(Force);
	impulse.Add(ContactForce);
	impulse.Scale(seconds);
	impulse.Add(Impulse);
}

// 0x00594CB0
void phInertialCS::Update(float seconds)
{
	seconds -= OversampleTime;
	if (seconds > 0.0f) {
		Force.Add(ContactForce);
		Torque.Add(ContactTorque);
		UpdateSample(seconds);
	}
	ContactForce.Zero();
	ContactTorque.Zero();
	OversampleTime = 0.0f;
	HasContacts = false;
	LastFramePush = FramePush;
	FramePush.Zero();
}

// 0x00594DB0
void phInertialCS::UpdateOversample(float seconds)
{
	Vector3 force(Force);
	Vector3 torque(Torque);
	Force.Add(ContactForce);
	Torque.Add(ContactTorque);
	UpdateSample(seconds);
	Force = force;
	Torque = torque;
	ContactForce.Zero();
	ContactTorque.Zero();
	HasContacts = false;
	OversampleTime += seconds;
}

// 0x00594EF0
void phInertialCS::MoveICS()
{
	Matrix.d.Add(LastPush);
	FramePush.Add(LastPush);
	LastPush.Zero();
}

// 0x00594F60
void phInertialCS::FixMatrix()
{
	Vector3 zero(0.0f, 0.0f, 0.0f);
	if (!(Matrix.a == zero) && !(Matrix.b == zero) && !(Matrix.c == zero)) {
		Matrix.b.Normalize();
		Matrix.c.Cross(Matrix.a, Matrix.b);
		Matrix.c.Normalize();
		Matrix.a.Cross(Matrix.b, Matrix.c);
	} else {
		Matrix.Identity3x3();
	}
	NumUpdates = (int)(Random.frand() * 256.0f);
}

// 0x00595090
void phInertialCS::ApplyImpulse(const Vector3 &impulse, const Vector3 &position, int part)
{
	Impulse.Add(impulse);
	Vector3 turn;
	turn.Set(position);
	turn.Subtract(Matrix.d);
	turn.Cross(impulse);
	AngImpulse.Add(turn);
}

// 0x00595150
void phInertialCS::ApplyContactForce(const Vector3 &force, const Vector3 &position, const Matrix34 *gradient, const Vector3 *offset)
{
	UsesGradients = 1;
	ContactForce.Add(force);
	Vector3 local;
	if (!offset) {
		local.Subtract(position, Matrix.d);
		offset = &local;
	}
	Vector3 torque;
	torque.Cross(*offset, force);
	ContactTorque.Add(torque);
	HasContacts = true;
	ForceGradient.Add(*gradient);
	Matrix34 matrix;
	matrix.a.Set(0.0f, -offset->z, offset->y);
	matrix.b.Set(offset->z, 0.0f, -offset->x);
	matrix.c.Set(-offset->y, offset->x, 0.0f);
	matrix.Dot3x3(*gradient);
	TorqueGradient.FUN_00606470(matrix);
	matrix.Dot3x3CrossProdTranspose(*offset);
	AngTorqueGradient.FUN_00606470(matrix);
}

// 0x005952B0
void phInertialCS::ApplyCenterForce(const Vector3 &force, const Vector3 &position)
{
	Force.Add(force);
}

// 0x005952F0
void phInertialCS::Push(const Vector3 &push, const Vector3 &position, int part)
{
	LastPush.FUN_00609b80(push);
}

// 0x00595310
void phInertialCS::GetInertiaMatrix(Matrix34 &matrix) const
{
	const Matrix34 &m = Matrix;
	matrix.a.Set(AngInertia.x * m.a.x, AngInertia.y * m.b.x, AngInertia.z * m.c.x);
	matrix.b.Set(AngInertia.x * m.a.y, AngInertia.y * m.b.y, AngInertia.z * m.c.y);
	matrix.c.Set(AngInertia.x * m.a.z, AngInertia.y * m.b.z, AngInertia.z * m.c.z);
	matrix.d.Zero();
	matrix.Dot3x3(m);
}

// 0x00595380
void phInertialCS::GetInverseInertiaMatrix(Matrix34 &matrix) const
{
	Matrix34 transposed(Matrix);
	Matrix34 scaled;
	scaled.a.Scale(transposed.a, InvAngInertia.x);
	scaled.b.Scale(transposed.b, InvAngInertia.y);
	scaled.c.Scale(transposed.c, InvAngInertia.z);
	transposed.Transpose();
	matrix.Dot3x3(transposed, scaled);
}

// 0x00595470
void phInertialCS::GetInvMassMatrix(const Vector3 &position, Matrix34 &matrix, bool isA) const
{
	Vector3 offset(position);
	offset.Subtract(Matrix.d);
	Matrix34 turned(Matrix);
	turned.Dot3x3CrossProdMtx(offset);
	Matrix34 scaled;
	scaled.a.Scale(turned.a, InvAngInertia.x);
	scaled.b.Scale(turned.b, InvAngInertia.y);
	scaled.c.Scale(turned.c, InvAngInertia.z);
	turned.Transpose();
	matrix.Dot3x3(turned, scaled);
	matrix.a.x += InvMass;
	matrix.b.y += InvMass;
	matrix.c.z += InvMass;
	matrix.d.Zero();
}

// 0x005955C0
void phInertialCS::GetInvMassMatrix(const phImpactContact &contact, Matrix34 &matrix, bool isA) const
{
	if (isA)
		GetInvMassMatrix(contact.PositionA, matrix, isA);
	else
		GetInvMassMatrix(contact.PositionB, matrix, isA);
}

// 0x00595600
void phInertialCS::GetInvMassMatrix(const phImpactContact &contact, const Vector3 &pushPosition, Matrix34 &matrix, bool isA) const
{
	Vector3 offset(pushPosition);
	offset.Subtract(Matrix.d);
	Matrix34 turned(Matrix);
	turned.Dot3x3CrossProdMtx(offset);
	Matrix34 scaled;
	scaled.a.Scale(turned.a, InvAngInertia.x);
	scaled.b.Scale(turned.b, InvAngInertia.y);
	scaled.c.Scale(turned.c, InvAngInertia.z);
	if (isA)
		offset.Set(contact.PositionA);
	else
		offset.Set(contact.PositionB);
	offset.Subtract(Matrix.d);
	turned.Set(Matrix);
	turned.Dot3x3CrossProdMtx(offset);
	turned.Transpose();
	matrix.Dot3x3(turned, scaled);
	matrix.a.x += InvMass;
	matrix.b.y += InvMass;
	matrix.c.z += InvMass;
	matrix.d.Zero();
}

// 0x00595800
float phInertialCS::GetStoppingImpulse(const Vector3 &normal, float speed, const Vector3 &position)
{
	if (speed >= 0.0f)
		return 0.0f;
	Matrix34 matrix;
	GetInvMassMatrix(position, matrix, true);
	Vector3 change;
	Transform3x3InOrder<231, 123, 123>(change, normal, matrix);
	return speed * (-1.0f / change.Dot(normal));
}

// 0x005958A0
void phInertialCS::GetLocalVelocity(const Vector3 &position, Vector3 &velocity, int part)
{
	velocity.Subtract(position, Matrix.d);
	const Vector3 &w = AngVelocity;
	float y = w.z * velocity.x - w.x * velocity.z;
	float z = w.x * velocity.y - w.y * velocity.x;
	velocity.x = w.y * velocity.z - w.z * velocity.y;
	velocity.y = y;
	velocity.z = z;
	velocity.Add(Velocity);
}

// 0x00595930
void phInertialCS::GetLocalFilteredVelocity(const Vector3 &position, Vector3 &velocity)
{
	GetLocalVelocity(position, velocity, 0);
	velocity.AddScaled(LastFramePush, datTimeManager::GetInvSeconds());
}

// 0x00595980
void phInertialCS::SetVelocity(const Vector3 &velocity)
{
	Velocity = velocity;
	Momentum = velocity * Mass;
}

// 0x005959E0
void phInertialCS::SetAngVelocity(const Vector3 &velocity)
{
	AngVelocity.Set(velocity);
	Matrix34 inertia;
	GetInertiaMatrix(inertia);
	AngMomentum.Dot3x3(AngVelocity, inertia);
}

// 0x00595A90
void phInertialCS::GetLocalFilteredVelocity2(const Vector3 &position, Vector3 &velocity)
{
	GetLocalVelocity(position, velocity, 0);
	float push2 = LastFramePush.Dot(LastFramePush);
	if (push2 > 0.0001f) {
		float dot = LastFramePush.Dot(velocity);
		if (dot < 0.0f) {
			float invSeconds = datTimeManager::GetInvSeconds();
			float speed = invSeconds * dot;
			float speed2 = invSeconds * invSeconds * push2;
			if (!(-speed > speed2))
				invSeconds *= speed * (-1.0f / speed2);
			velocity.AddScaled(LastFramePush, invSeconds);
		}
	}
}

// 0x00595B70
void phInertialCS::GetLocalFilteredDisp(const Vector3 &position, Vector3 &displacement, int part)
{
	GetLocalVelocity(position, displacement, part);
	displacement.Scale(datTimeManager::GetSeconds());
	displacement.Add(LastFramePush);
}

// 0x00595BE0
void phInertialCS::GetFilteredVelocity(Vector3 &velocity) const
{
	velocity = Velocity;
	velocity.AddScaled(LastFramePush, datTimeManager::GetInvSeconds());
}


// 0x00595C40
void phInertialCS::GetLocalAcceleration(const Vector3 &position, Vector3 &acceleration)
{
	Vector3 offset;
	offset.Subtract(position, Matrix.d);
	const Vector3 &w = AngVelocity;
	acceleration.Cross(w, offset);
	float y = w.z * acceleration.x - w.x * acceleration.z;
	float z = w.x * acceleration.y - w.y * acceleration.x;
	acceleration.x = w.y * acceleration.z - w.z * acceleration.y;
	acceleration.y = y;
	acceleration.z = z;
	acceleration.AddScaled(Force, InvMass);

	Vector3 torque;
	torque.Cross(AngMomentum, w);
	torque.Add(Torque);
	float ax = torque.Dot(Matrix.a) * InvAngInertia.x;
	float ay = torque.Dot(Matrix.b) * InvAngInertia.y;
	float az = torque.Dot(Matrix.c) * InvAngInertia.z;
	Vector3 turn;
	turn.Scale(Matrix.a, ax);
	turn.AddScaled(Matrix.b, ay);
	turn.AddScaled(Matrix.c, az);
	turn.Cross(offset);
	acceleration.Add(turn);
}

// 0x00595E70
phInertialCS::phInertialCS()
{
	Init(1.0f, 1.0f, 1.0f, 1.0f);
	MaxSpeed = 500.0f;
	MaxAngSpeed.Set(5.0f, 5.0f, 5.0f);
	LastFramePush.Zero();
	LastPush.Zero();
	LastTurn.Zero();
	FramePush.Zero();
	Zero();
}

// 0x00595F00
void phInertialCS::Freeze()
{
	Momentum.Zero();
	AngMomentum.Zero();
	Velocity.Zero();
	AngVelocity.Zero();
	ZeroForces();
}

// Solves for the velocity at the end of the sample, as the contact forces depend on it.
// 0x00595F40
void phInertialCS::UpdateContacts(float seconds)
{
	float invMassSeconds = seconds * InvMass;
	Matrix34 velocityMatrix(ForceGradient);
	velocityMatrix.Scale(invMassSeconds);
	velocityMatrix.a.x += 1.0f;
	velocityMatrix.b.y += 1.0f;
	velocityMatrix.c.z += 1.0f;
	velocityMatrix.Inverse();

	Matrix34 turnMatrix(TorqueGradient);
	turnMatrix.Dot3x3(velocityMatrix);
	turnMatrix.Dot3x3Transpose(TorqueGradient);
	turnMatrix.Scale(-invMassSeconds * seconds);
	turnMatrix.AddScaled(AngTorqueGradient, seconds);
	Matrix34 inertia;
	GetInertiaMatrix(inertia);
	turnMatrix.FUN_00606470(inertia);

	Vector3 impulse(Impulse);
	impulse.AddScaled(Force, seconds);
	Vector3 change;
	change.Scale(impulse, -invMassSeconds);
	Transform3x3InOrder<231, 132, 123>(change, change, velocityMatrix);
	Vector3 angImpulse(change);
	angImpulse.Dot3x3Transpose(TorqueGradient);
	angImpulse.Add(AngImpulse);
	angImpulse.AddScaled(Torque, seconds);
	Vector3 angChange;
	angChange = turnMatrix.SolveSVD(angImpulse);

	Vector3 velocity;
	velocity.Scale(angChange, seconds);
	velocity.Dot3x3(TorqueGradient);
	velocity.Add(impulse);
	velocity.Scale(InvMass);
	Transform3x3InOrder<231, 132, 123>(velocity, velocity, velocityMatrix);
	Velocity.Add(velocity);
	Momentum.Scale(Velocity, Mass);
	AngVelocity.Add(angChange);
	Transform3x3InOrder<123, 123, 123>(AngMomentum, AngVelocity, inertia);
}

// 0x00596470
void phInertialCS::UpdateSample(float seconds)
{
	if (UsesGradients) {
		UpdateContacts(seconds);
	} else {
		WideAdd(Momentum, Impulse);
		WideAddScaled(Momentum, Force, seconds);
		WideScale(Velocity, Momentum, InvMass);

		WideAdd(AngMomentum, AngImpulse);
		WideAddScaled(AngMomentum, Torque, seconds);
		// The angular velocity around the axes of the object. Retail stores the first two and keeps the third in a register.
		float x = (WideDot(AngMomentum, Matrix.a) * InvAngInertia.x).Store();
		float y = (WideDot(AngMomentum, Matrix.b) * InvAngInertia.y).Store();
		Wide z = WideDot(AngMomentum, Matrix.c) * InvAngInertia.z;
		int isClamped = 0;
		x = Clamp(x, -MaxAngSpeed.x, MaxAngSpeed.x, &isClamped);
		y = Clamp(y, -MaxAngSpeed.y, MaxAngSpeed.y, &isClamped);
		z = Clamp(z, Wide(-MaxAngSpeed.z), Wide(MaxAngSpeed.z), &isClamped);
		if (isClamped) {
			WideScale(AngMomentum, Matrix.a, Wide(x) * AngInertia.x);
			WideAddScaled(AngMomentum, Matrix.b, Wide(y) * AngInertia.y);
			WideAddScaled(AngMomentum, Matrix.c, z * AngInertia.z);
		}
		WideScale(AngVelocity, Matrix.a, x);
		WideAddScaled(AngVelocity, Matrix.b, y);
		WideAddScaled(AngVelocity, Matrix.c, z);
	}

	float speed2 = Velocity.Length2();
	if (speed2 > MaxSpeed * MaxSpeed) {
		float scale = (speed2 != 0.0f ? 1.0f / sqrtf(speed2) : 0.0f) * MaxSpeed;
		Velocity.Scale(scale);
		Momentum.Scale(scale);
	}
	Matrix.d.AddScaled(Velocity, seconds);
	Matrix.d.Add(LastPush, Matrix.d);

	LastTurn.AddScaled(AngVelocity, seconds);
	float turn2 = LastTurn.Length2();
	if (turn2 > 1e-15f) {
		float turn = sqrtf(turn2);
		LastTurn.Scale(1.0f / turn);
		Matrix.RotateUnitAxis(LastTurn, turn);
	}

	Force.Zero();
	Torque.Zero();
	Impulse.Zero();
	AngImpulse.Zero();
	FramePush.Add(LastPush);
	LastPush.Zero();
	LastTurn.Zero();
	UsesGradients = 0;
	ForceGradient.Zero();
	TorqueGradient.Zero();
	AngTorqueGradient.Zero();
	NumUpdates++;
	if (NumUpdates > 512)
		FixMatrix();
}

