// Method names: Midtown Madness 2 linker map. Names of the members: see wheel.h.
#include "vehicle/wheel.h"
#include "vehicle/sim.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/random.h"
#include "data/timemgr.h"
#include "model/getpivot.h"
#include "ph/archmgr.h"
#include "ph/material.h"
#include "vector/mathutil.h"
#include "vehicle/chassis.h"
#include "ph/level.h"
#include "ph/simulator.h"
#include "ph/surface.h"
#include "vector/sumorder.h"


#define GRAVITY 9.8f

// Our name. It is set elsewhere.
bool ShiftCenter;                                        // 0x006C5212
bool SuspensionStop;                                     // 0x006C5211, our name


// 0x0056D500
float vehWheel::ComputeSuspensionDisp(float distance, float cosAngle)
{
	float reach = Radius * 1.414f;
	float above = SuspensionLimit + 0.5f;
	float below = reach + SuspensionExtent;
	distance = (below + above) * distance + GroundDepth;
	float radius = Radius / cosAngle;
	if (radius > reach)
		radius = reach;
	return above + radius - distance;
}


// 0x0056D560
void vehWheel::CalcSuspensionForce(float disp, bool hit, float cosAngle, float bumpRate)
{
	float oldDisp = SuspensionDisp;
	bool hanging;
	BottomedOut = false;
	if (!hit) {
		SuspensionDisp = -SuspensionExtent;
		hanging = true;
	} else {
		SuspensionDisp = disp;
		if (disp < -SuspensionExtent) {
			SuspensionDisp = -SuspensionExtent;
			bumpRate = 0.0f;
			hanging = true;
		} else {
			hanging = false;
		}
	}

	SuspensionRate = (SuspensionDisp - oldDisp) * datTimeManager::GetInvSeconds();
	float stiffening = SuspensionDisp * SuspensionStiffening + 1.0f;
	SuspensionForce = (SuspensionDisp * SuspensionSpring) * stiffening + (SuspensionRate + bumpRate) * SuspensionDamp + NormalLoad;
	if (SuspensionForce < 0.0f) {
		SuspensionForce = 0.0f;
		float rate = datTimeManager::GetSeconds() * SuspensionSpring;
		SuspensionDisp = (oldDisp * SuspensionDamp - rate * SuspensionExtent) / (rate + SuspensionDamp);
		SuspensionRate = (SuspensionDisp - oldDisp) * datTimeManager::GetInvSeconds();
		PushRate = 0.0f;
		return;
	}

	bool stopping = false;
	float stopForce = 0.0f;
	float stopRate = 0.0f;
	bool limited = true;
	if (SuspensionDisp > SuspensionLimit) {
		if (SuspensionStop) {
			float impulse = InertialCS->GetStoppingImpulse(ContactMatrix.b, VertVelocity, Contact.Position);
			if (impulse > 0.0f) {
				stopping = true;
				stopForce = datTimeManager::GetInvSeconds() * impulse * 0.25f;
				stopRate = -(SuspensionDampCoef / VertVelocity * stopForce);
			}
		}
		if (vehChassis::UpdatePushes) {
			Vector3 push;
			push.Scale(ContactMatrix.b, (SuspensionDisp - SuspensionLimit) * cosAngle);
			InertialCS->Push(push, Vector3(0.0f, 0.0f, 0.0f), -1);
		}
		BottomedOut = true;
	} else if (-SuspensionExtent > SuspensionDisp) {
		SuspensionDisp = -SuspensionExtent;
	} else {
		limited = false;
	}

	if (limited) {
		disp = SuspensionDisp;
		if (SuspensionDisp > SuspensionLimit)
			SuspensionDisp = SuspensionLimit;
		stiffening = SuspensionDisp * SuspensionStiffening + 1.0f;
		SuspensionRate = (SuspensionDisp - oldDisp) * datTimeManager::GetInvSeconds();
		SuspensionForce = (disp * SuspensionSpring) * stiffening + SuspensionRate * SuspensionDamp + NormalLoad;
	}
	if (limited || hanging) {
		PushRate = 0.0f;
		if (stopping) {
			SuspensionForce += stopForce;
			PushRate = stopRate;
		}
	} else {
		PushRate = (SuspensionSpring / cosAngle) * datTimeManager::GetSeconds() + stiffening * SuspensionDamp;
	}

	float maxForce = SuspensionClamp * NormalLoad;
	if (maxForce < SuspensionForce)
		SuspensionForce = maxForce;
}


float vehWheel::WeatherFriction = 1.0f;                 // 0x00673E4C

static float MinNormalY = 0.17f;                         // 0x00673E50, on steeper ground the tires have no grip

static float BumpSpeedPower = 0.25f;                     // 0x00673E54

static float TireRelaxRate = 0.1f;	// 0x00673E58

// 0x0056DBC0
void vehWheel::Update()
{
	if (Hit) {
		OnGround = true;
		Vector3 offset;
		offset.Subtract(ContactMatrix.d, CarSim->GetInst()->Matrix.d);
		Vector3 center;
		const Matrix34 &matrix = InertialCS->GetMatrix();
		Transform3x3InOrder<231, 132, 132>(center, CarSim->CenterOfMass, matrix);
		offset.Subtract(center);

		// What pushes the wheel out of the ground
		if (PushRate > 0.0f) {
			Vector3 push = ContactMatrix.b;
			push.Scale(PushRate);
			Matrix34 gradient;
			float xy = push.x * ContactMatrix.b.y;
			float xz = push.x * ContactMatrix.b.z;
			float yz = push.y * ContactMatrix.b.z;
			gradient.a.Set(push.x * ContactMatrix.b.x, xy, xz);
			gradient.b.Set(xy, push.y * ContactMatrix.b.y, yz);
			gradient.c.Set(xz, yz, push.z * ContactMatrix.b.z);
			gradient.d.Set(0.0f, 0.0f, 0.0f);
			if (SuspensionDisp < SuspensionLimit)
				push.Scale(ContactMatrix.b, SuspensionSpring * SuspensionRate * datTimeManager::GetSeconds());
			else
				push.Zero();
			InertialCS->ApplyContactForce(push, ContactMatrix.d, &gradient, &offset);
		}

		SlipVelocity = AngVelocity * Radius + LongVelocity;
		float wheelSpeed = AngVelocity * Radius;
		float absLat = fabsf(LatVelocity);
		float absLong = fabsf(LongVelocity);
		ComputeSlip(&SlipLat, LatVelocity, LongVelocity);
		ComputeSlip(&SlipLong, SlipVelocity, LongVelocity);

		// How far the tire may be bent before it slides
		float longScale = Sign(SlipVelocity) / TireSpringLong;
		longScale *= SuspensionForce;
		float latScale = Sign(LatVelocity) / TireSpringLat;
		latScale *= SuspensionForce;
		float latMove = datTimeManager::GetSeconds() * LatVelocity;
		float longMove = datTimeManager::GetSeconds() * SlipVelocity;
		float friction = StaticFric * GroundFriction;
		float longFriction = friction;
		float longLimit = friction * longScale;
		float absSlipLat = fabsf(SlipLat);
		float absSlipLong = fabsf(SlipLong);
		float longFraction;
		if (absSlipLong > OptimumSlipPercent
			&& (longMove > 0.0f ? TireDispLong < longLimit && longLimit - TireDispLong >= longMove
				: TireDispLong > longLimit && longLimit - TireDispLong <= longMove)) {
			longFraction = 0.0f;
		} else {
			longFriction = ComputeFriction(SlipLong, &longFraction);
			longLimit = longFriction * longScale;
		}
		float latFriction = friction;
		float latLimit = friction * latScale;
		float latFraction;
		if (absSlipLat > OptimumSlipPercent
			&& (latMove > 0.0f ? TireDispLat < latLimit && latLimit - TireDispLat >= latMove
				: TireDispLat > latLimit && latLimit - TireDispLat <= latMove)) {
			latFraction = 0.0f;
		} else {
			latFriction = ComputeFriction(SlipLat, &latFraction);
			latLimit = latFriction * latScale;
		}

		// The direction that slips more sets the friction of both.
		float slip = absSlipLong;
		bool isLong = true;
		if (SlipLat > slip) {
			slip = SlipLat;
			isLong = false;
		} else if (-SlipLat > slip) {
			slip = -SlipLat;
			isLong = false;
		}
		if (slip >= OptimumSlipPercent) {
			float lowest = isLong ? longFriction : latFriction;
			if (latFriction > lowest)
				latLimit = latScale * lowest;
			if (longFriction > lowest)
				longLimit = longScale * lowest;
			longFriction = lowest;
		} else {
			longFriction = friction;
		}

		float relax = fabsf(wheelSpeed) * datTimeManager::GetSeconds() * TireRelaxRate;
		float longSlide = 0.0f;
		float latSlide = 0.0f;
		bool longSticking, latSticking;
		MoveTire(&TireDispLong, longLimit, longMove, relax, &longSlide, &longSticking);
		MoveTire(&TireDispLat, latLimit, latMove, relax, &latSlide, &latSticking);
		float latRate = latSlide * datTimeManager::GetInvSeconds();
		TireForceLat = -(TireDispLat * TireSpringLat) - latRate * TireDampLat;
		float longRate = longSlide * datTimeManager::GetInvSeconds();
		TireForceLong = -(TireSpringLong * TireDispLong) - longRate * TireDampLong;

		float force2 = TireForceLat * TireForceLat + TireForceLong * TireForceLong;
		float limit2 = longFriction * SuspensionForce;
		limit2 *= limit2;
		if (force2 > limit2) {
			if ((!longSticking && absSlipLong > OptimumSlipPercent) || (!latSticking && absSlipLat > OptimumSlipPercent)) {
				float scale = -sqrtf(limit2 / (SlipVelocity * SlipVelocity + LatVelocity * LatVelocity));
				TireForceLat = scale * LatVelocity;
				TireForceLong = scale * SlipVelocity;
			} else {
				float scale = sqrtf(limit2 / force2);
				TireForceLat *= scale;
				TireForceLong *= scale;
			}
		}

		if (!longSticking) {
			if (!latSticking)
				Slip = Max(latFraction, longFraction);
			else
				Slip = longFraction;
		} else if (!latSticking) {
			Slip = latFraction;
		} else {
			Slip = 0.0f;
		}
		Sliding = Slip > 0.5f;
		RollingTorque = Radius * TireForceLong;

		// The ground holds the tire back.
		float drag = GroundDrag * SuspensionForce;
		float latDrag = TireDragCoefLat * LatVelocity;
		latDrag *= drag;
		latDrag *= absLat;
		latDrag = -latDrag;
		float longDrag = drag * TireDragCoefLong;
		longDrag *= LongVelocity;
		longDrag *= absLong;
		longDrag = -longDrag;
		longDrag *= GroundDepth + 1.0f;
		Vector3 force;
		force.Scale(ContactMatrix.a, latDrag + TireForceLat);
		force.AddScaled(ContactMatrix.c, -TireForceLong - longDrag);
		Vector3 reaction;
		reaction.Negate(force);
		if (PHSIM->ApplyForce(Contact.Inst->GetLevelIndex(), reaction, Contact.Position, InertialCS->GetMass()))
			force.Negate(reaction);
		force.AddScaled(ContactMatrix.b, SuspensionForce);
		InertialCS->ApplyCenterForce(force, ContactMatrix.d);
		Vector3 torque;
		torque.Cross(offset, force);
		torque.Multiply(CarSim->InertiaScale);
		InertialCS->AddTorque(torque);
	} else {
		OnGround = false;
		Slip = 0.0f;
		Sliding = false;
		TireDispLat = 0.0f;
		TireDispLong = 0.0f;
		RollingTorque = 0.0f;
		TireForceLong = 0.0f;
		TireForceLat = 0.0f;
	}

	if (CamberLimit > -1.0f && CamberLimit != 0.0f)
		CamberAngle = Sign(Center.x) * SuspensionDisp * CamberLimit;

	if (AxleLimit <= 0.0f) {
		Rotation = fmodf(AngVelocity * datTimeManager::GetSeconds() + Rotation, 2.0f * PI);
	} else {
		// On an axle it follows the ground.
		float angle = 0.0f;
		if (OnGround) {
			angle = -(float)(Asin(ContactMatrix.c.y) - Asin(WheelMatrix.c.y));
			angle = Clamp(angle, -AxleLimit, AxleLimit);
		}
		Approach(Rotation, angle, 4.0f, datTimeManager::GetSeconds());
	}

	WheelMatrix.d.AddScaled(WheelMatrix.a, Clamp(TireDispLat, -TireDispLimitLat, TireDispLimitLat) * -0.1f);
	WheelMatrix.d.AddScaled(WheelMatrix.b, SuspensionDisp - GetVisualDispVert());
}

// 0x0056E9F0
vehWheel::vehWheel()
{
	InertialCS = 0;
	CarSim = 0;
	Material = 0;
	NormalLoad = 5000.0f;
	SuspensionDampCoef = 0.1f;
	SuspensionFactor = 1.0f;
	SteeringLimit = 0.0f;
	SteeringOffset = 0.0f;
	CamberLimit = 0.0f;
	WobbleLimit = 0.0f;
	AxleLimit = 0.0f;
	HeightOffset = 0.0f;
	SuspensionLimit = 0.33f;
	SuspensionExtent = 0.33f;
	SuspensionClamp = 3.0f;
	TireDragCoefLat = 0.05f;
	TireDampCoefLat = 0.25f;
	TireDispLimitLat = 0.15f;
	TireDragCoefLong = 0.02f;
	TireDampCoefLong = 0.25f;
	TireDispLimitLong = 0.15f;
	Radius = 0.3f;
	Width = 0.1f;
	OptimumSlipPercent = 0.14f;
	StaticFric = 2.5f;
	SlidingFric = 2.2f;
	ProbeInnerSide = false;
	Center.Set(0.0f, 0.0f, 0.0f);
	InnerOffset = 0.0f;
	MaxBrakeTorque = 5000.0f;
	MaxHandbrakeTorque = 5000.0f;
	BrakeCoef = 1.0f;
	HandbrakeCoef = 1.0f;
	GroundEffect = 1.0f;
	Reset();
}

// 0x0056D150
vehWheel::~vehWheel()
{
}

// 0x0056D160
void vehWheel::Reset()
{
	SuspensionDisp = 0.0f;
	SuspensionRate = 0.0f;
	PushRate = 0.0f;
	RollingTorque = 0.0f;
	Unknown17C = 0.0f;
	CamberAngle = 0.0f;
	Rotation = 0.0f;
	SteeringAngle = 0.0f;
	BrakeTorque = 0.0f;
	AngVelocity = 0.0f;
	BumpDistance = 0.0f;
	TireDispLat = 0.0f;
	TireDispLong = 0.0f;
	SlipLat = 0.0f;
	SlipLong = 0.0f;
	TireForceLong = 0.0f;
	TireForceLat = 0.0f;
	SuspensionForce = 0.0f;
	ContactMatrix.Identity();
	Slip = 0.0f;
	Sliding = false;
	OnGround = false;
	Hit = false;
	ProbeInnerSide = false;
	Contact.Normal.Set(0.0f, 0.0f, 0.0f);
	Contact.Inst = 0;
	Bump = 0.0f;
	GroundFriction = 1.0f;
	GroundDrag = 0.0f;
	GroundDepth = 0.0f;
	GroundHeight = 0.0f;
	GroundWidth = 0.0f;
	LatVelocity = 0.0f;
	LongVelocity = 0.0f;
	VertVelocity = 0.0f;
	SlipVelocity = 0.0f;
}

// 0x0056ECA0
void vehWheel::Init(vehSim *carSim, const char *baseName, const char *name, phInertialCS *inertialCS)
{
	CarSim = carSim;
	InertialCS = inertialCS;

	Matrix34 pivot;
	GetPivot(pivot, baseName, name);
	Center = pivot.d;

	char fullName[64];
	formatf(fullName, sizeof(fullName), "%s_%s", baseName, name);
	phArchetype *archetype = phArchetypeMgr::GetInstance()->GetArchetype(fullName, true, 0, 1);
	if (archetype) {
		Vector3 min, max;
		min.Set(archetype->Bound->Min);
		max.Set(archetype->Bound->Max);
		Radius = fabsf((max.y - min.y) * 0.5f);
		Width = max.x - min.x;
	} else {
		Radius = Center.y;
		Width = 0.25f;
	}
	ComputeConstants();

	WheelMatrix.Identity3x3();
	WheelMatrix.d = Center;
	WheelMatrix.d.y += HeightOffset;
	WheelMatrix.Dot(CarSim->GetMatrix());
}

// The load that the wheel carries at rest, from the place of the center of gravity.
// 0x0056EAF0
void vehWheel::ComputeConstants()
{
	if (fabsf(Center.x) > Width)
		InnerOffset = Sign(Center.x) * Width * 0.5f;
	else
		InnerOffset = 0.0f;

	InvOptimumSlip2 = 1.0f / (OptimumSlipPercent * OptimumSlipPercent);

	float load;
	if (CarSim) {
		load = CarSim->GetInst()->Archetype->GetGravityScale() * CarSim->Collider->InertialCS->GetMass() * GRAVITY;
		float z = Center.z;
		if (ShiftCenter)
			z += CarSim->ModelOffset.z;
		load *= fabsf(z - -CarSim->CenterOfMass.z) / (2.0f * fabsf(z));
		float x = fabsf(Center.x);
		if (x > Width)
			load *= fabsf(CarSim->CenterOfMass.x + Center.x) / (2.0f * x);
	} else {
		load = CarSim->GetInst()->Archetype->GetGravityScale() * InertialCS->GetMass() * GRAVITY;
		float z = fabsf(Center.z);
		load *= z / (z + z);
		if (fabsf(Center.x) > 0.01f)
			load *= 0.5f;
	}
	SetNormalLoad(load);
}

// 0x0056D290
void vehWheel::SetNormalLoad(float load)
{
	NormalLoad = load;
	if (SuspensionFactor < 0.75f)
		SuspensionFactor = 0.75f;

	float inv = 1.0f / ((SuspensionLimit + SuspensionExtent) * SuspensionExtent);
	float scale = SuspensionFactor * SuspensionExtent + SuspensionLimit;
	float spring = scale * inv * load;
	SuspensionSpring = spring;
	if (fabsf(spring) > 0.000001f) {
		SuspensionStiffening = ((SuspensionFactor - 1.0f) * inv * load) / spring;
		SuspensionDamp = 2.0f * (sqrtf(spring * load) * SuspensionDampCoef);
	} else {
		SuspensionDamp = 0.0f;
		SuspensionStiffening = (SuspensionFactor - 1.0f) / scale;
	}

	float mass = -(NormalLoad / (CarSim->Collider->Inst->Archetype->GetGravityScale() * -GRAVITY));
	float doubleLoad = 2.0f * NormalLoad;
	TireSpringLong = doubleLoad / TireDispLimitLong;
	TireDampLong = 2.0f * (sqrtf(TireSpringLong * mass) * TireDampCoefLong);
	TireSpringLat = doubleLoad / TireDispLimitLat;
	TireDampLat = 2.0f * (sqrtf(TireSpringLat * mass) * TireDampCoefLat);

	float torque = StaticFric * Radius * NormalLoad;
	MaxBrakeTorque = torque * BrakeCoef;
	MaxHandbrakeTorque = torque * HandbrakeCoef;
}

// The friction at a slip. slipFraction becomes 0.5 at the optimum and 1 when the wheel slides.
// 0x0056D3F0
float vehWheel::ComputeFriction(float slip, float *slipFraction)
{
	slip = fabsf(slip);
	float sliding = SlidingFric * GroundFriction;
	float peak = StaticFric * GroundFriction;
	float friction = peak * (2.0f * OptimumSlipPercent - slip) * InvOptimumSlip2 * slip;
	if (slip > OptimumSlipPercent) {
		*slipFraction = (slip - OptimumSlipPercent) * 0.5f / (1.0f - OptimumSlipPercent) + 0.5f;
		return Max(friction, sliding);
	}
	*slipFraction = slip / OptimumSlipPercent * 0.5f;
	return friction;
}

// 0x0056D4A0
void vehWheel::ComputeSlip(float *slip, float velocity, float speed)
{
	speed = fabsf(speed);
	if (velocity == 0.0f)
		*slip = 0.0f;
	else if (fabsf(velocity) < speed)
		*slip = velocity / speed;
	else
		*slip = Sign(velocity);
}

// Places the wheel and the probe. vehSim calls it before it tests the probes.
// 0x0056D870
void vehWheel::PlaceProbe()
{
	const Matrix34 &matrix = CarSim ? CarSim->GetMatrix() : InertialCS->Matrix;

	if (SteeringLimit != 0.0f) {
		WheelMatrix.MakeRotateY(SteeringAngle);
		WheelMatrix.d = Center;
		WheelMatrix.d.x -= InnerOffset;
		WheelMatrix.d.AddScaled(WheelMatrix.a, InnerOffset);
	} else {
		WheelMatrix.Identity3x3();
		WheelMatrix.d = Center;
	}
	WheelMatrix.d.y += HeightOffset;
	WheelMatrix.Dot(matrix);

	Vector3 start, end;
	start.AddScaled(WheelMatrix.d, matrix.b, SuspensionLimit + 0.5f);
	end.AddScaled(WheelMatrix.d, matrix.b, -(Radius * 1.414f + SuspensionExtent));
	if (ProbeInnerSide) {
		Vector3 offset;
		offset.Scale(WheelMatrix.a, InnerOffset);
		start.Add(offset);
		end.Add(offset);
	}
	Probe.Set(start, end);
}

// 0x0056DA50
float vehWheel::GetBumpDisplacement(float distance)
{
	if (!Material || Material->Height == 0.0f)
		return 0.0f;
	BumpDistance += (irand() * (1.0f / 32768.0f) + 0.618f) * datTimeManager::GetSeconds() * distance;
	BumpDistance = fmodf(BumpDistance, Material->Width);
	return Mul(sin(BumpDistance / Material->Width * (2.0f * PI)), Material->Height);
}

// Moves the tire over the ground. At the limit it slides back, and slide becomes 0.
// 0x0056DB00
void vehWheel::MoveTire(float *disp, float limit, float move, float relax, float *slide, bool *sticking)
{
	float newDisp;
	if (move >= 0.0f) {
		newDisp = *disp + move;
		if (limit >= newDisp) {
			*disp = newDisp;
			*slide = move;
			*sticking = true;
		} else {
			newDisp = *disp - relax;
			if (limit > newDisp)
				newDisp = limit;
			*disp = newDisp;
			*slide = 0.0f;
			*sticking = false;
		}
	} else {
		newDisp = *disp + move;
		if (limit <= newDisp) {
			*disp = newDisp;
			*slide = move;
			*sticking = true;
		} else {
			newDisp = relax + *disp;
			if (limit < newDisp)
				newDisp = limit;
			*disp = newDisp;
			*slide = 0.0f;
			*sticking = false;
		}
	}
}

// 0x0056E6A0
void vehWheel::SetInputs(float steering, float brakes, float handbrake)
{
	SteeringAngle = -(steering * SteeringLimit);
	SteeringAngle = (1.0f - SteeringAngle * SteeringOffset * Sign(Center.x)) * SteeringAngle;
	BrakeTorque = brakes * MaxBrakeTorque + handbrake * MaxHandbrakeTorque;
}

// Brakes with a part of the largest friction, whatever BrakeCoef is.
// 0x0056E720
void vehWheel::BrakeWithFriction(float scale)
{
	BrakeTorque = StaticFric * NormalLoad * Radius * scale;
}

// 0x0056D0F0
float vehWheel::GetVisualDispVert()
{
	return Clamp((Radius * 0.05f) / NormalLoad * SuspensionForce, 0.0f, Radius * 0.2f);
}

// 0x0056E740
void vehWheel::CopyVars(const vehWheel *wheel)
{
	SuspensionDampCoef = wheel->SuspensionDampCoef;
	SuspensionLimit = wheel->SuspensionLimit;
	SuspensionExtent = wheel->SuspensionExtent;
	SuspensionClamp = wheel->SuspensionClamp;
	SuspensionFactor = wheel->SuspensionFactor;
	SteeringLimit = wheel->SteeringLimit;
	CamberLimit = wheel->CamberLimit;
	WobbleLimit = wheel->WobbleLimit;
	AxleLimit = wheel->AxleLimit;
	SteeringOffset = wheel->SteeringOffset;
	BrakeCoef = wheel->BrakeCoef;
	HandbrakeCoef = wheel->HandbrakeCoef;
	Radius = wheel->Radius;
	Width = wheel->Width;
	TireDispLimitLong = wheel->TireDispLimitLong;
	TireDampCoefLong = wheel->TireDampCoefLong;
	TireDragCoefLong = wheel->TireDragCoefLong;
	TireDispLimitLat = wheel->TireDispLimitLat;
	TireDampCoefLat = wheel->TireDampCoefLat;
	TireDragCoefLat = wheel->TireDragCoefLat;
	OptimumSlipPercent = wheel->OptimumSlipPercent;
	StaticFric = wheel->StaticFric;
	SlidingFric = wheel->SlidingFric;
}

// 0x0056E800
void vehWheel::FileIO(datParser &parser)
{
	parser.AddValue("SuspensionExtent", &SuspensionExtent);
	parser.AddValue("SuspensionLimit", &SuspensionLimit);
	parser.AddValue("SuspensionFactor", &SuspensionFactor);
	parser.AddValue("SuspensionDampCoef", &SuspensionDampCoef);
	parser.AddValue("SuspensionClamp", &SuspensionClamp);
	parser.AddValue("SteeringLimit", &SteeringLimit);
	parser.AddValue("SteeringOffset", &SteeringOffset);
	parser.AddValue("BrakeCoef", &BrakeCoef);
	parser.AddValue("HandbrakeCoef", &HandbrakeCoef);
	parser.AddValue("CamberLimit", &CamberLimit);
	parser.AddValue("WobbleLimit", &WobbleLimit);
	parser.AddValue("AxleLimit", &AxleLimit);
	parser.AddValue("TireDispLimitLong", &TireDispLimitLong);
	parser.AddValue("TireDampCoefLong", &TireDampCoefLong);
	parser.AddValue("TireDragCoefLong", &TireDragCoefLong);
	parser.AddValue("TireDispLimitLat", &TireDispLimitLat);
	parser.AddValue("TireDampCoefLat", &TireDampCoefLat);
	parser.AddValue("TireDragCoefLat", &TireDragCoefLat);
	parser.AddValue("OptimumSlipPercent", &OptimumSlipPercent);
	parser.AddValue("StaticFric", &StaticFric);
	parser.AddValue("SlidingFric", &SlidingFric);
}

// 0x0056EDE0
void vehWheel::ComputeDwtdw(float torque, float *slope, float *limit, float *slipSlope)
{
	const Matrix34 &matrix = CarSim ? CarSim->GetMatrix() : InertialCS->Matrix;

	bool steep = false;
	float cosAngle = 1.0f;
	if (Hit) {
		cosAngle = Contact.Normal.Dot(matrix.b);
		if (cosAngle < 0.0f || fabsf(Contact.Normal.y) < MinNormalY * 0.5f) {
			Hit = false;
		} else {
			ContactMatrix.d = Contact.Position;
			ContactMatrix.b = Contact.Normal;
			ContactMatrix.c.Cross(WheelMatrix.a, ContactMatrix.b);
			float mag2 = ContactMatrix.c.Length2();
			if (mag2 >= 0.0f) {
				ContactMatrix.c.Scale(1.0f / sqrtf(mag2));
				ContactMatrix.a.Cross(ContactMatrix.b, ContactMatrix.c);
				if (fabsf(Contact.Normal.y) < MinNormalY)
					steep = true;
			} else {
				Hit = false;
			}
		}
	}

	if (Hit) {
		Vector3 velocity;
		InertialCS->GetLocalFilteredVelocity2(Contact.Position, velocity);
		phCollider *collider = PHLEVEL->GetCollider(Contact.Inst->LevelIndex);
		if (collider) {
			Vector3 groundVelocity;
			if (collider->InertialCS)
				collider->InertialCS->GetLocalVelocity(Contact.Position, groundVelocity, Contact.Part);
			else
				groundVelocity.Zero();
			velocity.Subtract(groundVelocity);
		} else {
			Vector3 groundVelocity;
			Contact.Inst->GetLocalVelocity(Contact.Position, groundVelocity);
			velocity.Subtract(groundVelocity);
		}
		LatVelocity = velocity.Dot(ContactMatrix.a);
		Vector3 forward;
		forward.Negate(ContactMatrix.c);
		LongVelocity = Dot132(velocity, forward);
		VertVelocity = velocity.Dot(ContactMatrix.b);
		SlipVelocity = AngVelocity * Radius + LongVelocity;

		const phMaterial *material = PHLEVEL->GetMaterial(&Contact);
		if (!material || material->Type != lvlMaterial::TYPE)
			material = lvlMaterialMgr::Default;
		Material = static_cast<const lvlMaterial *>(material);

		float bumpRate = 0.0f;
		if (Material) {
			float oldBump = Bump;
			float speed = sqrtf(LatVelocity * LatVelocity + LongVelocity * LongVelocity);
			if (speed > 1.0f && BumpSpeedPower != 1.0f)
				speed = (float)pow(speed, BumpSpeedPower);
			Bump = GetBumpDisplacement(speed);
			bumpRate = (Bump - oldBump) * datTimeManager::GetInvSeconds();
			GroundDrag = Material->GetDrag();
			GroundFriction = Material->GetFriction();
			GroundDepth = Material->GetDepth();
			GroundHeight = Material->GetHeight();
			GroundWidth = Material->GetWidth();
		} else {
			Bump = 0.0f;
			GroundDrag = 0.0f;
			GroundFriction = 1.0f;
			GroundDepth = 0.0f;
			GroundHeight = 0.0f;
			GroundWidth = 1.0f;
		}

		if (steep)
			GroundFriction = 0.0f;
		if (GroundFriction > 0.0f) {
			if (GroundEffect < 1.0f)
				GroundFriction = (1.0f - GroundEffect) * (1.0f - GroundFriction) + GroundFriction;
			else
				GroundFriction = GroundFriction / GroundEffect;
		}
		GroundFriction = WeatherFriction * GroundFriction;
		float friction = GroundFriction * StaticFric;

		float tilt = Min(WheelMatrix.c.Dot(ContactMatrix.c), ContactMatrix.a.Dot(WheelMatrix.a));
		CalcSuspensionForce(ComputeSuspensionDisp(Contact.Distance, tilt), true, cosAngle, bumpRate);

		float disp = SuspensionDisp - Radius;
		ContactMatrix.d.AddScaled(WheelMatrix.d, WheelMatrix.b, disp - GetVisualDispVert());

		float gripSlope = (datTimeManager::GetInvSeconds() * TireDampLong + TireSpringLong) * Radius * Radius;
		float speed = fabsf(LongVelocity);
		float maxSlope, tireSlope;
		bool grips;
		if (speed < 0.0000001f) {
			grips = true;
			tireSlope = gripSlope;
		} else {
			maxSlope = (((1.0f / OptimumSlipPercent) / speed) * SuspensionForce * friction) * Radius * Radius;
			if (gripSlope <= maxSlope) {
				grips = true;
				tireSlope = gripSlope;
			} else {
				grips = false;
				tireSlope = maxSlope;
			}
		}
		if (grips) {
			float slipSpeed = datTimeManager::GetInvSeconds() * SuspensionForce * friction / (TireSpringLong * Radius);
			if (torque < 0.0f) {
				if (-slipSpeed > AngVelocity) {
					*limit = -slipSpeed;
					*slipSlope = gripSlope;
				} else if (AngVelocity < slipSpeed) {
					*limit = slipSpeed;
					*slipSlope = 0.0f;
				} else {
					*limit = 1e8f;
					*slipSlope = gripSlope;
				}
			} else {
				if (slipSpeed < AngVelocity) {
					*limit = slipSpeed;
					*slipSlope = gripSlope;
				} else if (-slipSpeed < AngVelocity) {
					*limit = -slipSpeed;
					*slipSlope = 0.0f;
				} else {
					*limit = -1e9f;
					*slipSlope = gripSlope;
				}
			}
		} else {
			float rolling = -(LongVelocity / Radius);
			float low = (1.0f - OptimumSlipPercent) * rolling;
			float high = (OptimumSlipPercent + 1.0f) * rolling;
			float current = (1.0f - Clamp(SlipLong, -OptimumSlipPercent, OptimumSlipPercent)) * rolling;
			float nearSpeed, farSpeed;
			if (low > high) {
				nearSpeed = Max(rolling, current);
				farSpeed = Min(rolling, current);
			} else {
				nearSpeed = Min(rolling, current);
				farSpeed = Max(rolling, current);
			}
			if (torque < 0.0f) {
				if (LongVelocity > 0.0f) {
					if (farSpeed > AngVelocity) {
						*limit = farSpeed;
						*slipSlope = maxSlope;
					} else if (AngVelocity < low) {
						*limit = low;
						*slipSlope = 0.0f;
					} else {
						*limit = 1e11f;
						*slipSlope = maxSlope;
					}
				} else {
					if (AngVelocity < nearSpeed) {
						*limit = nearSpeed;
						*slipSlope = maxSlope;
					} else if (AngVelocity < high) {
						*limit = high;
						*slipSlope = 0.0f;
					} else {
						*limit = 1e11f;
						*slipSlope = maxSlope;
					}
				}
			} else {
				if (LongVelocity > 0.0f) {
					if (AngVelocity > nearSpeed) {
						*limit = nearSpeed;
						*slipSlope = maxSlope;
					} else if (AngVelocity > high) {
						*limit = high;
						*slipSlope = 0.0f;
					} else {
						*limit = -1e11f;
						*slipSlope = maxSlope;
					}
				} else {
					if (farSpeed < AngVelocity) {
						*limit = farSpeed;
						*slipSlope = maxSlope;
					} else if (AngVelocity > low) {
						*limit = low;
						*slipSlope = 0.0f;
					} else {
						*limit = -1e11f;
						*slipSlope = maxSlope;
					}
				}
			}
		}
		if (0.0f == *slipSlope)
			*slope = tireSlope;
		else
			*slope = 0.0f;
		if (SuspensionForce == 0.0f)
			Hit = false;
	}

	if (!Hit) {
		CalcSuspensionForce(-SuspensionExtent, false, 0.0f, 0.0f);
		*slipSlope = 0.0f;
		*slope = 0.0f;
		*limit = Sign(torque) * -1e10f;
		ContactMatrix.Set(WheelMatrix);
		ContactMatrix.d.SubtractScaled(WheelMatrix.b, Radius);
	}
}

