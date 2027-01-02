#include "mcgame/moviedirector.h"

#include <new>
#include "cam/viewcs.h"
#include "core/new.h"
#include "core/output.h"
#include "data/random.h"
#include "data/timemgr.h"
#include "input/keyboard.h"
#include "mcai/railnetwork.h"
#include "mcgame/car.h"
#include "mcgame/mcdata.h"
#include "mcgame/pausemenu.h"
#include "mcgame/player.h"
#include "mcgame/playermgr.h"
#include "mcgame/racemgr.h"
#include "mcgame/racestate.h"
#include "mcgame/replay.h"
#include "ph/intersection.h"
#include "ph/level.h"
#include "vehicle/gyro.h"
#include "vehicle/splash.h"


// Where the camera is and what it looks at, for a camera that follows the car.
struct mcFollowOffsets {
	enum { NUM_OFFSETS = 6 };

	mcFollowOffsets();                                   // 0x004701D0

	Vector3 Offset[NUM_OFFSETS];                         // +0x00
	Vector3 Target[NUM_OFFSETS];                         // +0x48
};

bool mcMovieDirector::SpecialCameraAllowed = true;
float mcMovieDirector::SpecialCameraDelay;
int mcMovieDirector::NumDirectors;
static mcFollowOffsets FollowOffsets;                    // 0x006967C0, made at 0x00629E60

const int mcMovieDirector::FirstPart = 0;                // 0x0063D658
const float mcMovieDirector::CameraHeight = 4.0f;        // 0x0063D65C
const float mcMovieDirector::PointHeight = 1.0f;         // 0x0063D660
const float mcMovieDirector::MaxRoadDist = 5.0f;         // 0x0063D664
const float mcMovieDirector::EllipsoidRadius = 20.0f;    // 0x0063D668

// 0x0046FA80
mcFinishInfo::mcFinishInfo()
{
	Time = 0.0f;
	Car.Identity();
	LastCar.Identity();
	Checkpoint = 0;
}

// 0x0046FAE0
void mcFinishInfo::Set(float time, const Matrix34 &car, const Matrix34 &last, mcCheckpoint *checkpoint)
{
	Time = time;
	Car = car;
	LastCar = last;
	Checkpoint = checkpoint;
}

// 0x0046FB90
void mcMovieDirector::Init(int index, mcCar *car, camViewCS *view)
{
	Index = index;
	Car = car;
	View = view;
	CameraMan->Init(index, car, view);
	SpecialCameraDelay = 0.0f;
	Frozen = false;
	FreezeTime = 0.0f;
	Unknown24 = false;
}

// 0x0046FBD0
void mcMovieDirector::UpdateRace()
{
	Time += datTimeManager::GetSeconds();
	mcRaceBase *race = RACEMGR->Race;
	mcRaceProgress *progress = RACEMGR->Race->Racers[Index];
	bool finished = !progress->Arrested && !progress->OutOfTime && progress->Finished && progress->Time >= 3.0f;
	if (!HasFinish && finished && race && race->NumCheckpoints > 0) {
		mcCheckpoint *checkpoint = &race->Checkpoints[race->NumCheckpoints - 1];
		Matrix34 car;
		car = Car->Matrix;
		Finish.Set(progress->Time, car, car, checkpoint);
		car.d.Print(" Finsih pt, (place where the car hits the chk pt)", true);
		HasFinish = true;
	}
	Finish.LastCar = Car->Matrix;
	if (!finished)
		HasFinish = false;
}

// 0x0046FD10
void mcMovieDirector::UpdateKey()
{
	ChangeNow = 0;
	if (ioKeyboard::KeyPressed(KEY_LEFT))
		ChangeNow = 1;
}

// 0x0046FD40
bool mcMovieDirector::IsFinishNear() const
{
	if (HasFinish) {
		float time = Finish.Time;
		time -= RACESTATE->Time;
		if (time < Timer.FinishTime && Timer.Time >= Timer.MinTime)
			return true;
		if (time < Timer.LastFinishTime)
			return true;
	}
	return false;
}


// 0x0046FD90
void mcMovieDirector::SetCameraTimes()
{
	switch (Shot.MotionType) {
	case mcCameraShot::kFixedCamMotionType:
	case mcCameraShot::kFreeCamMotionType:
	case mcCameraShot::kFollowTargetMotionType:
		Timer.MinTime = LocalRandom.frand(2.5f, 3.6f);
		Timer.MaxTime = Timer.MinTime + 0.35f;
		break;
	case mcCameraShot::kRotationOnlyCamMotionType:
	case mcCameraShot::kPovCamMotionType:
		Timer.MinTime = 4.0f;
		Timer.MaxTime = 5.35f;
		break;
	default:
		Timer.MinTime = 3.3f;
		Timer.MaxTime = 5.0f;
		break;
	}
	if (ChangeNow == 1) {
		Timer.MinTime = 3.3f;
		Timer.MaxTime = 7.0f;
	}
}

// 0x0046FE50
void mcMovieDirector::Freeze()
{
	Frozen = true;
	if (!mcReplay::PausedByMenu) {
		Displayf("Callling Pause ");
		mcReplay::TogglePause();
	} else {
		Displayf("Could not Call Pause ");
	}
}

// 0x0046FE80
void mcMovieDirector::Resume()
{
	Frozen = false;
	if (GAMESTATE->SimulationPaused)
		mcReplay::TogglePause();
}

// 0x0046FEA0
bool mcMovieDirector::IsSpecialCameraOver() const
{
	bool over = false;
	if (Timer.Time > Timer.MaxTime) {
		Displayf("SpecialCamera Out of Max Time \n");
		over = true;
	}
	return over;
}


// 0x0046FED0
bool mcMovieDirector::IsCameraBlocked(bool ignoreCar) const
{
	phInst *ignore = 0;
	if (ignoreCar)
		ignore = Car->Sim->GetInst();
	int flags = CameraIncludeFlags;
	phIntersection intersection;
	if (Shot.MotionType != mcCameraShot::kPovCamMotionType && Shot.MotionType != mcCameraShot::kDollyCamMotionType &&
		PHLEVEL->TestSphere(CameraMan->GetPosition(), CameraRadius - 0.05f, &intersection, ignore, flags)) {
		Warningf("Change Camera : Almost Penetrating/ Too Close to Objects ");
		return true;
	}
	return false;
}

// 0x0046FF60
bool mcMovieDirector::IsCameraBad(bool &blocked) const
{
	blocked = IsCameraBlocked(true);
	bool bad = false;
	if (DistSquared(CameraMan->GetPosition(), Car->Matrix.d) < Timer.MinDist2 &&
		Shot.MotionType != mcCameraShot::kPovCamMotionType && Shot.MotionType != mcCameraShot::kFollowTargetMotionType) {
		Displayf("Camera Too Close ... \n");
		bad = true;
	} else if (Timer.Time < Timer.MinTime) {
		bad = false;
	} else if (!CameraMan->IsInRange()) {
		Displayf("Out of Good Range \n");
		if (!CameraMan->FUN_004bd000())
			bad = true;
	}
	if (Timer.Time > Timer.MaxTime) {
		Displayf("Out of Max Time \n");
		bad = true;
	}
	if (Shot.MotionType != mcCameraShot::kPovCamMotionType && Shot.MotionType != mcCameraShot::kFollowTargetMotionType) {
		if (Timer.HiddenTime > Timer.MaxHiddenTime)
			return true;
	} else if (Timer.MaxHiddenTime + 0.13f < Timer.HiddenTime) {
		Displayf("Close Camera Lost for Long \n");
		return true;
	}
	return bad;
}

// 0x004700A0
bool mcMovieDirector::ChooseFollowCamera(int offset)
{
	Shot.MotionType = mcCameraShot::kFollowTargetMotionType;
	Shot.Road = 0xffff;
	Timer.Unknown30 = 3;
	Shot.FollowOffset = FollowOffsets.Offset[offset];
	Shot.FollowTarget = FollowOffsets.Target[offset];
	Displayf("Computed Follow Target Camera for Offset Type %d", Timer.FollowOffset);
	return true;
}

// 0x00470120
void mcCameraTimer::Update(bool run, float seconds)
{
	if (run)
		Time += seconds;
	if (!Visible)
		HiddenTime += datTimeManager::GetSeconds();
	else
		HiddenTime = 0.0f;
}

// 0x00470160
void mcCameraTimer::Reset()
{
	HiddenTime = 0.0f;
	Time = 0.0f;
}

// 0x00470170
mcCameraTimer::mcCameraTimer()
{
	MaxDist2 = 1600.0f;
	MinDist2 = 9.0f;
	MinTime = 3.3f;
	MaxTime = 7.0f;
	MaxHiddenTime = 0.13f;
	Visible = true;
	Unknown30 = 3;
	SideDist = 60.0f;
	BackDist = 200.0f;
	FollowOffset = 0;
	Reverse = false;
	LastFinishTime = 2.0f;
	FinishTime = 2.5f;
	Reset();
}

// 0x004701D0
mcFollowOffsets::mcFollowOffsets()
{
	Offset[1].Set(0.0f, 3.75f, -10.0f);
	Target[1].Set(0.0f, 2.3f, 0.0f);
	Offset[2].Set(0.0f, 3.75f, 10.0f);
	Target[2].Set(0.0f, 2.3f, 0.0f);
	Offset[0].Set(1.0f, 3.75f, 5.35f);
	Target[0].Set(0.0f, 2.3f, 0.0f);
	Offset[3].Set(1.65f, 1.13f, 3.5f);
	Target[3].Set(1.65f, 1.0f, -2.5f);
	Offset[4].Set(1.4f, 1.0f, -2.5f);
	Target[4].Set(1.4f, 1.13f, 2.5f);
	Offset[5].Set(1.79f, 1.13f, 0.79f);
	Target[5].Set(1.79f, 1.0f, -2.5f);
}

// 0x004702A0
void mcMovieDirector::EndFreeze()
{
	FreezeTime = 0.0f;
	Unknown24 = false;
	Resume();
}

// 0x004702B0
void mcMovieDirector::UpdateMode()
{
	UpdateKey();
	if (SpecialCameraOn && ChangeNow == 1)
		ChangeNow = 0;
}

// 0x004702D0
void mcMovieDirector::UseShot()
{
	Shot.Print("Current Camera Chosen ");
	SetCameraTimes();
	if (Shot.MotionType != mcCameraShot::kPovCamMotionType || CameraMan->Shot.MotionType != mcCameraShot::kPovCamMotionType)
		CameraMan->SetShot(Shot);
	Timer.Reset();
}

// 0x00470320
bool mcMovieDirector::CanSeeCar(const Vector3 &position) const
{
	phSegment segment;
	phSegment other;
	phIntersection intersection;
	Vector3 car;
	car.Set(Car->Matrix.d);
	car.y += 0.5f;
	segment.Set(car, position);
	if (PHLEVEL->TestSegment(&segment, &intersection, Car, 0x10001))
		return false;
	other.Set(CameraMan->GetPosition(), car);
	if (PHLEVEL->TestSegment(&other, &intersection, Car, 0x10001))
		return false;
	return true;
}

// 0x00470410
void mcCameraTimer::Update(float seconds, bool run)
{
	Update(run, seconds);
}

// 0x00470430
void mcCameraTimer::Update(float seconds)
{
	Update(true, seconds);
}

// 0x00470440
mcMovieDirector::~mcMovieDirector()
{
	delete CameraMan;
	CameraMan = 0;
}

// 0x00470470
void mcMovieDirector::UpdateFreeze(float seconds)
{
	if (Unknown24) {
		FreezeTime -= seconds;
		if (FreezeTime <= 0.0f)
			EndFreeze();
	}
}


// 0x004704A0
bool mcMovieDirector::StartSpecialCamera()
{
	float radius;
	Vector3 position;
	SpecialCameraOn = true;
	if (NumSpecialCameras < MaxSpecialCameras && FindLargestSphere(position, radius)) {
		Vector3 start(position.x + radius, position.y, position.z + radius * 0.0f);
		Shot.Revolve.Set(position, start, radius * PI / (radius / Car->Sim->GetSpeed() * 2.0f));
		Shot.Revolve.Reverse = Timer.Reverse;
		Timer.Reverse = !Timer.Reverse;
		Shot.Position = Shot.Revolve.Position;
		Shot.MotionType = mcCameraShot::kRevolveCamMotionType;
		Shot.AutoZoom = false;
		UseShot();
		Freeze();
		NumSpecialCameras++;
		SpecialCameraAllowed = false;
		return true;
	}
	SpecialCameraOn = false;
	return false;
}


// 0x004705A0
void mcMovieDirector::StartFinishCamera()
{
	if (!HasFinish)
		return;

	mcCheckpoint *checkpoint = Finish.Checkpoint;
	Vector3 from = Finish.Car.d;
	if (Car->Gyro->RollSign) {
		from.AddScaled(Finish.Car.b, 0.5f);
		from.y += 1.0f;
	} else {
		from.AddScaled(Finish.Car.b, 2.0f);
	}
	phIntersection intersection;
	if (PHLEVEL->TestSphere(from, 1.0f, &intersection, Car->Sim->GetInst(), CameraIncludeFlags)) {
		from.AddScaled(intersection.Normal, intersection.Depth);
		Displayf("start of Finish Pt Got Sphere Tested ");
	}
	Vector3 to = checkpoint->Position;
	to.y += 1.0f;
	Vector3 position;
	if (ProbeLargeCamera(Car, position, from, to))
		position.Print(" The Finish Chk pt Got Probed ", true);

	Vector3 end = Finish.Car.d;
	end.Add(Vector3(2.0f, checkpoint->ArrowHeight * 0.3f, 2.0f));
	Vector3 above = position;
	Vector3 ground = position;
	above.y += 1.0f;
	Vector3 dollyStart;
	ProbeLargeCamera(Car, dollyStart, above, ground);
	Vector3 dollyEnd;
	ProbeLargeCamera(Car, dollyEnd, dollyStart, end);
	if (LocalRandom.frand() < 0.25f && dollyStart.Dist2(dollyEnd) > 3.0f) {
		Shot.MotionType = mcCameraShot::kDollyCamMotionType;
		Shot.Dolly.Set(dollyStart, dollyEnd);
		dollyStart.Print("Fin Dolly Start ", true);
		end.Print("oDollyEnd ", true);
		dollyEnd.Print("Probed Dolly End ", true);
	} else {
		Shot.Position = position;
		Shot.MotionType = mcCameraShot::kRotationOnlyCamMotionType;
	}
	UseShot();
	Shot.Position.Print("Created a Roatation Finish Camera ", true);
}

// 0x004708F0
void mcMovieDirector::UpdateCamera(float seconds)
{
	CameraMan->Update(seconds);
	mcCameraMan *cameraMan = CameraMan;
	Timer.Visible = CanSeeCar(cameraMan->GetPosition());
}

// 0x00470920
mcMovieDirector::mcMovieDirector()
{
	CameraMan = NEW mcCameraMan;
	HasFinish = false;
	Frozen = false;
	FreezeTime = 0.0f;
	Unknown24 = false;
	NumCameras = 0;
	NumSpecialCameras = 0;
	Road = 0xffff;
	MaxSpecialCameras = -1;
	NumDirectors++;
	ChangeNow = 0;
	Unknown2C = true;
}

// 0x00470A00
void mcMovieDirector::ChooseCamera()
{
	int road = Road;
	bool found = false;
	int count = ViewChoice.Choices.GetCount();
	int tries = 0;
	while (!found && tries < count) {
		int view = ViewChoice.GetNext();
		if (!NumCameras) {
			int i = 0;
			while (view != mcReplayViewChoice::VIEW_POINT && view != mcReplayViewChoice::VIEW_DOLLY && i < count) {
				view = ViewChoice.GetNext();
				i++;
			}
		}
		if (Car->Gyro->RollSign)
			Displayf(" On twoo Wheels in CreateViewer choice() .. ");

		switch (view) {
		case mcReplayViewChoice::VIEW_POINT:
			found = FormPointCamera(road, Shot.Position, Car->Matrix.d);
			Shot.MotionType = mcCameraShot::kRotationOnlyCamMotionType;
			break;
		case mcReplayViewChoice::VIEW_ELLIPSOID:
			found = FormEllipsoidCamera(road, Shot.Ellipsoid);
			Shot.MotionType = mcCameraShot::kEllipsoidCamMotionType;
			break;
		case mcReplayViewChoice::VIEW_DOLLY:
		case mcReplayViewChoice::VIEW_DOLLY1:
		case mcReplayViewChoice::VIEW_DOLLY2:
			found = FormDollyCamera(road, Shot.Dolly);
			if (Shot.Dolly.Length > 100.0f) {
				float margin = 0.1f;
				float goal = Shot.Dolly.Goal;
				if (goal > 0.2f && goal < 0.8f)
					margin = 0.5f;
				Shot.Dolly.SetPosition(Car->Matrix.d, margin);
			}
			Shot.MotionType = mcCameraShot::kDollyCamMotionType;
			break;
		case mcReplayViewChoice::VIEW_POV:
			found = true;
			Shot.MotionType = mcCameraShot::kPovCamMotionType;
			break;
		default:
			found = ChooseFollowCamera(Timer.FollowOffset);
			Timer.FollowOffset++;
			if (Timer.FollowOffset >= mcFollowOffsets::NUM_OFFSETS)
				Timer.FollowOffset = 0;
			break;
		}

		if (found) {
			UseShot();
			UpdateCamera(0.0f);
			if (CameraMan->Shot.MotionType != mcCameraShot::kPovCamMotionType) {
				found = CanSeeCar(CameraMan->GetPosition());
				if (!found) {
					Warningf(" Success Cam was rejected since it was not visible , trying again ");
				} else if (IsCameraBlocked(true)) {
					found = false;
					Warningf(" Success Cam is Not SAFE, rejectint it and trying again ");
				}
			}
		}
		tries++;
	}

	if (Shot.MotionType != mcCameraShot::kFollowTargetMotionType) {
		Shot.AutoZoom = true;
		Shot.Zoom = LocalRandom.frand() + 0.5f;
	} else {
		Shot.AutoZoom = false;
		Shot.Zoom = 1.0f;
	}
	if (found) {
		UseShot();
		ViewChoice.Accept();
		NumCameras++;
	} else {
		NumCameras++;
		Shot.MotionType = mcCameraShot::kPovCamMotionType;
	}
}

// 0x00470CC0
void mcMovieDirector::OnRaceReset()
{
	Displayf("mcMovieDirector::OnRaceReset() ... ");
	Time = 0.0f;
	FinishCameraOn = false;
	if (!PLAYERMGR)
		return;
	if ((NumDirectors > 4 && SpecialCameraAllowed) || (!MaxSpecialCameras && LocalRandom.frand() > 0.75f))
		MaxSpecialCameras = 1;
	else
		MaxSpecialCameras = 0;
	NumSpecialCameras = 0;
	NumCameras = 0;
	Shot.Reset();
	mcPlayer *player = GetPlayer(Index);
	aiRouter *router = RAILNETWORK->Router;
	int rail = router->FindRail(player->GetMatrix().d, MaxRoadDist);
	if (rail != 0xffff)
		Road = RAILNETWORK->Rails[rail].Road;
	else
		Road = 0xffff;
	if (GAMESTATE->State == mcGameStateBase::STATE_REPLAY)
		Car->GetSim()->SSTurbo->ShowBlur = false;
	ViewChoice.Reset();
	ChooseCamera();
	SpecialCameraOn = false;
}

// 0x00470DE0
void mcMovieDirector::ChangeCamera()
{
	if (!PAUSEMENU->ControllerLost)
		UpdateMode();
	if (HasFinish && !FinishCameraOn && IsFinishNear()) {
		FinishCameraOn = true;
		StartFinishCamera();
		UpdateCamera(datTimeManager::GetSeconds());
	}

	bool bad = false;
	bool over = false;
	bool blocked = false;
	if (!FinishCameraOn) {
		if (SpecialCameraOn) {
			if (IsSpecialCameraOver()) {
				SpecialCameraDelay = Timer.MaxTime;
				over = true;
				SpecialCameraOn = false;
				Resume();
				bad = true;
			}
		} else {
			if (!Index && SpecialCameraDelay > 0.0f)
				SpecialCameraDelay -= datTimeManager::GetSeconds();
			bad = IsCameraBad(blocked);
		}
		if (!SpecialCameraOn && SpecialCameraDelay < 0.001f)
			StartSpecialCamera();
	} else {
		bad = IsCameraBlocked(false);
		if (bad) {
			blocked = true;
			Warningf("Finish Camera Changed since it came too close to an object ");
		}
	}

	bool inWater = Car->GetSim()->Fluid->IsActive();
	if (ChangeNow == 1 || inWater || (!SpecialCameraOn && bad)) {
		if (inWater || over) {
			Shot.MotionType = mcCameraShot::kRotationOnlyCamMotionType;
			Shot.Road = 0xffff;
			Timer.Unknown30 = 3;
			Shot.AutoZoom = true;
			Shot.Position = CameraMan->GetPosition();
			if (inWater) {
				Shot.Position = Car->Matrix.d;
				Shot.Position.y += 30.0f;
			}
			Shot.Zoom = 1.0f;
			UseShot();
		} else if (blocked) {
			Shot.MotionType = mcCameraShot::kPovCamMotionType;
			UseShot();
		} else {
			ChooseCamera();
		}
		UpdateCamera(datTimeManager::GetSeconds());
	}
}

// 0x00470FF0
void mcMovieDirector::Update(float seconds)
{
	UpdateFreeze(seconds);
	mcPlayer *player = GetPlayer(Index);
	aiRouter *router = RAILNETWORK->Router;
	int rail = router->FindRail(player->GetMatrix().d, MaxRoadDist);
	if (rail != 0xffff)
		Road = RAILNETWORK->Rails[rail].Road;
	else
		Road = 0xffff;
	bool run = Car->Sim->Speed > 1.38f && seconds > 1e-6f;
	Timer.Update(seconds, run);
	UpdateCamera(seconds);
	ChangeCamera();
}

// 0x004710B0
void mcMovieDirector::UpdateReplayPaused()
{
	if (!mcReplay::PausedByMenu) {
		if (!SpecialCameraOn && !Unknown24) {
			Update(0.0f);
		} else {
			Unknown2C = false;
			Update(1.0f / 30.0f);
			Timer.Update(1.0f / 30.0f);
		}
	}
}

// 0x00471100
void mcMovieDirector::UpdateReplay(float seconds)
{
	Unknown2C = true;
	Update(seconds);
}
