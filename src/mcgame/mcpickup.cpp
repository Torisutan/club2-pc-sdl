// The powerups on the streets. All names are ours, and so is the file name.
#include "mcgame/mcpickup.h"

#include "data/timemgr.h"
#include "mcgame/car.h"
#include "mcgame/carpickups.h"
#include "mcgame/carsim.h"
#include "mcgame/pickupmgr.h"
#include "mcgame/powerupgfx.h"
#include "mcgame/racer.h"
#include "ph/collider.h"
#include "ph/intersection.h"
#include "ph/level.h"
#include "vector/matrix34.h"


// 0x00451080
mcPickUpTimer::mcPickUpTimer()
{
	EndTime = 0.0f;
	Interval = 0.0f;
}

// 0x00529DC0
bool mcPickUpTimer::IsDone()
{
	if (EndTime <= datTimeManager::GetElapsedTime())
		return true;
	return false;
}

// 0x00529DE0
void mcPickUpTimer::Start()
{
	EndTime = datTimeManager::GetElapsedTime() + Interval;
}

// 0x005D8860
void mcPickUpTimer::SetInterval(float interval)
{
	Interval = interval;
}

// 0x0052A1A0
mcPickUp::mcPickUp()
{
	Init();
}

// 0x00529DF0
mcPickUp::~mcPickUp()
{
	PowerUps.Kill();
}

// 0x005D8860
void mcPickUp::SetKind(int kind)
{
	Kind = kind;
}

// 0x00529E10
void mcPickUp::SetRadius(float radius)
{
	Radius = radius;
	Radius2 = radius * radius;
}

// 0x00529E30
void mcPickUp::AllowPowerUp(int powerup, bool allow)
{
	if (allow)
		PowerUps.Set(powerup);
	else
		PowerUps.Clear(powerup);
}

// 0x00529E80
void mcPickUp::Update()
{
	switch (State) {
	case STATE_WAITING:
		if (Timer.IsDone())
			SetState(STATE_THERE);
		break;
	case STATE_TAKEN:
		Timer.Start();
		SetState(STATE_WAITING);
		break;
	}
}

// 0x00529EC0
bool mcPickUp::Test(mcRacer *racer)
{
	mcCar *car = racer->GetCar();
	const Vector3 &last = car->GetSim()->Collider->LastMatrix.d;
	if (car->Matrix.d.y + 1.0f >= Position.y && Position.y + Height >= car->Matrix.d.y) {
		if (Position.FlatDist2(car->Matrix.d) < Radius2 && Position.FlatDist2(last) > Radius2)
			return true;
	}
	return false;
}

// 0x00529F50
void mcPickUp::SetState(int state)
{
	State = state;
}

// 0x00529F60
void mcPickUp::Take()
{
	Timer.Start();
	if (SpawnInterval < 0.0f)
		SetState(STATE_GONE);
	else
		SetState(STATE_WAITING);
}

// 0x00529F90
void mcPickUp::PutBack()
{
	SetState(STATE_THERE);
}

// 0x00529FA0
void mcPickUp::ChoosePowerUp(int seed)
{
	int count = PowerUps.GetSize();
	int first = count > 0 ? seed % count : 0;
	for (int i = first; i < first + count; i++) {
		if (PowerUps.IsSet(i % count)) {
			PowerUp = i % count;
			return;
		}
	}
	PowerUp = mcCarPickups::NoPowerup;
}

// 0x0052A010
void mcPickUp::SetSpawnInterval(float interval)
{
	SpawnInterval = interval;
	Timer.SetInterval(interval);
}

// 0x0052A020
void mcPickUp::Reset(int seed)
{
	ChoosePowerUp(seed);
	State = STATE_THERE;
	Timer.Start();
}

// 0x0052A040
void mcPickUp::Init()
{
	ResetOnLap = true;
	OnlyLastLap = false;
	MysteryPowerUp = false;
	DisableInAIGame = false;
	SpawnInterval = -1.0f;
	PowerUps.Init(mcPowerUpMgr::NumPowerUps);
	PowerUps.ClearAll();
	SetRadius(0.0f);
	Reset(0);
	GroundTested = false;
}

// 0x0052A0A0
void mcPickUp::Draw()
{
	if (PowerUp < mcPowerUpMgr::NumPowerUps) {
		Matrix34 matrix;
		matrix.Identity();
		matrix.d = Position;
		if (!GroundTested) {
			phSegment segment;
			phIntersection intersection;
			segment.Set(Position, Position - Vector3(0.0f, Height * 1.3f, 0.0f));
			OnGround = false;
			if (PHLEVEL->TestSegment(&segment, &intersection, 0, phLevel::AllTypes))
				OnGround = true;
			GroundTested = true;
		}
		DrawPowerUp(matrix, PowerUp, 0.0f, 1.0f, OnGround);
	}
}
