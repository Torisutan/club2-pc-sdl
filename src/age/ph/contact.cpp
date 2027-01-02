#include "ph/contact.h"
#include "ph/swap.h"
#include "ph/tolerance.h"
#include <math.h>
#include "data/timemgr.h"
#include "vector/mathutil.h"
#include "vector/sumorder.h"


bool phContact::ContactsEnabledFlag;
int phContact::NumStepSamples;
float phContact::LastSeconds;
float phContact::SampleRatio = 1.0f;
float phContact::InvSamples = 1.0f;
int phContact::NumSamples = 1;
float phContact::DampingScale;
float phContact::SpringMove;
float phContact::SpringScale;

// What an instance breaks into, for the level. The simulator and the breakable objects use them. Our names.
phInst *BreakInsts[10];                                  // 0x006C9038
phCollider *BreakColliders[10];                          // 0x006C9060

// 0x0058FE60
void phInertialCS::ApplyContactForce(const Vector3 &force, const Vector3 &position)
{
	ContactForce.Add(force);
	Vector3 torque;
	torque.Subtract(position, Matrix.d);
	torque.Cross(force);
	ContactTorque.Add(torque);
}

// 0x0058FF00
void phContact::SetSamples(int samples)
{
	NumSamples = samples;
	SampleRatio = 1.0f;
	if (samples > 0)
		InvSamples = 1.0f / samples;
}

// 0x0058FF30
void phContact::ComputeInvSamples()
{
	if (NumSamples > 1)
		InvSamples = (SampleRatio - 1.0f) / (float)(pow(SampleRatio, (float)NumSamples) - 1.0f);
}

// 0x0058FF70
void phContact::DisableContacts()
{
	ContactsEnabledFlag = false;
	SetBoundTolerance(0.0f);
}

// 0x0058FF80
void phContact::Copy(const phContact &contact)
{
	Type = contact.Type;
	IndexA = contact.IndexA;
	IndexB = contact.IndexB;
	PartA = contact.PartA;
	PartB = contact.PartB;
	InstA = contact.InstA;
	InstB = contact.InstB;
	Position = contact.Position;
	Normal = contact.Normal;
	Friction = contact.Friction;
	Elasticity = contact.Elasticity;
	A.Set(contact.A);
	B.Set(contact.B);
	State = contact.State;
	LastState = contact.LastState;
	Penetration = contact.Penetration;
	SlideOffset = contact.SlideOffset;
	Spring = contact.Spring;
	Damping = contact.Damping;
	IsFromHeld = contact.IsFromHeld;
	LastStiffness = contact.LastStiffness;
	LastSlideShare = contact.LastSlideShare;
	LastShare = contact.LastShare;
	LastVelocityA = contact.LastVelocityA;
	LastVelocityB = contact.LastVelocityB;
	LastSameChange = contact.LastSameChange;
}

// The spring force of the contact. None if it would pull.
// 0x005900A0
Vector3 phContact::GetForce(const Vector3 *extra) const
{
	Vector3 move;
	move.Scale(Normal, Penetration);
	move.Add(SlideOffset);
	if (extra)
		move.Subtract(*extra);
	move.Scale(Spring);
	if (-move.Dot(Normal) <= Spring * ((Penetration + 1.0f) * 0.0001f))
		return move;
	return ORIGIN;
}

// 0x00590190
const phInst *phContactObject::GetInst() const
{
	return Collider ? Collider->Inst : Inst;
}

// 0x005901A0
phInertialCS *phContactObject::GetInertialCS() const
{
	return Collider ? Collider->InertialCS : 0;
}

// 0x005901B0
void phContactObject::GetLocalVelocity(const phContact &contact, Vector3 &velocity) const
{
	if (Collider && Collider->InertialCS)
		Collider->InertialCS->GetLocalVelocity(contact.Position, velocity, 0);
	else
		velocity.Zero();
}

// 0x005901F0
void phContactObject::ApplyForce(const Vector3 &force, const phContact &contact, const Matrix34 &gradient) const
{
	if (Collider)
		Collider->ApplyContactForce(force, contact.Position, &gradient, 0, 0, 0);
}

// 0x00590220
const Matrix34 &phContactObject::GetMatrix() const
{
	return Collider ? Collider->InertialCS->Matrix : Inst->Matrix;
}

// 0x00590240
phBound *phContactObject::GetBound() const
{
	return Collider ? Collider->Bound : Inst->Archetype->Bound;
}

// 0x00590260
const phInst *GetInstA(const phImpact &impact)
{
	return impact.ColliderA ? impact.ColliderA->Inst : impact.GetInstA(-1);
}

// 0x00590280
const phInst *GetInstB(const phImpact &impact)
{
	return impact.ColliderB ? impact.ColliderB->Inst : impact.InstB;
}

// 0x00590340
void phContact::SetSamples(int samples, float ratio)
{
	if (ratio <= 1.0f) {
		SetSamples(samples);
	} else {
		NumSamples = samples;
		SampleRatio = ratio;
		ComputeInvSamples();
	}
}

// 0x00590380
void phContact::Init(const phImpact &impact, int index)
{
	const phImpactContact &contact = impact.Contacts[index];
	Type = contact.Type;
	IndexA = contact.IndexA;
	IndexB = contact.IndexB;
	PartA = contact.PartA;
	PartB = contact.PartB;
	Position = contact.PositionA;
	Normal = contact.Normal;
	Friction = contact.Friction;
	Elasticity = contact.Elasticity;
	IsFromHeld = false;
	A.Set(impact.ColliderA, impact.GetInstA(-1));
	B.Set(impact.ColliderB, impact.InstB);
	InstA = A.GetInst();
	InstB = B.GetInst();
	State = NONE;
	LastState = NONE;
	Penetration = 0.0f;
	SlideOffset.Zero();
	LastStiffness = 0.0f;
	LastSlideShare = 0.0f;
	LastShare = 0.0f;
	LastSameChange = 0.0f;
	LastVelocityA.Zero();
	LastVelocityB.Zero();
	float mass = impact.GetMass();
	Spring = SpringScale / SpringMove * mass * 0.25f;
	Damping = DampingScale * mass * 0.5f;
}

// 0x005904D0
bool phContact::IsSame(const phImpact &impact, int index) const
{
	const phImpactContact &contact = impact.Contacts[index];
	return (contact.Type == Type && contact.IndexA == IndexA && contact.IndexB == IndexB && GetInstA(impact) == InstA
		&& GetInstB(impact) == InstB && contact.PartA == PartA && contact.PartB == PartB)
		|| (contact.Type == (3 - Type) % 3 && contact.IndexA == IndexB && contact.IndexB == IndexA && GetInstA(impact) == InstB
		&& GetInstB(impact) == InstA && contact.PartA == PartB && contact.PartB == PartA);
}

// 0x005905A0
void phContact::Flip()
{
	Type = (3 - Type) % 3;
	Swap(IndexA, IndexB);
	Swap(PartA, PartB);
	Swap(InstA, InstB);
	Normal.Negate();
	Swap(A, B);
	Swap(LastVelocityA, LastVelocityB);
	SlideOffset.Negate();
}

inline float Square(float x)
{
	return x * x;
}

// 0x00590630
bool phContact::CalcContactForce(const phImpact *impact, int index, const Vector3 &velocity, const Vector3 &velocityA, const Vector3 &velocityB,
	bool isFirst, Vector3 &force, Matrix34 &gradient, float *damping, float seconds, float invSeconds)
{
	if (impact && GetInstA(*impact) != InstA)
		Flip();
	float damp = LastSeconds;
	if (impact) {
		const phImpactContact &contact = impact->Contacts[index];
		Position.Set(contact.PositionA);
		Normal.Set(contact.Normal);
		A.Set(impact->ColliderA, impact->GetInstA(-1));
		B.Set(impact->ColliderB, impact->InstB);
		if (State != NONE) {
			// The same length along the new plane.
			Vector3 slide;
			slide.Scale(Normal, -((Normal.y * SlideOffset.y + Normal.z * SlideOffset.z) + Normal.x * SlideOffset.x));
			slide.Add(SlideOffset);
			float mag2 = slide.Length2();
			if (mag2 == 0.0f)
				SlideOffset.Zero();
			else
				SlideOffset.Scale(slide, sqrtf(SlideOffset.Length2() / mag2));
		}
	}

	float speed = velocity.Dot(Normal);
	float move = speed * damp;
	Vector3 along(Normal);
	along.Scale(speed);
	Vector3 difference(velocity);
	difference.Subtract(along);
	if (impact) {
		float depth = impact->Contacts[index].Depth;
		Penetration = depth;
		if (LastState == NONE)
			SlideOffset.Zero();
		else if (LastState == STARTED && -move > depth)
			difference.Scale(-(depth / move));
	} else {
		float depth = Penetration - move;
		Penetration = depth;
		if (depth < 0.0f) {
			Penetration = 0.0f;
			SlideOffset.Zero();
			force.Zero();
			gradient.Zero();
			return false;
		}
		if (isFirst && datTimeManager::GetSeconds() * move > depth * seconds) {
			LastStiffness = 0.0f;
			LastSlideShare = 0.0f;
			LastShare = 0.0f;
			LastVelocityA = velocityA;
			LastVelocityB = velocityB;
			LastSameChange = 0.0f;
			force.Zero();
			gradient.Zero();
			return true;
		}
	}
	Vector3 slide;
	slide.Scale(difference, damp);
	SlideOffset.Subtract(slide);
	float slide2 = SlideOffset.Length2();
	float limit2 = Square(Penetration * Friction);
	bool isSliding;
	if (limit2 < slide2) {
		float scale = sqrtf(limit2 / slide2);
		slide2 = limit2;
		SlideOffset.Scale(scale);
		difference.Subtract(velocityA, velocityB);
		float normalSpeed = difference.Dot(Normal);
		if (difference.Dot(SlideOffset) <= 0.0f) {
			along.Scale(Normal, normalSpeed);
			difference = along;
		}
		isSliding = true;
	} else {
		isSliding = false;
		difference.Subtract(velocityA, velocityB);
	}

	// What the objects move in this step, and the part of it that does not go beyond the friction.
	Vector3 step(velocityA);
	step.Subtract(velocityB);
	step.Scale(seconds);
	float depthChange = step.Dot(Normal);
	step.SubtractScaled(Normal, depthChange);
	float share;
	if (depthChange > Penetration)
		share = Penetration / depthChange;
	else
		share = 1.0f;
	float a = step.Mag2();
	float part;
	if (a < 1e-10f) {
		part = isSliding ? 0.0f : 1.0f;
	} else if (depthChange < 0.0f && a <= Square(depthChange * Friction)) {
		part = 1.0f;
	} else if (limit2 * 0.001f + 1e-10f > slide2) {
		part = sqrtf(a) + depthChange * Friction;
		float limit = Penetration * Friction;
		if (part > limit && part >= 1e-20f)
			part = limit / part;
		else
			part = 1.0f;
	} else {
		a -= Square(depthChange * Friction);
		float limit = Penetration * Friction;
		float b = 2.0f * (limit * Friction * depthChange - step.Dot(SlideOffset));
		float c = slide2 - Square(limit);
		float b2 = b * b;
		float root = b2 - 4.0f * (c * a);
		if (root <= 0.0f || (root - b2) * a <= 0.0f) {
			part = 0.0f;
		} else if (a <= 0.0f) {
			float slope = 2.0f * (a * share) + b;
			if (root <= Square(slope))
				part = share;
			else if (b < 0.0f)
				part = (sqrtf(root) - b) / (2.0f * a);
			else
				part = -(2.0f * c / (sqrtf(root) + b));
		} else {
			float slope = 2.0f * (a * share) - b;
			if (root >= Square(slope))
				part = share;
			else if (b > 0.0f)
				part = (sqrtf(root) + b) / (2.0f * a);
			else
				part = -(2.0f * c / (sqrtf(root) - b));
		}
	}
	if (part > share)
		part = share;

	step.Scale(part);
	depthChange *= share;
	step.AddScaled(Normal, depthChange);
	step = GetForce(&step);
	damp = Damping;
	step.AddScaled(difference, -damp);
	float stiffness = seconds * Spring + damp;
	if (Normal.Dot(step) < 0.0f) {
		share = part;
		along.Scale(Normal, step.Dot(Normal));
		step.Subtract(along);
	}
	if (part >= share) {
		float value = stiffness * share;
		gradient.a.Set(value, 0.0f, 0.0f);
		gradient.b.Set(0.0f, value, 0.0f);
		gradient.c.Set(0.0f, 0.0f, value);
	} else {
		float limit = part * 0.6f + 0.4f;
		if (limit < share)
			share = limit;
		float extra = (share - part) * stiffness;
		float rest = stiffness * share - extra;
		float x = extra * Normal.x;
		float y = extra * Normal.y;
		float z = extra * Normal.z;
		gradient.a.Set(x * Normal.x, x * Normal.y, x * Normal.z);
		gradient.b.Set(x * Normal.y, y * Normal.y, y * Normal.z);
		gradient.c.Set(x * Normal.z, y * Normal.z, z * Normal.z);
		gradient.a.x += rest;
		gradient.b.y += rest;
		gradient.c.z += rest;
	}
	gradient.d.Zero();

	float same = 0.0f;
	if (LastState == HELD) {
		phInertialCS *inertialCSA = A.GetInertialCS();
		phInertialCS *inertialCSB = B.GetInertialCS();
		if (inertialCSA && inertialCSB) {
			Vector3 changeA, changeB;
			changeA.Subtract(velocityA, LastVelocityA);
			changeB.Subtract(velocityB, LastVelocityB);
			float changeA2 = changeA.Mag2();
			float changeB2 = changeB.Mag2();
			float product;
			if (changeA2 <= 1e-6f || changeB2 <= 1e-6f || (product = changeB.Dot(changeA) - 1e-6f) <= 0.0f
				|| Dot132(changeA, velocityA) <= 1e-6f || changeB.DotProduct(velocityB) <= 1e-6f) {
				same = 0.0f;
			} else {
				same = product / ::Max(changeA2, changeB2);
				float used;
				if (same > LastSameChange) {
					used = LastSameChange;
					same = LastSameChange * 0.95f + same * 0.05f;
				} else {
					used = same;
				}
				if (used > 0.0f) {
					float normalScale = (LastShare - LastSlideShare) * LastStiffness;
					float scale = LastStiffness * LastShare - normalScale;
					normalScale *= used;
					scale *= used;
					Vector3 extra;
					extra.Scale(Normal, changeA.Dot(Normal));
					along.Scale(changeA, scale);
					along.AddScaled(extra, normalScale);
					inertialCSB->ApplyContactForce(along, Position);
					extra.Scale(Normal, changeB.Dot(Normal));
					along.Scale(changeB, scale);
					along.AddScaled(extra, normalScale);
					inertialCSA->ApplyContactForce(along, Position);
				}
			}
		}
	}
	LastStiffness = stiffness;
	LastShare = share;
	LastSlideShare = part;
	LastVelocityA = velocityA;
	LastVelocityB = velocityB;
	LastSameChange = same;
	force.Set(step);
	*damping = damp;
	return true;
}

