#include "mcgame/playercamera.h"

#include <math.h>
#include "cam/transitioncs.h"
#include "core/new.h"
#include "core/output.h"
#include "data/string.h"
#include "data/timemgr.h"
#include "gfx/pipeline.h"
#include "gfx/viewport.h"
#include "input/keyboard.h"
#include "mcgame/car.h"
#include "mcgame/cardamage.h"
#include "mcgame/carmodel.h"
#include "mcgame/cinematiccs.h"
#include "mcgame/control.h"
#include "mcgame/driverpovcs.h"
#include "mcgame/input.h"
#include "mcgame/mcdata.h"
#include "mcgame/player.h"
#include "mcgame/playermgr.h"
#include "mcgame/racestate.h"
#include "mcgame/replaycam.h"
#include "mcgame/trackingcs.h"
#include "mcgame/wipeoutcs.h"
#include "mchud/hud.h"
#include "ph/intersection.h"
#include "ph/level.h"
#include "vector/mathutil.h"
#include "vehicle/driver.h"
#include "vehicle/gyro.h"
#include "vehicle/transmission.h"
#include "vehicle/wheel.h"


mcCameraChoice CameraChoices[1];

// Views that share the screen end earlier. Our names.
static const float ViewNear = 0.25f;
static const float ViewFar = 2000.0f;
static const float ViewFar2 = 800.0f;
static const float ViewFar4 = 500.0f;

// 0x0046C940
void mcPlayerCamera::SetCamera(int camera)
{
	int profile = CurrentRace.Players[Index].Unknown20;
	Current = camera;
	if (profile >= 0)
		CameraChoices[profile].Set(camera);
}

// 0x0046C970
void mcPlayerCamera::InitViewport()
{
	int width = gfxPipeline::m_iWidth;
	int height = gfxPipeline::m_iHeight;
	int view = CurrentRace.Players[Index].View;
	if (view == -1)
		return;

	Viewport = gfxPipeline::CreateViewport();
	Viewport->SetNearClip(ViewNear);
	switch (CurrentRace.Layout) {
	case 0:
		Viewport->SetFarClip(ViewFar);
		Viewport->SetWindow(0, 0, width, height, 0.0f, 1.0f);
		break;
	case 1:
		Viewport->SetFarClip(ViewFar2);
		width >>= 1;
		switch (view) {
		case 0:
			Viewport->SetWindow(0, 0, width, height, 0.0f, 1.0f);
			break;
		case 1:
			Viewport->SetWindow(width, 0, width, height, 0.0f, 1.0f);
			break;
		}
		break;
	case 2:
		Viewport->SetFarClip(ViewFar2);
		height >>= 1;
		switch (view) {
		case 0:
			Viewport->SetWindow(0, 0, width, height, 0.0f, 1.0f);
			break;
		case 1:
			Viewport->SetWindow(0, height, width, height, 0.0f, 1.0f);
			break;
		}
		break;
	case 3:
		Viewport->SetFarClip(ViewFar4);
		width >>= 1;
		height >>= 1;
		switch (view) {
		case 0:
			Viewport->SetWindow(0, 0, width, height, 0.0f, 1.0f);
			break;
		case 1:
			Viewport->SetWindow(width, 0, width, height, 0.0f, 1.0f);
			break;
		case 2:
			Viewport->SetWindow(0, height, width, height, 0.0f, 1.0f);
			break;
		case 3:
			Viewport->SetWindow(width, height, width, height, 0.0f, 1.0f);
			break;
		}
		break;
	}

	View->SetViewport(Viewport);
	View->UseGlobalClip = true;
	View->ClipNear = Viewport->GetNearClip();
	View->ClipFar = Viewport->GetFarClip();
	for (int i = 0; i < NUM_CAMERAS; i++)
		Cameras[i]->View = View;
	Viewport->Perspective(View->Current->GetFOV(), 0.0f, View->GetClipNear(), View->GetClipFar());
}

// 0x0046CB40
void mcPlayerCamera::SetCinematic(bool on)
{
	if (on) {
		if (View->Current != CinematicCamera && !View->Transition->IsViewCSInTransition())
			View->NewCam(CinematicCamera, camViewCS::TransitionEaseBoth, CinematicCamera->GetBlendTime() * 0.75f, NullCallback);
	} else if (View->Current == CinematicCamera) {
		View->NewCam(Cameras[Current], camViewCS::TransitionEaseBoth, CinematicCamera->GetBlendTime(), NullCallback);
		CinematicCamera->SetShot(mcCinematicCS::SHOT_NONE, 1.0f);
	}
}

// 0x0046CC10
void mcPlayerCamera::LookBack(bool on)
{
	if (View->IsActive(WipeoutCamera))
		return;
	if (Current >= NUM_CAMERAS)
		return;
	if (on) {
		if (Current == CAMERA_POV) {
			Cameras[CAMERA_POV]->ReverseOn = -1;
			Cameras[Current]->Resetting = 1;
		} else if (View->Current != ReverseCamera) {
			View->SetCam(ReverseCamera);
		}
	} else {
		if (Current == CAMERA_POV) {
			Cameras[CAMERA_POV]->ReverseOn = 0;
			Cameras[Current]->Resetting = 1;
		} else if (View->Current == ReverseCamera) {
			View->SetCam(Cameras[Current]);
		}
	}
}

// 0x0046CCA0
void mcPlayerCamera::UpdateCar()
{
	int mode = Player->Car->GetSim()->Mode;
	if (mode == vehCarSim::MODE_WIPEOUT || mode == vehCarSim::MODE_UNKNOWN2 || mode == vehCarSim::MODE_NEUTRAL) {
		if (!View->IsActive(WipeoutCamera) && GAMESTATE->State != mcGameStateBase::STATE_REPLAY) {
			WipeoutCamera->SetVelocity(Player->Car->Sim->GetICS()->Velocity);
			WipeoutCamera->SetPosition(View->Current->Camera.d);
			WipeoutCamera->CameraFOV = 35.0f;
			if (Player->Car->Sim->WheelCount == 2 && Player->Car->Driver && !Player->Car->Sim->Fluid->IsActive())
				WipeoutCamera->Target = &Player->Car->Driver->DriverMatrix;
			else
				WipeoutCamera->Target = &Player->Car->Sim->GetICS()->Matrix;
			WipeoutCamera->Reset();
			if (Current == CAMERA_POV) {
				View->SetCam(WipeoutCamera);
				Player->Car->GetModel()->VisibleInOwnView = true;
			} else {
				View->NewCam(WipeoutCamera, camViewCS::TransitionEaseBoth, 0.5f, NullCallback);
			}
		}
	} else if (View->Current == WipeoutCamera) {
		float distance = View->Current->Camera.d.Dist(Player->Car->GetPosition());
		camCarCS *camera = Cameras[Current];
		camera->Reset();
		// The exe compares the distance, but does the same in both cases.
		if (distance > 100.0f)
			View->SetCam(camera);
		else
			View->SetCam(camera);
		if (Current == CAMERA_POV)
			Player->Car->GetModel()->VisibleInOwnView = false;
		else
			Player->Car->GetModel()->VisibleInOwnView = true;
		if (Player->HandOfGod)
			Player->HandOfGod->Start();
	}
}

// 0x0046CE60
void mcPlayerCamera::Update()
{
	int collideType = 1;
	if (CurrentRace.Players[Index].View == -1)
		collideType = 0;

	// A camera that is not used follows the car without a test for collisions.
	if (!View->IsActive(Cameras[Current])) {
		if (Current == CAMERA_POV) {
			Cameras[CAMERA_POV]->Update();
		} else {
			camTrackCS *camera = (camTrackCS *)Cameras[Current];
			camera->CollideType = 0;
			camera->Update();
			camera->CollideType = collideType;
		}
	}
	if (!View->IsActive(ReverseCamera)) {
		ReverseCamera->CollideType = 0;
		ReverseCamera->Update();
		ReverseCamera->CollideType = collideType;
	}
	View->Current->MakeActive();
	View->Update();
	ReplayCamera->Update();
}

// 0x0046CF10
void mcPlayerCamera::UpdatePaused()
{
	ReplayCamera->UpdatePaused();
}

// 0x0046CF20
void mcPlayerCamera::GoToCurrent(int type, float time)
{
	View->Current->Target = &Player->Car->Sim->GetMatrix();
	Cameras[Current]->Reset();
	if (Current == CAMERA_POV) {
		Player->Car->GetModel()->VisibleInOwnView = false;
		View->NewCam(Cameras[Current], camViewCS::TransitionCut, 0.0f, NullCallback);
		return;
	}
	Player->Car->GetModel()->VisibleInOwnView = true;
	if (type == camViewCS::TransitionCut)
		View->SetCam(Cameras[Current]);
	else if (time > 0.0f)
		View->NewCam(Cameras[Current], type, time, NullCallback);
	else
		View->NewCam(Cameras[Current], type, Cameras[Current]->GetBlendTime(), NullCallback);
}

// 0x0046D070
void mcPlayerCamera::SetReplayCamera(bool on)
{
	if (on) {
		// An error of the original: mcReplayCam is not a camera. The game never gets here.
		View->SetCam((camBaseCS *)ReplayCamera);
		Player->Car->GetModel()->VisibleInOwnView = true;
	} else {
		ReplayCamera->Reset();
	}
}

// 0x0046D0B0
void mcPlayerCamera::SetView()
{
	View->SetView();
}

// 0x0046D0C0
void mcPlayerCamera::SetPreRaceCamera(camBaseCS *camera)
{
	PreRaceCamera = camera;
	if (Current == CAMERA_POV)
		Player->Car->GetModel()->VisibleInOwnView = true;
	View->SetCam(PreRaceCamera);
}

// 0x0046D0F0
mcPlayerCamera::mcPlayerCamera(int index, mcPlayer *player, const char *carName)
{
	Player = player;
	Index = index;
	int profile = CurrentRace.Players[index].Unknown20;
	if (profile >= 0)
		Current = CameraChoices[profile].Get();
	CurrentRace.Players[Index].GetMapRotation();           // the exe does not use the result
	Viewport = 0;

#line 149
	mcPovCS *pov = NEW mcPovCS;
	pov->CollideFlags = 0x1000f;
	Cameras[CAMERA_POV] = pov;

	mcTrackCS *chase;
#line 155
	chase = NEW mcTrackCS;
	chase->CollideFlags = 0x1000f;
	chase->TrackTo.Set(0.0f, 1.63f, 0.0f);
	chase->Offset.Set(0.0f, 0.3f, 4.2f);
	chase->SSDistScale = 0.8f;
	chase->SSDistMin = 3.4f;
	chase->SSDistMax = 5.5f;
	chase->SetDistances();
	Cameras[CAMERA_CHASE1] = chase;

#line 166
	chase = NEW mcTrackCS;
	chase->CollideFlags = 0x1000f;
	chase->TrackTo.Set(0.0f, 1.44f, 0.0f);
	chase->Offset.Set(0.0f, 0.8f, 4.2f);
	chase->SSDistScale = 0.9f;
	chase->SSDistMin = 3.4f;
	chase->SSDistMax = 6.5f;
	Cameras[CAMERA_CHASE2] = chase;

#line 176
	chase = NEW mcTrackCS;
	chase->CollideFlags = 0x1000f;
	chase->TrackTo.Set(0.0f, 1.63f, 0.0f);
	chase->Offset.Set(0.0f, 1.5f, 5.0f);
	chase->SSDistScale = 1.1f;
	chase->SSDistMin = 4.0f;
	chase->SSDistMax = 8.0f;
	Cameras[CAMERA_CHASE3] = chase;

#line 186
	chase = NEW mcTrackCS;
	chase->CollideFlags = 0x1000f;
	chase->TrackTo.Set(0.0f, 1.9f, 0.0f);
	chase->Offset.Set(0.0f, 1.8f, 5.6f);
	chase->AppYPos = 15.0f;
	chase->MinAppXZPos = 4.0f;
	chase->MaxAppXZPos = 7.0f;
	chase->MinSpeed = 2.0f;
	chase->MaxSpeed = 12.0f;
	chase->SSDistScale = 1.0f;
	chase->SSDistMin = 5.2f;
	chase->SSDistMax = 10.5f;
	Cameras[CAMERA_CHASE4] = chase;

#line 201
	camTrackCS *reverse = NEW camTrackCS;
	reverse->CollideFlags = 0x1000f;
	reverse->TrackTo.Set(0.0f, 1.75f, 0.0f);
	reverse->Offset.Set(0.0f, 0.7f, -7.5f);
	reverse->AppAppOn = 0;
	reverse->MaxAppXZPos = 20.0f;
	reverse->MinAppXZPos = 0.0f;
	reverse->AppYPos = 15.0f;
	reverse->AppRot = 30.0f;
	reverse->MinDist = 7.0f;
	reverse->MaxDist = 8.0f;
	reverse->CameraFOV = 50.0f;
	ReverseCamera = reverse;

#line 216
	WipeoutCamera = NEW mcWipeoutCS;
	WipeoutCamera->CollideFlags = 0x1000f;
#line 220
	CinematicCamera = NEW mcCinematicCS;
	CinematicCamera->CollideFlags = 0x1000f;
	UseCinematicCamera = false;
#line 225
	ReplayCamera = NEW mcReplayCam;
	Transition = 0;
	View = 0;
	PreRaceCamera = 0;
	UseCinematicCamera = CurrentRace.Players[index].GetCinematicCamera() != 0;

	char name[64];
	Cameras[CAMERA_POV]->Init(Player->Car->GetSim(), formatf(name, sizeof(name), "%s_POV", carName));
	Cameras[CAMERA_CHASE1]->Init(Player->Car->GetSim(), formatf(name, sizeof(name), "%s_chase1", carName));
	Cameras[CAMERA_CHASE1]->ReverseOn = 0;
	Cameras[CAMERA_CHASE2]->Init(Player->Car->GetSim(), formatf(name, sizeof(name), "%s_chase2", carName));
	Cameras[CAMERA_CHASE2]->ReverseOn = 0;
	Cameras[CAMERA_CHASE3]->Init(Player->Car->GetSim(), formatf(name, sizeof(name), "%s_chase3", carName));
	Cameras[CAMERA_CHASE3]->ReverseOn = 0;
	Cameras[CAMERA_CHASE4]->Init(Player->Car->GetSim(), formatf(name, sizeof(name), "%s_chase4", carName));
	Cameras[CAMERA_CHASE4]->ReverseOn = 0;
	ReverseCamera->Init(Player->GetCar()->Sim, formatf(name, sizeof(name), "%s_reverse", carName));
	WipeoutCamera->Init(Player->GetCar()->Sim, formatf(name, sizeof(name), "%s_wipeout", carName));
	CinematicCamera->Init(Player->GetCar()->Sim, formatf(name, sizeof(name), "%s_cinematic", carName));

#line 317
	View = NEW camViewCS;
#line 318
	Transition = NEW camTransitionCS;
	View->SetTransition(Transition);
	View->SetCam(Cameras[Current]);
	if (ReplayCamera)
		ReplayCamera->Init(Index, Player->Car, View, Cameras[CAMERA_POV]);
	InitViewport();
}

// 0x0046D700
mcPlayerCamera::~mcPlayerCamera()
{
	PreRaceCamera = 0;
	for (int i = 0; i < NUM_CAMERAS; i++)
		delete Cameras[i];
	delete ReverseCamera;
	delete WipeoutCamera;
	delete CinematicCamera;
	delete ReplayCamera;
	delete Transition;
	delete View;
	if (Viewport)
		Viewport->Release();
}

// 0x0046D7A0
void mcPlayerCamera::SetCinematicShot(bool on, int shot)
{
	CinematicCamera->SetShot(shot, ((camTrackCS *)View->Current)->GetMaxDist());
	SetCinematic(on);
}

// 0x0046D7D0
void mcPlayerCamera::Reset()
{
	Displayf("setting cam in reset");
	SetCinematic(false);
	SetReplayCamera(false);
	LookBack(false);
	GoToCurrent(camViewCS::TransitionCut, -1.0f);
	View->Reset();
}

// 0x0046D820
void mcPlayerCamera::UpdateInput()
{
	if (ioKeyboard::KeyPressed(KEY_F6) && (ioKeyboard::KeyDown(KEY_LSHIFT) | ioKeyboard::KeyDown(KEY_RSHIFT)))
		RequestScreenShot("C:\\mc2.bmp");

	if (GAMESTATE->State != mcGameStateBase::STATE_REPLAY && !GAMESTATE->SimulationPaused) {
		mcPlayer *player = PLAYERMGR->GetPlayer(Index);
		if (player->Hud && !player->Hud->IsChatActive() && RACESTATE->State > mcRaceState::STATE_BEFORE_COUNTDOWN) {
			if (Player->Car->GetInput()->GetControl()->IsPressed(ACTION_CAM_UP)) {
				if (!View->IsActive(WipeoutCamera) && !View->IsActive(CinematicCamera) && !View->Transition->IsViewCSInTransition()) {
					if (Current == NUM_CAMERAS - 1)
						SetCamera(CAMERA_POV);
					else
						SetCamera(Clamp(Current + 1, 0, NUM_CAMERAS - 1));
					GoToCurrent(camViewCS::TransitionEaseBoth, -1.0f);
				}
			} else if (Player->Car->GetInput()->GetControl()->IsPressed(ACTION_CAM_DOWN)) {
				if (!View->IsActive(WipeoutCamera) && !View->IsActive(CinematicCamera) && !View->Transition->IsViewCSInTransition()) {
					if (Current == CAMERA_POV)
						SetCamera(NUM_CAMERAS - 1);
					else
						SetCamera(Clamp(Current - 1, 0, NUM_CAMERAS - 1));
					GoToCurrent(camViewCS::TransitionEaseBoth, -1.0f);
				}
			}
			if (Player->Car->GetInput()->GetControl()->GetValue(ACTION_LOOKBACK) != 0.0f)
				LookBack(true);
			else
				LookBack(false);
		}
	}

	if (GAMESTATE->State == mcGameStateBase::STATE_REPLAY || View->IsActive(WipeoutCamera) || View->IsActive(ReverseCamera) ||
		Current == CAMERA_POV)
		return;

	phInst *inst = Player->Car->Sim->GetInst();
	if (!View->IsActive(CinematicCamera) && UseCinematicCamera == true && !View->Transition->IsViewCSInTransition()) {
		mcCar *car = Player->Car;
		phIntersection intersection;
		if (car->Gyro->PitchSign > 0 && !car->GetSim()->WheelFrontLeft->OnGround) {
			SetCinematicShot(true, mcCinematicCS::SHOT_WHEELIE);
		} else if (car->Gyro->PitchSign < 0 && !car->GetSim()->WheelBackLeft->OnGround) {
			SetCinematicShot(true, mcCinematicCS::SHOT_NOSIE);
		} else {
			vehInput *input = car->Input;
			if (input->Handbrake > 0.0f && car->GetSim()->Burnout > 0.5f) {
				SetCinematicShot(true, mcCinematicCS::SHOT_BURNOUT);
			} else if (car->Sim->WheelCount != 2 && car->Gyro->RollSign) {
				SetCinematicShot(true, mcCinematicCS::SHOT_SIDE);
			} else if (car->Sim->WheelCount == 2 && fabsf(input->Roll) > 0.75f) {
				SetCinematicShot(true, mcCinematicCS::SHOT_TURN);
			} else if (car->GetSim()->AirTime > 0.1f && !PHLEVEL->TestSphere(car->GetPosition(), 2.0f, &intersection, inst, 0x11)) {
				// Is there no ground where the car will be in two seconds?
				phSegment segment;
				Vector3 position = Player->Car->Sim->GetMatrix().d;
				position.AddScaled(Player->Car->Sim->GetMatrix().b, 0.5f);
				segment.StartPos.Set(position);
				position.Set(Player->Car->Sim->GetICS()->Velocity);
				position.y -= 2.5f;
				position.Scale(2.0f);
				position.Add(segment.StartPos);
				segment.EndPos.Set(position);
				if (!PHLEVEL->TestSegment(&segment, &intersection, inst, 0x11))
					SetCinematicShot(true, mcCinematicCS::SHOT_AIR);
			}
		}
	}

	switch (CinematicCamera->Shot) {
	case mcCinematicCS::SHOT_AIR:
		{
			phSegment segment;
			phIntersection intersection;
			Vector3 position = Player->Car->Sim->GetMatrix().d;
			position.AddScaled(Player->Car->Sim->GetMatrix().b, 0.5f);
			segment.StartPos.Set(position);
			position.Set(Player->Car->Sim->GetICS()->Velocity);
			position.y -= 1.0f;
			position.Add(segment.StartPos);
			segment.EndPos.Set(position);
			if (PHLEVEL->TestSegment(&segment, &intersection, inst, 0x11) &&
				(Player->Car->GetSim()->AirTime > 0.5f || Player->Car->GetSim()->AirTime <= 0.0f))
				SetCinematic(false);
		}
		break;
	case mcCinematicCS::SHOT_WHEELIE:
		if (Player->Car->Gyro->PitchSign <= 0)
			SetCinematic(false);
		break;
	case mcCinematicCS::SHOT_NOSIE:
		if (Player->Car->Gyro->PitchSign >= 0 && Player->Car->GetSim()->WheelBackLeft->OnGround)
			SetCinematic(false);
		break;
	case mcCinematicCS::SHOT_BURNOUT:
		if (Player->Car->Input->Handbrake == 0.0f || Player->Car->GetSim()->Burnout <= 0.5f)
			SetCinematic(false);
		break;
	case mcCinematicCS::SHOT_SIDE:
		if (!Player->Car->Gyro->RollSign)
			SetCinematic(false);
		break;
	case mcCinematicCS::SHOT_TURN:
		if (Player->Car->Input->Roll == 0.0f)
			SetCinematic(false);
		break;
	case mcCinematicCS::SHOT_REVERSE:
		if (Player->Car->Sim->Transmission->CurrentGear)
			SetCinematic(false);
		break;
	}
}
