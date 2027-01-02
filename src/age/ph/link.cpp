// The exe does not have the name of this file, or the file ends linkedics.cpp. All names are ours; see link.h.
#include "ph/link.h"
#include "ph/mathinertia.h"
#include "vector/matrix34.h"
#include "vector/sumorder.h"


#define MAX_ANG_SPEED 9.0f
#define MAX_TURN (10.8f * (PI / 180.0f))	// in one push

// 0x0059A610
phLinkState::phLinkState()
{
	Parent = 0;
	LastParent = 0;
	Local.Identity();
	Global.Identity();
	LastGlobal.Identity();
	Relative.Identity();
	AngVelocity.Zero();
	Push.Zero();
	LocalVelocity.Zero();
	IsAtLimit = false;
}


// 0x0059AEE0
void phBallLink::GetInvMassMatrix(const phLinkState *states, const Vector3 &position, Matrix34 &matrix, const Vector3 &normal) const
{
	const phLinkState &state = states[Index];
	if (Flex > 0.0f) {
		bool canTurn = true;
		if (state.IsAtLimit) {
			Vector3 turn;
			turn.Set(position);
			turn.Subtract(state.Global.Position);
			turn.Cross(normal);
			Vector3 local;
			state.Parent->Rotation.InverseTransform(turn, local);
			CenterOrient.InverseTransform(local, turn);
			Vector3 axis(state.Relative.x, state.Relative.y, state.Relative.z);
			axis.Normalize();
			float speed = turn.Dot(axis);
			if (speed > 0.0f) {
				// It cannot turn on round this axis.
				turn.SubtractScaled(axis, speed);
				CenterOrient.Transform(turn, local);
				state.Parent->Rotation.Transform(local, turn);
				Vector3 offset;
				offset.Set(position);
				offset.Subtract(state.Global.Position);
				turn.Cross(offset);
				offset.Scale(turn, Flex);
				matrix.a.AddScaled(turn, offset.x);
				matrix.b.AddScaled(turn, offset.y);
				matrix.c.AddScaled(turn, offset.z);
				canTurn = false;
			}
		}
		if (canTurn) {
			Vector3 offset;
			offset.Set(position);
			offset.Subtract(state.Global.Position);
			float xx = offset.x * Flex * offset.x;
			float yy = offset.y * Flex * offset.y;
			float zz = offset.z * Flex * offset.z;
			matrix.a.x += yy + zz;
			matrix.b.y += xx + zz;
			matrix.c.z += xx + yy;
			float xy = offset.y * Flex * offset.x;
			float xz = offset.z * Flex * offset.x;
			float yz = offset.z * Flex * offset.y;
			matrix.a.y -= xy;
			matrix.b.x -= xy;
			matrix.a.z -= xz;
			matrix.c.x -= xz;
			matrix.b.z -= yz;
			matrix.c.y -= yz;
		}
	}
	phLink::GetInvMassMatrix(states, position, matrix, normal);
}


// 0x0059B200
void phBallLink::GetLocalVelocity(const phLinkState *states, const Vector3 &position, const Vector3 &angVelocity,
	Vector3 &velocity) const
{
	const phLinkState &state = states[Index];
	if (Flex > 0.0f) {
		Vector3 turn;
		turn.Set(state.AngVelocity);
		turn.Subtract(angVelocity);
		if (turn.IsNonZero()) {
			Vector3 offset;
			offset.Set(position);
			offset.Subtract(state.Global.Position);
			turn.Cross(offset);
			velocity.Add(turn);
		}
	}
	phLink::GetLocalVelocity(states, position, angVelocity, velocity);
}

// 0x0059B4F0
void phBallLink::Push(phLinkState *states, Vector3 &push, const Vector3 &position) const
{
	phLinkState &state = states[Index];
	if (Flex > 0.0f) {
		float push2 = push.Length2();
		if (push2 > 0.0f) {
			Vector3 offset;
			offset.Set(position);
			offset.Subtract(state.Global.Position);
			float offset2 = offset.Mag2();
			if (offset2 > 0.0f) {
				Vector3 turn;
				turn.Set(offset);
				turn.Cross(push);
				if (turn.Mag2() > offset2 * push2 * 0.03f) {
					turn.InvScale(offset2);
					Vector3 local;
					state.Global.Rotation.InverseTransform(turn, local);
					Quaternion rotation;
					rotation.FromRotation(local);
					rotation.Multiply(state.Relative);
					if (fabsf(rotation.w) <= CosLimit) {
						Vector3 axis;
						axis.Set(rotation.x, rotation.y, rotation.z);
						if (rotation.w < 0.0f)
							axis.Negate();
						axis.Normalize();
						Quaternion limit;
						// The original has x in place of z here.
						limit.Set(axis.x * SinLimit, axis.y * SinLimit, axis.x * SinLimit, CosLimit);
						rotation.Conjugate();
						rotation.PreMultiply(limit);
						turn.Set(rotation.x, rotation.y, rotation.z);
						CenterOrient.Transform(turn, axis);
						state.Parent->Rotation.Transform(axis, turn);
						turn.Scale(rotation.GetAngle() / sqrtf(turn.Length()));	// sic, one root too many
					}
					Vector3 move;
					move.Set(turn);
					move.Cross(offset);
					if (Dot132(move, push) > 0.0f) {
						float turn2 = turn.Length2();
						if (turn2 > MAX_TURN * MAX_TURN)
							turn.Scale(MAX_TURN / sqrtf(turn2));
						state.Push.FUN_00609b80(turn);
						move.Cross(turn, offset);
						push.Scale(1.0f - Dot132(move, push) / push2);
						offset.Add(position, move);
						phLink::Push(states, push, offset);
						return;
					}
				}
			}
		}
	}
	phLink::Push(states, push, position);
}

// 0x0059BE40
void phElbowLink::GetInvMassMatrix(const phLinkState *states, const Vector3 &position, Matrix34 &matrix, const Vector3 &normal) const
{
	const phLinkState &state = states[Index];
	if (Flex > 0.0f) {
		Vector3 axis;
		state.GetAxis(axis);
		bool canTurn = true;
		if (state.IsAtLimit) {
			Vector3 turn;
			turn.Set(position);
			turn.Subtract(state.Global.Position);
			turn.Cross(normal);
			canTurn = !SameSign(turn.Dot(axis), state.Relative.x - CenterAngle);
		}
		if (canTurn) {
			Vector3 offset;
			offset.Set(position);
			offset.Subtract(state.Global.Position);
			axis.Cross(offset);
			offset.Scale(axis, Flex);
			matrix.a.AddScaled(axis, offset.x);
			matrix.b.AddScaled(axis, offset.y);
			matrix.c.AddScaled(axis, offset.z);
		}
	}
	phLink::GetInvMassMatrix(states, position, matrix, normal);
}


// 0x0059C340
void phElbowLink::Push(phLinkState *states, Vector3 &push, const Vector3 &position) const
{
	phLinkState &state = states[Index];
	if (Flex > 0.0f) {
		float push2 = push.Length2();
		if (push2 > 0.0f) {
			Vector3 offset;
			offset.Set(position);
			offset.Subtract(state.Global.Position);
			float offset2 = offset.Mag2();
			if (offset2 > 0.0f) {
				Vector3 turn;
				turn.Set(offset);
				turn.Cross(push);
				if (Dot132(turn, turn) > offset2 * push2 * 0.03f) {
					Vector3 axis;
					state.GetAxis(axis);
					float along = axis.Dot(push);
					if (along * along > push2 * 0.03f) {
						turn.InvScale(offset2);
						float angle = turn.Dot(axis);
						float turned = state.Relative.x + angle - CenterAngle;
						if (turned < -AngleLimit || turned > AngleLimit)
							angle -= turned - AngleLimit;
						angle = Clamp(angle, -MAX_TURN, MAX_TURN);
						Vector3 move;
						move.Scale(axis, angle);
						move.Cross(offset);
						float moved = move.Dot(push);
						if (moved != 0.0f) {
							AddPush(state, angle);
							push.Scale(1.0f - moved / push2);
							offset.Add(position, move);
							phLink::Push(states, push, offset);
							return;
						}
					}
				}
			}
		}
	}
	phLink::Push(states, push, position);
}

// 0x005C3560
phLinkState::~phLinkState()
{
}

// 0x0059A680
void phLinkState::GetAxis(Vector3 &axis) const
{
	axis.Set(1.0f, 0.0f, 0.0f);
	Parent->Rotation.Transform(axis);
}

// 0x0059A6A0
phLink::phLink()
{
	Parent = 0;
	Flex = 0.0f;
	Damping = 0.0f;
	InvAngInertia = 1.0f;
	Bound = -1;
	Index = -1;
}

// 0x0059A6D0
phLink::~phLink()
{
}

// 0x0059A6E0
void phLink::Reset(phLinkState &state) const
{
	state.AngVelocity.Zero();
	state.LocalVelocity.Zero();
	state.LastGlobal.Set(state.Global);
	state.Global.Dot(*state.Parent, state.Local);
	state.LastGlobal.Set(state.Global);
	state.IsAtLimit = false;
}

// 0x0059A740
void phLink::Zero(phLinkState &state) const
{
	state.AngVelocity.Zero();
	state.LocalVelocity.Zero();
}

// 0x0059A770
void phLink::GetMatrix(Matrix34 &matrix) const
{
	matrix.d.Set(Offset);
	if (Parent) {
		Matrix34 parent;
		Parent->GetMatrix(parent);
		matrix.Dot(parent);
	}
}

// 0x0059A7B0
void phLink::GetInvMassMatrix(const phLinkState *states, const Vector3 &position, Matrix34 &matrix, const Vector3 &normal) const
{
	if (Parent)
		Parent->GetInvMassMatrix(states, position, matrix, normal);
}

// 0x0059A7C0
void phLink::GetLocalVelocity(const phLinkState *states, const Vector3 &position, const Vector3 &angVelocity, Vector3 &velocity) const
{
	if (Parent)
		Parent->GetLocalVelocity(states, position, angVelocity, velocity);
}

// 0x0059A7D0
void phLink::Push(phLinkState *states, Vector3 &push, const Vector3 &position) const
{
	if (Parent)
		Parent->Push(states, push, position);
}

// 0x0059A7E0
void phLink::SetInertia(float length, float inertia)
{
	InvAngInertia = 1.0f / (length * (inertia + 1.0f));
}

// 0x0059A800
void phLink::SetTransform(phLinkState &state, const Transform &transform) const
{
	state.Global.Set(transform);
	state.Local.Inverse(*state.Parent);
	state.Local.Dot(state.Global);
	state.LastGlobal.Set(state.Global);
}

// 0x0059C6A0
phBallLink::phBallLink()
{
	CenterOrient.Identity();
	InitOrient.Identity();
	SetAngleLimit(0.5f);
}

// 0x0059A840
phBallLink::~phBallLink()
{
}

// 0x0059A850
void phBallLink::Reset(phLinkState &state) const
{
	state.Local.Rotation.Set(InitOrient);
	state.Relative.Conjugate(CenterOrient);
	state.Relative.Multiply(InitOrient);
	phLink::Reset(state);
}

// 0x0059A8B0
void phBallLink::GetMatrix(Matrix34 &matrix) const
{
	matrix.FromQuaternion(InitOrient);
	phLink::GetMatrix(matrix);
}

// 0x0059A8D0
void phBallLink::GetTransform(Transform &transform) const
{
	transform.Rotation.Set(InitOrient);
	transform.Position.Set(Offset);
}

// 0x0059A900
void phBallLink::GetAngVelocity(const phLinkState *states, Vector3 &velocity) const
{
	velocity.Set(states[Index].AngVelocity);
}

// 0x0059A930
void phBallLink::SetAngleLimit(float limit)
{
	Unrounded cosine = cos(limit * 0.5f);
	CosLimit = (float)cosine;
	SinLimit = sqrtf(1.0f - Mul(cosine, cosine));
	if (limit < 0.0f)
		SinLimit = -SinLimit;
}

// 0x0059A970
void phBallLink::Update(phLinkState *states, float seconds, const Vector3 &velocity, const Vector3 &angVelocity, const Vector3 &up,
	float gravity) const
{
	phLinkState &state = states[Index];
	if (Flex > 0.0f) {
		Vector3 local;
		local.Set(velocity);
		if (Parent)
			Parent->GetLocalVelocity(states, state.Global.Position, angVelocity, local);
		Vector3 change;
		change.Subtract(local, state.LocalVelocity);
		state.LocalVelocity.Set(local);

		change.Scale(Min(Flex, 1.0f) * InvAngInertia);
		change.y -= gravity;
		change.Cross(up);
		state.AngVelocity.Add(change);
		change.Subtract(angVelocity, state.AngVelocity);
		change.Scale(Damping * seconds);
		state.AngVelocity.Add(change);
		state.AngVelocity.Clamp(-MAX_ANG_SPEED, MAX_ANG_SPEED);

		local.Scale(state.AngVelocity, seconds);
		state.Push.FUN_00609b80(local);
		state.LastGlobal.Set(state.Global);
		state.Global.Rotation.InverseTransform(state.Push, local);
		Quaternion rotation;
		rotation.FromRotation(local);
		state.Global.Rotation.Multiply(rotation);
		state.Push.Zero();
		state.Parent->Dot(state.Local.Position, local);
		state.Global.Position.Set(local);

		state.Local.Rotation.Conjugate(state.Parent->Rotation);
		if (state.Parent->Rotation.Dot(state.LastParent->Rotation) < 0.0f) {
			state.Global.Rotation.Negate();
			state.LastGlobal.Rotation.Negate();
		}
		state.Local.Rotation.Multiply(state.Global.Rotation);
		state.Relative.Conjugate(CenterOrient);
		state.Relative.Multiply(state.Local.Rotation);
		if (fabsf(state.Relative.w) > CosLimit) {
			state.IsAtLimit = false;
			return;
		}

		state.IsAtLimit = true;
		Quaternion &relative = state.Relative;
		Vector3 axis;
		axis.Set(relative.x, relative.y, relative.z);
		if (state.Relative.w < 0.0f)
			axis.Negate();
		axis.Normalize();
		CenterOrient.Transform(axis, change);
		state.Parent->Rotation.Transform(change, local);
		float speed = state.AngVelocity.Dot(local);
		if (speed > 0.0f)
			state.AngVelocity.SubtractScaled(local, speed);
		state.Relative.Set(axis.x * SinLimit, axis.y * SinLimit, axis.z * SinLimit, CosLimit);
		rotation.Multiply(CenterOrient, state.Relative);
		state.Local.Rotation.Set(rotation);
		state.Global.Rotation.Multiply(state.Parent->Rotation, rotation);
	} else {
		state.LastGlobal.Set(state.Global);
		state.Global.Dot(*state.Parent, state.Local);
	}
}

// 0x0059ADE0
bool phBallLink::Center(phLinkState &state, float time, float seconds) const
{
	if (fabsf(state.Local.Rotation.Dot(InitOrient)) < cos(0.05f)) {
		Vector3 turn, local;
		state.Parent->Rotation.InverseTransform(state.AngVelocity, turn);
		state.Local.Rotation.InverseTransform(turn, local);
		Vector3 acceleration;
		ComputeAngAcceleration(acceleration, time, 1.0f / seconds, state.Local.Rotation, local, InitOrient);
		state.Local.Rotation.Transform(acceleration, local);
		state.Parent->Rotation.Transform(local, turn);
		state.AngVelocity.AddScaled(turn, seconds);
		return true;
	}
	return false;
}

// 0x0059B320
void phBallLink::ApplyImpulse(phLinkState *states, const Vector3 &impulse, const Vector3 &position, const Vector3 &angVelocity,
	const Vector3 &center, Vector3 *velocity) const
{
	phLinkState &state = states[Index];
	if (Flex > 0.0f) {
		Vector3 offset;
		offset.Set(position);
		offset.Subtract(state.Global.Position);
		Vector3 turn;
		turn.Cross(offset, impulse);
		turn.Scale(Flex);
		state.AngVelocity.Add(turn);
		if (velocity) {
			turn.Cross(offset);
			velocity->Add(turn);
		}
		Vector3 local(angVelocity);
		offset.Subtract(state.Global.Position, center);
		local.Cross(offset);
		state.LocalVelocity.Add(local);
	}
	if (Parent)
		Parent->ApplyImpulse(states, impulse, position, angVelocity, center, &state.LocalVelocity);
}

// 0x0059B8C0
void phBallLink::SetTransform(phLinkState &state, const Transform &transform) const
{
	phLink::SetTransform(state, transform);
	state.Relative.Conjugate(CenterOrient);
	state.Relative.Multiply(state.Local.Rotation);
}

// 0x0059C700
phElbowLink::phElbowLink()
{
	SetAngleLimit(0.5f);
	CenterAngle = AngleLimit;
}

// 0x0059B910
phElbowLink::~phElbowLink()
{
}

// 0x0059B920
void phElbowLink::AddPush(phLinkState &state, float push) const
{
	if (state.Push.x == 0.0f)
		state.Push.x = push;
	else if (SameSign(state.Push.x, push)) {
		if (fabsf(push) > fabsf(state.Push.x))
			state.Push.x = push;
	} else
		state.Push.x += push;
}

// 0x0059B990
void phElbowLink::SetAngleLimit(float limit)
{
	AngleLimit = limit;
	InitAngle = limit * 0.1f;
}

// 0x0059B9B0
void phElbowLink::GetMatrix(Matrix34 &matrix) const
{
	matrix.MakeRotateUnitAxis(Vector3(1.0f, 0.0f, 0.0f), InitAngle);
	phLink::GetMatrix(matrix);
}

// 0x0059BA00
void phElbowLink::GetTransform(Transform &transform) const
{
	Quaternion rotation;
	rotation.FromRotation(Vector3(1.0f, 0.0f, 0.0f), InitAngle);
	transform.Rotation.Set(rotation);
	transform.Position.Set(Offset);
}

// 0x0059BA70
void phElbowLink::GetAngVelocity(const phLinkState *states, Vector3 &velocity) const
{
	const phLinkState &state = states[Index];
	Vector3 axis;
	state.GetAxis(axis);
	velocity.Scale(axis, state.AngVelocity.x);
}

// 0x0059BAC0
void phElbowLink::Update(phLinkState *states, float seconds, const Vector3 &velocity, const Vector3 &angVelocity, const Vector3 &up,
	float gravity) const
{
	phLinkState &state = states[Index];
	if (Flex > 0.0f) {
		Vector3 localVelocity;
		localVelocity.Set(velocity);
		if (Parent)
			Parent->GetLocalVelocity(states, state.Global.Position, angVelocity, localVelocity);
		Vector3 change;
		change.Subtract(localVelocity, state.LocalVelocity);
		state.LocalVelocity.Set(localVelocity);

		change.y -= gravity;
		change.Scale(Min(Flex, 1.0f) * InvAngInertia);
		change.Cross(up);
		Vector3 axis;
		state.GetAxis(axis);
		state.AngVelocity.x += change.Dot(axis);
		state.AngVelocity.x += (angVelocity.DotProduct(axis) - state.AngVelocity.x) * Damping * seconds;
		state.AngVelocity.x = Clamp(state.AngVelocity.x, -MAX_ANG_SPEED, MAX_ANG_SPEED);

		Vector3 parentVelocity;
		if (Parent)
			Parent->GetAngVelocity(states, parentVelocity);
		else
			parentVelocity.Set(angVelocity);
		state.Relative.x += (state.AngVelocity.x - axis.Dot(parentVelocity)) * seconds + state.Push.x;
		state.Push.x = 0.0f;

		float turned = state.Relative.x - CenterAngle;
		if (turned >= -AngleLimit) {
			if (turned <= AngleLimit)
				state.IsAtLimit = false;
			else {
				state.IsAtLimit = true;
				state.Relative.x = CenterAngle + AngleLimit;
				state.AngVelocity.x = Min(state.AngVelocity.x, 0.0f);
			}
		} else {
			state.IsAtLimit = true;
			state.Relative.x = CenterAngle - AngleLimit;
			state.AngVelocity.x = Max(state.AngVelocity.x, 0.0f);
		}

		axis.Scale(Vector3(1.0f, 0.0f, 0.0f), state.Relative.x);
		Quaternion orient;
		orient.FromRotation(axis);
		state.Local.Rotation.Set(orient);
	}
	state.LastGlobal.Set(state.Global);
	state.Global.Dot(*state.Parent, state.Local);
}

// 0x0059BD90
void phElbowLink::Reset(phLinkState &state) const
{
	state.Relative.x = InitAngle;
	Vector3 rotation;
	rotation.Scale(Vector3(1.0f, 0.0f, 0.0f), InitAngle);
	Quaternion orient;
	orient.FromRotation(rotation);
	state.Local.Rotation.Set(orient);
	phLink::Reset(state);
}

// 0x0059BDF0
bool phElbowLink::Center(phLinkState &state, float time, float seconds) const
{
	if (fabsf(state.Relative.x - InitAngle) > 0.1f) {
		state.AngVelocity.x += ComputeAcceleration(time, state.Relative.x, state.AngVelocity.x, InitAngle, 0.0f) * seconds;
		return true;
	}
	return false;
}

// 0x0059C030
void phElbowLink::GetLocalVelocity(const phLinkState *states, const Vector3 &position, const Vector3 &angVelocity,
	Vector3 &velocity) const
{
	const phLinkState &state = states[Index];
	if (Flex > 0.0f) {
		Vector3 offset;
		offset.Set(position);
		offset.Subtract(state.Global.Position);
		Vector3 turn;
		state.GetAxis(turn);
		turn.Scale(state.AngVelocity.x);
		turn.Subtract(angVelocity);
		turn.Cross(offset);
		velocity.Add(turn);
	}
	phLink::GetLocalVelocity(states, position, angVelocity, velocity);
}

// 0x0059C130
void phElbowLink::ApplyImpulse(phLinkState *states, const Vector3 &impulse, const Vector3 &position, const Vector3 &angVelocity,
	const Vector3 &center, Vector3 *velocity) const
{
	phLinkState &state = states[Index];
	if (Flex > 0.0f) {
		Vector3 offset;
		offset.Set(position);
		offset.Subtract(state.Global.Position);
		Vector3 axis;
		Vector3 turn;
		turn.Set(offset);
		turn.Cross(impulse);
		state.GetAxis(axis);
		float change = turn.Dot(axis) * Flex;
		if (!state.IsAtLimit || !SameSign(state.Relative.x - CenterAngle, change))
			state.AngVelocity.x += change;
		if (velocity) {
			axis.Scale(change);
			axis.Cross(offset);
			velocity->Add(axis);
		}
		offset.Subtract(state.Global.Position, center);
		axis.Cross(angVelocity, offset);
		state.LocalVelocity.Add(axis);
	}
	if (Parent)
		Parent->ApplyImpulse(states, impulse, position, angVelocity, center, &state.LocalVelocity);
}

// 0x0059C5F0
void phElbowLink::SetTransform(phLinkState &state, const Transform &transform) const
{
	phLink::SetTransform(state, transform);
	state.Relative.x = state.Local.Rotation.GetAngle();
	Vector3 axis(state.Local.Rotation.x, state.Local.Rotation.y, state.Local.Rotation.z);
	if (axis.Dot(Vector3(1.0f, 0.0f, 0.0f)) < 0.0f)
		state.Relative.x = -state.Relative.x;
}
