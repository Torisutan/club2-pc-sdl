#include "ph/sleep.h"
#include "data/timemgr.h"
#include "ph/collider.h"


// A sum of speeds may be a little larger than one speed.
const float SumScale = 1.8f;

float phSleep::MaxSpeed2 = 0.005f;
float phSleep::MaxAngSpeed2 = 0.006f;
int phSleep::SamplesToSleep = 15;
int phSleep::SamplesToReady = 120;
bool phSleep::TestMovement = true;
int phSleep::SamplesToMove = 25;
float phSleep::SpeedScale = 10.0f;
float phSleep::MoveSpeedScale = 0.03f;
float phSleep::AngSpeedScale = 17.5f;
float phSleep::MoveAngSpeedScale = 0.04f;

// 0x0058F710
void phSleep::Reset()
{
	StillSamples = 0;
	FrozenSamples = 0;
	State = AWAKE;
	VelocitySum.Zero();
	AngVelocitySum.Zero();
	MoveSamples = 0;
	if (InertialCS)
		Start.FromMatrix34(InertialCS->Matrix);
}

// 0x0058F750
void phSleep::PutToSleep()
{
	State = ASLEEP;
	FrozenSamples = 0;
	if (InertialCS)
		InertialCS->Freeze();
}

// 0x0058F770
bool phSleep::IsStill()
{
	if (InertialCS->AngVelocity.Length2() > MaxAngSpeed2) {
		AngVelocitySum.Add(InertialCS->AngVelocity);
		if (AngVelocitySum.Length2() > MaxAngSpeed2 * SumScale) {
			AngVelocitySum.Set(InertialCS->AngVelocity);
			return false;
		}
	}
	AngVelocitySum.Set(InertialCS->AngVelocity);

	Vector3 velocity;
	velocity.Set(InertialCS->LastPush);
	velocity.Add(InertialCS->FramePush);
	velocity.Scale(datTimeManager::GetInvSeconds());
	velocity.Add(InertialCS->Velocity);
	if (velocity.Mag2() > MaxSpeed2) {
		VelocitySum.Add(velocity);
		if (VelocitySum.Length2() > MaxSpeed2 * SumScale) {
			VelocitySum.Set(velocity);
			return false;
		}
	}
	VelocitySum.Set(velocity);

	Vector3 change;
	InertialCS->GetImpulse(datTimeManager::GetSeconds(), change);
	change.Scale(InertialCS->InvMass);
	change.Add(InertialCS->Velocity);
	if (change.Mag2() - InertialCS->Velocity.Length2() > MaxSpeed2)
		return false;
	return true;
}

// 0x0058FA30
bool phSleep::IsSlow(float maxSpeed2, float maxAngSpeed2) const
{
	if (InertialCS->AngVelocity.Length2() > maxAngSpeed2)
		return false;

	Vector3 velocity;
	velocity.Set(InertialCS->LastPush);
	velocity.Add(InertialCS->FramePush);
	velocity.Scale(datTimeManager::GetInvSeconds());
	velocity.Add(InertialCS->Velocity);
	if (velocity.Mag2() > maxSpeed2)
		return false;

	velocity.Scale(InertialCS->Impulse, InertialCS->InvMass);
	velocity.Add(InertialCS->Velocity);
	if (velocity.Mag2() - InertialCS->Velocity.Mag2() > maxSpeed2)
		return false;
	return true;
}

// 0x0058FBA0
bool phSleep::HasNotMoved() const
{
	if (IsSlow(SpeedScale * SpeedScale * MaxSpeed2, AngSpeedScale * AngSpeedScale * MaxAngSpeed2)) {
		Vector3 move;
		move.Subtract(Start.Position, InertialCS->Matrix.d);
		if (move.Mag2() / (SamplesToMove * SamplesToMove) < MaxSpeed2 * MoveSpeedScale * MoveSpeedScale) {
			Quaternion rotation;
			rotation.FromMatrix34(InertialCS->Matrix);
			float angle = Start.Rotation.Angle(rotation) / SamplesToMove;
			if (angle * angle < MaxAngSpeed2 * MoveAngSpeedScale * MoveAngSpeedScale)
				return true;
		}
	}
	return false;
}

// 0x0058FC90
void phSleep::Restart()
{
	TestedAsleep = false;
	Reset();
}

// 0x0058FCA0
void phSleep::Update()
{
	if (!InertialCS)
		return;

	if (TestMovement && State == AWAKE) {
		if (MoveSamples < 0) {
			MoveSamples = 0;
			Start.FromMatrix34(InertialCS->Matrix);
		} else if (MoveSamples >= SamplesToMove) {
			if (HasNotMoved()) {
				PutToSleep();
				return;
			}
			MoveSamples = 0;
			Start.FromMatrix34(InertialCS->Matrix);
		} else {
			MoveSamples++;
		}
	}

	if (IsStill()) {
		if (State == AWAKE) {
			StillSamples++;
			if (StillSamples >= SamplesToSleep)
				PutToSleep();
		} else {
			InertialCS->ZeroForces();
			FrozenSamples++;
			if (FrozenSamples >= SamplesToReady)
				State = READY;
		}
	} else if (State != AWAKE) {
		Reset();
	} else {
		StillSamples = 0;
		FrozenSamples = 0;
	}
}

// 0x0058FD70
void phSleep::Init(phInertialCS *inertialCS)
{
	InertialCS = inertialCS;
	Restart();
}
