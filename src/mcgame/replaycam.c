#include "mcgame/replaycam.h"

#include "cam/viewcs.h"
#include "core/new.h"
#include "data/timemgr.h"
#include "mcai/manager.h"
#include "mcgame/car.h"
#include "mcgame/driverpovcs.h"
#include "mcgame/mcdata.h"
#include "mcgame/moviedirector.h"
#include "mcgame/trackingcs.h"
#include "vector/mathutil.h"
#include "vehicle/wheel.h"
#include "data/args.h"
#include "core/output.h"


#define DEG_TO_RAD 0.01745f                              // as in the exe

static float PointHeight = 0.5f;                         // over the car, our name

// 0x0046E9F0
mcReplayCam::~mcReplayCam()
{
	delete ChaseCamera;
	delete PointCamera;
	delete Director;
	Director = 0;
}

// 0x0046EA40
void mcReplayCam::Reset()
{
	Time = 0.0f;
	Unknown08[0] = 0;
	Unknown08[1] = 0;
	Unknown08[2] = 0;
	NumPoints = 0;
	NumOpponents = OPPONENTMGR->GetNumOpponents();
	Unknown28 = 1;
	Unknown74 = false;
	Interval = 2.0f;
	Unknown18 = 0;
	Unknown70 = 0;
	Unknown4C.Set(0.0f, -9999.0f, 0.0f);
	Unknown58.Set(0.0f, -9999.0f, 0.0f);
	if (PointCamera)
		PointCamera->CameraFOV = 60.0f;
	if (PointCamera)
		PointCamera->Reset();
	if (PovCamera)
		PovCamera->Reset();
	if (ChaseCamera)
		ChaseCamera->Reset();
	Unknown24 = 0;
	Wheels = 0;
	Unknown49 = true;
	Unknown48 = true;
	Director->OnRaceReset();
}

// 0x0046EAF0
void mcReplayCam::Record()
{
	mcCar *car = Car;
	Time += datTimeManager::GetSeconds();
	int onGround = 0;
	for (int i = 0; i < Car->Sim->WheelCount; i++) {
		if (!Car->Sim->Wheels[i].OnGround)
			Wheels |= 1 << i;
		else
			onGround++;
	}
	if (Time > Interval) {
		Time = 0.0f;
		Vector3 position;
		position.Set(car->Sim->GetMatrix().d);
		position.y += PointHeight;
		if (NumPoints < MaxPoints) {
			PointWheels[NumPoints] = Wheels;
			Points[NumPoints++].Set(position);
			Unknown24 = NumPoints;
			Wheels = 0;
		}
	} else if (NumPoints > 1 && Points[NumPoints - 1].y < car->Sim->GetMatrix().d.y && !onGround) {
		Points[NumPoints - 1].y = car->Sim->GetMatrix().d.y;
	}
}

// 0x0046EC10
void mcReplayCam::UpdateReplay()
{
	Director->UpdateReplay(datTimeManager::GetSeconds());
}

// 0x0046EC30
void mcReplayCam::UpdateReplayPaused()
{
	Director->UpdateReplayPaused();
}

// 0x0046EC40
mcReplayPointCS::~mcReplayPointCS()
{
}

// 0x0046EC60
void mcReplayPointCS::Update()
{
	Matrix34 look;
	look.LookAt(Camera.d, Target->d);
	Camera.Identity();
	Camera.RotateZ(Roll * DEG_TO_RAD);
	Camera.Dot(look);
}

// 0x0046ECE0
mcReplayCam::mcReplayCam()
{
	Time = 0.0f;
	Unknown08[0] = 0;
	Unknown08[1] = 0;
	Unknown08[2] = 0;
	NumPoints = 0;
	PointCamera = 0;
	View = 0;
	PovCamera = 0;
	ChaseCamera = 0;
	Unknown2C = false;
	Unknown78.Zero();
	Unknown84.Zero();
#line 71
	Director = NEW mcMovieDirector;
}

// 0x0046ED90
void mcReplayCam::UpdatePaused()
{
	if (GameStateOwner->State == mcGameStateBase::STATE_REPLAY)
		UpdateReplayPaused();
}

// 0x0046EDB0
mcReplayPointCS::mcReplayPointCS()
{
	Roll = 0.0f;
}


// 0x0046EDF0
void mcReplayCam::Init(int index, mcCar *car, camViewCS *view, camCarCS *povCamera)
{
	PovCamera = povCamera;
	View = view;
	Car = car;
	UnknownA8 = 0;
	UnknownAC = car;
	Index = index;
	Unknown24 = 0;
	FollowCar = 0;
	Director->Init(index, car, view);
	datArgParser::Get("followcar", 0, FollowCar);

#line 117
	PointCamera = NEW mcReplayPointCS;
	PointTarget.Zero();
	PointCamera->Target = &PointTarget;

#line 126
	mcTrackCS *chase = NEW mcTrackCS;
	chase->CollideFlags = 0x11;
	chase->TrackTo.Set(0.0f, 1.5f, 0.0f);
	chase->Offset.Set(0.0f, 0.2f, 3.5f);
	chase->SetDistances();
	char name[64];
	chase->Init(Car->Sim, formatf(name, sizeof(name), "%s_chase1", "replay"));
	chase->ReverseOn = 0;
	ChaseCamera = chase;
	Unknown9C = 30.0f;
	UnknownA0 = 50.0f;
	Reset();
}

// 0x0046EF70
void mcReplayCam::Update()
{
	bool replay = GameStateOwner->IsReplay();
	if (replay)
		UpdateReplay();
	if (!replay) {
		Director->UpdateRace();
		Record();
	}
}
