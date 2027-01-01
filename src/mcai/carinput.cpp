// The file name and the names are ours.
#include "mcai/carinput.h"
#include <math.h>
#include "data/timemgr.h"
#include "mcgame/car.h"
#include "mcgame/cardamage.h"
#include "mcgame/cardriver.h"
#include "mcgame/carpickups.h"
#include "mcgame/input.h"
#include "ph/impact.h"
#include "vector/mathutil.h"
#include "vehicle/aero.h"
#include "vehicle/transmission.h"
#include "vehicle/wheel.h"


static float HitRate = 2.0f;                             // 0x00662974
static float HitEndRate = 1.0f;
static float HitAeroScale = 0.7f;
static float TurnRadius = 3.0f;
static float TurnRadiusPerSpeed = 0.1f;
static float ReverseRadiusScale = 1.1f;
static float SpeedUpScale = 2.0f;
static float SlowDownScale = 20.0f;
static float MaxSteering = 1.0f;
static float Unknown662998 = 0.95f;
static float SteeringBackRate = 4.0f;
static float SteeringRate = 6.0f;
static float BrakesOnRate = 2.0f;
static float BrakesOffRate = 30.0f;
static float HandbrakeRate = 10.0f;
static float ThrottleRate = 35.0f;

// 0x004BBA10
void aiCarInput::Reset()
{
	Goal.Clear();
	Throttle = 0.0f;
	Brakes = 0.0f;
	ThrottleLimit = 1.0f;
	Handbrake = 1.0f;
	TurnRadiusScale = 1.0f;
	Steering = 0.0f;
	Gear = 1;
	GearTime = 0.0f;
	ReverseTime = 1.666f;
	HitAmount = 0.0f;
	for (int i = 0; i < NumPoints; i++)
		Points[i].Set(0.0f, 0.0f, 0.0f);
	UseSST = false;
	UseNitro = false;
	UsePowerup = 0;
	Burnout = false;
	Unknown115 = false;
	HandbrakeAllowed = true;
}


// 0x004BBAA0
void aiCarInput::Impact(const phImpact *impact, const phInst *other)
{
	if (other && CarSim->Speed > 25.0f && other->Archetype && (other->Archetype->TypeFlags & 0x800)) {
		Vector3 offset;
		offset.Subtract(other->Matrix.d, CarSim->GetICS()->Matrix.d);
		float behind = offset.FlatDot(CarSim->GetICS()->Matrix.c);
		float side = fabsf(impact->GetTotalImpulse(other).FlatDot(CarSim->Collider->InertialCS->GetMatrix().a));
		if ((Car->GetSim()->IsBike() || behind > 1.0f) && side > 100.0f) {
			float rate = (Clamp((CarSim->Speed - 90.0f * MPH) * (1.0f / (90.0f * MPH)), 0.0f, 1.0f) + 1.0f) * HitRate;
			if (Car->GetSim()->IsBike())
				rate *= 5.0f;
			Approach(HitAmount, 1.0f, rate, datTimeManager::GetSeconds());
			if (Car->GetSim()->IsBike() && HitAmount > 0.5f) {
				Vector3 push = impact->GetTotalImpulse(other);
				if (Car->Driver)
					Car->Driver->Virtual2C(&push);
				Car->GetSim()->SetMode(vehCarSim::MODE_WIPEOUT);
				Car->GetDamage()->Unknown60 = Car->GetDamage()->WipeoutDelay;
			}
		}
	}
}

// 0x004BBC40
void aiCarInput::SetRaceLine(int raceLine)
{
	RaceLine = raceLine;
}

// 0x004BBC50
void aiCarInput::SetGoal(const aiDriveGoal &goal)
{
	Goal.Copy(goal);
}

// 0x004BBC60
float GetSteering(const carAIInfo *info, bool scale, float speed, float angle, float maxSteering)
{
	float steering = fabsf(angle) * info->SteerScalar;
	if (steering < 0.0f)
		steering = 0.0f;
	else if (steering > maxSteering)
		steering = maxSteering;
	if (scale && speed > 13.4112f)
		steering = (float)pow(steering, info->SteerGamma);
	return Sign(angle) * steering;
}


inline void GetCurvePoint(const Vector3 &a, const Vector3 &b, float t, Vector3 &point)
{
	float t2 = t * t;
	point.x = (a.x * t + b.x) * t2;
	point.y = (a.y * t + b.y) * t2 + 0.5f;
	point.z = (a.z * t + b.z) * t2;
}

inline void GetCurveDirection(const Vector3 &a, const Vector3 &b, float t, Vector3 &direction)
{
	float t2 = t * t;
	direction.x = a.x * t2 * 3.0f + b.x * t * 2.0f;
	direction.y = a.y * t2 * 3.0f + b.y * t * 2.0f;
	direction.z = a.z * t2 * 3.0f + b.z * t * 2.0f;
}

// 0x004BBD10
void FUN_004bbd10(const Vector3 &from, const Vector3 &to, const Vector3 &direction, Vector3 &firstDirection, Vector3 *left, Vector3 *right)
{
	Vector3 tangent(0.0f, 0.0f, 0.0f);
	Vector3 way(to);
	way.Subtract(from);
	float length = way.Mag();
	if (length > 1.0f) {
		tangent = direction;
		way.InvScale(length);
		float t = 0.02f * length;
		tangent.Scale((t * (float)exp(-t) * 2.7182818f + 0.25f) * length * 1.25f);
	}
	Vector3 a;
	a.Scale(way, -2.0f * length);
	a.Add(tangent, a);
	Vector3 b;
	length *= 3.0f;
	b.Scale(way, length);
	b.Subtract(tangent);
	firstDirection.x = (a.x * 0.01f + b.x) * 0.0001f;
	firstDirection.y = (a.y * 0.01f + b.y) * 0.0001f;
	firstDirection.z = (a.z * 0.01f + b.z) * 0.0001f;
	float mag2 = (firstDirection.x * firstDirection.x + firstDirection.y * firstDirection.y) + firstDirection.z * firstDirection.z;
	if (mag2 > 1e-12f)
		firstDirection.Scale(mag2 != 0.0f ? 1.0f / sqrtf(mag2) : 0.0f);
	if (left) {
		left[0].Set(0.0f, 0.5f, 0.0f);
		for (int i = 1; i < aiCarInput::NumPoints; i++) {
			GetCurvePoint(a, b, i * (1.0f / 11.0f), left[i]);
		}
	}
	if (right) {
		right[0] = firstDirection;
		for (int i = 1; i < aiCarInput::NumPoints; i++) {
			GetCurveDirection(a, b, i * (1.0f / 11.0f), right[i]);
			right[i].Normalize();
		}
	}
}


// 0x004BC0C0
bool aiCarInput::CanReach(const Vector3 &position)
{
	const Matrix34 &matrix = CarSim->Collider->GetMatrix();
	float radius = (CarSim->GetSpeed() * TurnRadiusPerSpeed + TurnRadius) * TurnRadiusScale;
	float axle = CarSim->WheelBackLeft->Center.z;
	float radius2 = radius * radius;
	float side = sqrtf(radius2 - axle * axle);
	Vector3 offset(position);
	offset.Subtract(matrix.d);
	Vector3 back;
	back.Scale(matrix.c, axle);
	offset.Subtract(back);
	if (offset.x * matrix.c.x + offset.z * matrix.c.z < 0.0f) {
		Vector3 right(matrix.a);
		Vector3 left(matrix.a);
		right.Scale(side);
		left.Scale(-side);
		return offset.FlatDist2(right) > radius2 && offset.FlatDist2(left) > radius2;
	}
	float reach = radius + side;
	return offset.x * offset.x + offset.z * offset.z > reach * reach;
}

// 0x004BC220
aiCarInput::aiCarInput(mcCar *car) : vehInput(0)
{
	Car = car;
	CarSim = car->GetSim();
	Device = -1;
	Reset();
}


inline float AddSpeed2(float speed, float speed2)
{
	return speed * speed + speed2;
}

// Towards the goal with one speed upwards and with another one downwards.
inline bool Approach(float &value, float goal, float upRate, float downRate, float seconds)
{
	return Approach(value, goal, value < goal ? upRate : downRate, seconds);
}

// 0x004BC270
void aiCarInput::UpdateDriving()
{
	const carAIInfo *info = CarSim->AIInfo;
	const Matrix34 &matrix = CarSim->Collider->GetMatrix();
	const Vector3 &position = matrix.d;
	const Vector3 &goal = Goal.Position;
	Vector3 velocity(position);
	velocity.Subtract(CarSim->Collider->LastMatrix.d);
	velocity.Scale(datTimeManager::GetInvSeconds());
	Points[0] = position;
	float speed = velocity.Mag();
	for (int i = 1; i < NumPoints; i++)
		Points[i] = goal;
	Vector3 direction;
	direction.x = goal.x - position.x;
	float up = goal.y - position.y;
	direction.z = goal.z - position.z;
	float distance = sqrtf(direction.x * direction.x + up * up + direction.z * direction.z);
	if (distance > 0.000001f) {
		float scale = 1.0f / distance;
		direction.x *= scale;
		direction.z *= scale;
		up *= scale;
	}

	float brakes = 0.0f;
	float handbrake = 0.0f;
	float steering = 0.0f;
	float throttle = 0.0f;
	short oldGear = Gear;
	short gear = oldGear;
	if (distance < 1.0f) {
		brakes = 1.0f;
		if (speed < 8.9408f)
			gear = 1;
	} else if (CanReach(goal) && ReverseTime > 0.666f) {
		TurnRadiusScale = 1.0f;
		if (oldGear < 2) {
			gear = 2;
			GearTime = 0.0f;
		} else {
			GearTime += datTimeManager::GetSeconds();
		}
		if (velocity.Dot(matrix.c) > 0.89408f) {
			brakes = 1.0f;
		} else {
			FUN_004bbd10(position, goal, Goal.Direction, direction, Points, 0);
			for (int i = 0; i < NumPoints; i++)
				Points[i].Add(position);
			float side = Clamp(-(direction.z * matrix.c.x - direction.x * matrix.c.z), -1.0f, 1.0f);
			steering = ::GetSteering(info, HandbrakeAllowed, speed, (float)asin(side), MaxSteering);
			float speedUp = AddSpeed2(Goal.Speed, SpeedUpScale * distance * 0.89408f);
			float slowDown = AddSpeed2(Goal.Speed, SlowDownScale * distance * 0.89408f);
			if (speed * speed > slowDown) {
				if (slowDown <= 0.0f)
					brakes = 1.0f;
				else
				{
					brakes = (speed - sqrtf(slowDown)) * 0.2f;
					if (brakes < 0.0f)
						brakes = 0.0f;
					else if (brakes > 1.0f)
						brakes = 1.0f;
				}
			} else if (speed * speed < speedUp && GearTime > 0.0f) {
				if (speedUp <= 0.0f || Goal.Speed > 24.5872f)
					throttle = 1.0f;
				else
				{
					throttle = (sqrtf(speedUp) - speed) * 0.666f;
					if (throttle < 0.0f)
						throttle = 0.0f;
					else if (throttle > 1.0f)
						throttle = 1.0f;
				}
			}
			bool isFast = speed > (70.0f * MPH);
			bool isFar = Goal.Unknown34 > 10.0f;
			bool isAcross = fabsf(Car->GetBackward().Dot(Goal.Unknown28)) < 0.91f;
			Vector3 right(Goal.Unknown28.z, 0.0f, -Goal.Unknown28.x);
			bool isSame = SameSign(steering, -right.DotProduct(Car->GetBackward()));
			if (!Car->GetSim()->IsBike() && isFast && isFar && isAcross && isSame && fabsf(steering) > 0.1f) {
				handbrake = 1.0f;
				steering = info->HandbrakeSteerMultiplier * steering;
			}
		}
	} else {
		TurnRadiusScale = ReverseRadiusScale;
		if (velocity.Dot(matrix.c) > -0.44704f) {
			steering = ::GetSteering(info, HandbrakeAllowed, speed, (float)asin(Clamp(direction.z * matrix.c.x - direction.x * matrix.c.z, -1.0f, 1.0f)), MaxSteering);
			if (oldGear > 0) {
				gear = 0;
				GearTime = 0.0f;
				ReverseTime = 0.0f;
			} else {
				GearTime += datTimeManager::GetSeconds();
				ReverseTime += datTimeManager::GetSeconds();
			}
			if (GearTime > 0.0f)
				throttle = 0.5f;
		} else {
			steering = ::GetSteering(info, HandbrakeAllowed, speed, (float)asin(Clamp(-(direction.z * matrix.c.x - direction.x * matrix.c.z), -1.0f, 1.0f)), MaxSteering);
			if (oldGear > 1) {
				gear = 1;
				GearTime = 0.0f;
			}
			brakes = 1.0f;
		}
	}

	float seconds = datTimeManager::GetSeconds();
	if ((Steering - steering) * Steering < 0.0f)
		Approach(Steering, steering, SteeringBackRate, seconds);
	else
		Approach(Steering, steering, SteeringRate, seconds);
	if (HitAmount > 0.1f)
		Approach(Steering, 0.0f, 5.0f, seconds);
	if (HitAmount > 0.5f)
		CarSim->Aero->Scale = HitAeroScale;
	Approach(Brakes, brakes, BrakesOnRate, BrakesOffRate, seconds);
	if (Handbrake != handbrake)
		Approach(Handbrake, handbrake, HandbrakeRate, seconds);
	if (Throttle != throttle)
		Approach(Throttle, throttle, ThrottleRate, seconds);
	Gear = gear;
}

// 0x004BCAE0
void aiCarInput::Update()
{
	if (Burnout) {
		CarSim->Throttle = 1.0f;
		Steering = 0.0f;
		CarSim->Steering = 0.0f;
		CarSim->Handbrake = 1.0f;
		CarSim->Brakes = 0.0f;
		Gear = 2;
		CarSim->Transmission->SetCurrentGear(2);
		CarSim->Transmission->GearTime = 0.0f;
		return;
	}
	if (Unknown115) {
		CarSim->Throttle = 1.0f;
		CarSim->Steering = 0.0f;
		CarSim->Handbrake = 0.0f;
		CarSim->Brakes = 1.0f;
		Gear = 1;
		CarSim->Transmission->SetCurrentGear(1);
		CarSim->Transmission->GearTime = 0.0f;
		return;
	}
	int gear = Gear;
	UpdateDriving();
	if (Gear != gear)
		CarSim->SetGear(Gear - 1);
	if (CarSim->SSTurbo->Active)
		Throttle = Min(Throttle, 0.7f);
	CarSim->Throttle = Min(Throttle, ThrottleLimit);
	CarSim->Steering = Steering;
	CarSim->Handbrake = Handbrake;
	CarSim->Brakes = Brakes;
	if (UseSST && fabsf(Steering) <= 0.01f && Throttle >= 0.99f) {
		Flags |= mcInput::FLAG_TURBO;
		UseSST = false;
	}
	if ((Flags & mcInput::FLAG_TURBO) && CarSim->SSTurbo) {
		CarSim->SSTurbo->Activate();
		Flags &= ~mcInput::FLAG_TURBO;
	}
	if (UseNitro) {
		Flags |= mcInput::FLAG_NITRO;
		UseNitro = false;
	}
	if ((Flags & mcInput::FLAG_NITRO) && CarSim->Nitro) {
		CarSim->Nitro->Activate();
		Flags &= ~mcInput::FLAG_NITRO;
	}
	if (UsePowerup) {
		Flags |= mcInput::FLAG_POWERUP;
		if (UsePowerup < 0)
			Flags |= mcInput::FLAG_POWERUP_BACKWARDS;
		UsePowerup = 0;
	}
	if ((Flags & mcInput::FLAG_POWERUP) && Car->Pickups) {
		Car->Pickups->UsePowerup((Flags & mcInput::FLAG_POWERUP_BACKWARDS) != 0);
		Flags &= ~mcInput::FLAG_POWERUP;
	}
	if (CarSim->AirTime > 0.01f && Goal.Unknown24) {
		Pitch = Clamp(CarSim->GetICS()->GetMatrix().c.y * 10.0f, -1.0f, 1.0f);
		Roll = Clamp(Steering * 2.0f, -1.0f, 1.0f);
		Flags |= mcInput::FLAG_WEIGHT_TRANSFER;
	} else if (Car->GetSim()->IsBike()) {
		Handbrake = 0.0f;
		float steering = fabsf(Steering);
		if (steering > 0.5f) {
			Roll = Clamp(Steering, -1.0f, 1.0f);
			Flags |= mcInput::FLAG_WEIGHT_TRANSFER;
		} else {
			Flags &= ~mcInput::FLAG_WEIGHT_TRANSFER;
			Roll = 0.0f;
			Pitch = 0.0f;
			if (Unknown116 && steering < 0.075f && Throttle >= 1.0f && CarSim->Speed > 10.0f && CarSim->Speed < 50.0f) {
				Pitch = -Clamp((float)(-45.0f * 0.01745f - asin(CarSim->GetMatrix().c.y)) * 2.0f, -1.0f, 1.0f);
				Flags |= mcInput::FLAG_WEIGHT_TRANSFER;
			// A mistake of the original: the bracket stands in the wrong place.
			} else if (Unknown117 && fabsf(Steering < 0.075f) && Throttle >= 1.0f && CarSim->Speed > 50.0f) {
				Pitch = -1.0f;
				Flags |= mcInput::FLAG_WEIGHT_TRANSFER;
			}
		}
		if (CarSim->Speed > 25.0f) {
			float limit = 1.0f - steering;
			Brakes = Clamp(Brakes, 0.0f, limit * limit);
			Throttle = Clamp(Throttle, 0.0f, limit);
		}
	} else {
		Pitch = 1.0f;
	}
	Approach(HitAmount, 0.0f, HitEndRate, datTimeManager::GetSeconds());
}
