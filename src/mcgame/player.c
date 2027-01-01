#include "mcgame/player.h"

#include <math.h>
#include <string.h>
#include "core/new.h"
#include "core/output.h"
#include "data/args.h"
#include "data/asset.h"
#include "data/resource.h"
#include "data/stream.h"
#include "data/string.h"
#include "fx/billboard.h"
#include "fx/ptx.h"
#include "gfx/color.h"
#include "gfx/draw.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "mcai/ambientaudio.h"
#include "mcai/manager.h"
#include "mcai/railnetwork.h"
#include "mceffects/carreflection.h"
#include "mceffects/chunks.h"
#include "mceffects/glass.h"
#include "mceffects/handofgod.h"
#include "mceffects/mceffects.h"
#include "mceffects/mcrain.h"
#include "mceffects/swptx.h"
#include "mceffects/turboblurx.h"
#include "mcgame/cardamage.h"
#include "mcgame/carmodel.h"
#include "mcgame/carpickups.h"
#include "mcgame/carstuck.h"
#include "mcgame/control.h"
#include "mcgame/factory.h"
#include "mcgame/input.h"
#include "mcgame/mcdata.h"
#include "mcgame/mcresource.h"
#include "mcgame/netmgr.h"
#include "mcgame/pausemenu.h"
#include "mcgame/playercamera.h"
#include "mcgame/playermgr.h"
#include "mcgame/racemgr.h"
#include "mcgame/racestate.h"
#include "mchud/hud.h"
#include "mchud/popup.h"
#include "mclevel/envmap.h"
#include "mclevel/level.h"
#include "mclevel/glows.h"
#include "mclevel/occluder.h"
#include "mclevel/pvs.h"
#include "mcped/pedmgr.h"
#include "ph/collider.h"
#include "snd_control/control3d.h"
#include "vector/mathutil.h"
#include "data/timemgr.h"


#define RAD_TO_DEG (180.0f / PI)

bool PausedBeforeKeyboard;

// Where DrawPosition writes, from the bottom left of the screen. Our names.
static int PositionTextY = 20;                           // 0x006627D8
static int PositionTextX = 30;                           // 0x006627DC

// 0x004687C0
mcPlayer::mcPlayer(int index, const char *carName, int controller, bool hasView)
{
	Device = SelectedDevice;
	Index = index;
	Hud = 0;
	Unknown64 = true;
	if (hasView) {
#line 172
		Rain = NEW mcRain;
		Rain->Player = Index;
	} else {
		Rain = 0;
	}
	if (hasView)
#line 180
		HandOfGod = NEW mcHandOfGod;
	else
		HandOfGod = 0;

	bool medium = false;
	if (CurrentRace.UseResources && !datArgParser::Get("noplayerresources")) {
		if (!CurrentRace.Unknown159 && CurrentRace.NumViews >= 3)
			medium = true;

		// The files are only opened and closed again here.
		char path[256];
		Stream *stream;
		formatf(path, sizeof(path), "%s/vehicle/%s", "resource_x", carName);
		if (stream = ASSETP->Open(path, "rsc", false, true))
			stream->Close();
		if (stream = ASSETP->Open(path, "rnt", false, true))
			stream->Close();
		formatf(path, sizeof(path), "%s/vehicle/%s_med", "resource_x", carName);
		if (stream = ASSETP->Open(path, "rsc", false, true))
			stream->Close();
		if (stream = ASSETP->Open(path, "rnt", false, true))
			stream->Close();
		formatf(path, sizeof(path), "%s/vehicle/%s_ai", "resource_x", carName);
		if (stream = ASSETP->Open(path, "rsc", false, true))
			stream->Close();
		if (stream = ASSETP->Open(path, "rnt", false, true))
			stream->Close();

		formatf(path, sizeof(path), "%s_bound", carName);
		formatf(path, sizeof(path), "%s/vehicle/%s%s", "resource_x", carName, medium ? "_med" : "");
		Resources = GetResourceLoader()->FUN_00614fc0(path, RESOURCE_RACE);
		ResourceNames = FUN_006150a0(path, Resources);
	}

	mcPlayerFactory factory(carName, 0, index, controller);
	Car = factory.Make();
	if (!CurrentRace.Unknown159)
		Car->GetSim()->UpdateLocks();
	if (hasView)
#line 273
		Camera = NEW mcPlayerCamera(index, this, carName);
	else
		Camera = 0;

	if (CurrentRace.UseResources && !datArgParser::Get("noplayerresources")) {
		ResourceNames->FUN_00614d90();
		ResourceNames = 0;
	}

	ShowPosition = false;
	Unknown54 = true;
	if (datArgParser::Get("noPlayerPos"))
		Unknown54 = false;
	memset(&State, 0, sizeof(State));
	StateValid = false;
	FlagTime = 0.0f;
	FlagPlayers = 0;
}

// 0x00468B60
void mcPlayer::CreateHud()
{
	Hud = hudHud::Create(Index);
}

// 0x00468B80
void mcPlayer::Reset()
{
	mcRacer::Reset();
	if (Camera)
		Camera->Reset();
	if (Hud) {
		Hud->Reset();
		Hud->SetVisible(true);
	}
	InputDisabled = false;
	Unknown64 = true;
	if (HandOfGod)
		HandOfGod->Reset();
	State.Clear();
	StateValid = false;
	FlagTime = 0.0f;
	FlagPlayers = 0;
	Unknown48 = false;
	Unknown44 = 0;
	PausedBeforeKeyboard = false;
	Car->GetSim()->SSTurbo->ShowBlur = true;
}

// 0x00468C10
void mcPlayer::RemoveCar()
{
	Car->Remove();
}

// 0x00468C20
void mcPlayer::SetHudVisible(bool visible)
{
	if (Hud)
		Hud->SetVisible(visible);
}

// Opens or closes the line where the player writes a message, and the pause menu with it.
// 0x00468C40
void mcPlayer::ToggleKeyboard()
{
	if (!Hud)
		return;
	if (NETMGR->IsActive() && NETMGR->GetPhase() == mcNetManager::PHASE_LOADING_GAME)
		return;
	if (PAUSEMENU->OptionsPopup->Kind == mcPopup::KIND_6)
		return;

	if (GAMESTATE->PausedLocally) {
		if (Hud->IsChatActive()) {
			Hud->SetChatActive(false);
			if (RACESTATE->State == 11) {
				Displayf("ToggleKeyboard: Race Over");
				PAUSEMENU->Open("Race Over");
				GAMESTATE->Post(mcGameStateBase::REQUEST_RESUME);
			} else if (RACESTATE->State == 10) {
				Displayf("ToggleKeyboard: results");
				RACEMGR->Race->Unknown98(true);
				GAMESTATE->Post(mcGameStateBase::REQUEST_RESUME);
			} else if (RACEMGR->Race->Players[CurrentRace.Unknown15C].Finished) {
				Displayf("ToggleKeyboard: finished");
				RACEMGR->Race->Unknown98(true);
				GAMESTATE->Post(mcGameStateBase::REQUEST_RESUME);
			} else if (PausedBeforeKeyboard) {
				Displayf("ToggleKeyboard: was paused when activated");
				PAUSEMENU->OpenPause(PAUSEMENU->GetPlayer());
			} else {
				Displayf("ToggleKeyboard: Requesting resume locally and sim");
				GAMESTATE->Post(mcGameStateBase::REQUEST_RESUME);
				GAMESTATE->Post(mcGameStateBase::REQUEST_RESUME_SIMULATION);
				if (RACESTATE->State == mcRaceState::STATE_RACING) {
					Displayf("ToggleKeyboard: in racing state...");
					int player = CurrentRace.Unknown159 ? CurrentRace.Unknown15C : 0;
					if (PLAYERMGR->GetMode(player) == vehCarSim::MODE_UNKNOWN1) {
						Displayf("ToggleKeyboard: but, local player is in drivable start, erroneously");
						PLAYERMGR->EnableInput(true, true);
						PLAYERMGR->SetMode(vehCarSim::MODE_DRIVE);
					}
				}
			}
			Car->GetInput()->Control->Update();
			PLAYERMGR->EnableInput(true, true);
		} else {
			Displayf("ToggleKeyboard: bring up keyboard, already locally paused");
			Hud->SetChatActive(true);
			PausedBeforeKeyboard = true;
			PAUSEMENU->Popup->Clear();
			PAUSEMENU->CloseAllBut(0);
		}
	} else {
		if (!Hud->IsChatActive()) {
			if (RACEMGR->Race->Players[CurrentRace.Unknown15C].Finished) {
				Displayf("ToggleKeyboard: keyboard wasn't active, and finished");
				PAUSEMENU->Popup->Clear();
				PAUSEMENU->CloseAllBut(0);
				PausedBeforeKeyboard = true;
			} else {
				Displayf("ToggleKeyboard: keyboard wasn't active, wasn't paused");
				PausedBeforeKeyboard = false;
			}
			Hud->SetChatActive(true);
			GAMESTATE->Post(mcGameStateBase::REQUEST_PAUSE_LOCALLY);
		} else if (RACEMGR->Race->Players[CurrentRace.Unknown15C].Finished) {
			Displayf("ToggleKeyboard: keyboard active, turn it off and show results");
			Hud->SetChatActive(false);
			RACEMGR->Race->Unknown98(true);
		} else {
			Hud->SetChatActive(false);
		}
	}
}

// 0x00468F60
void mcPlayer::UpdateInput()
{
	if (Hud) {
		bool paused = GAMESTATE->PausedLocally;
		mcControl *control = Car->GetInput()->Control;
		bool talk = control->IsPressed(ACTION_TALK);
		bool talkKey = IsActionKeyPressed(ACTION_TALK);
		if (CurrentRace.Unknown159 && (paused ? talkKey : talk))
			ToggleKeyboard();
	}
	if (Camera)
		Camera->UpdateInput();
}

// 0x00468FD0
void mcPlayer::SetState(const mcCarState &state)
{
	State = state;
	StateValid = true;
}

// 0x00468FF0
void mcPlayer::GetPositionAndHeading(const Matrix34 &matrix, Vector4 &position)
{
	position.x = matrix.d.x;
	position.y = matrix.d.y;
	position.z = matrix.d.z;

	Vector3 direction;
	direction.x = matrix.c.x;
	direction.y = 0.0f;
	direction.z = matrix.c.z;
	direction.Normalize();
	position.w = acosf(direction.Dot(Vector3(0.0f, 0.0f, 1.0f))) * RAD_TO_DEG;
	if (direction.x < 0.0f)
		position.w = 360.0f - position.w;
}

// 0x00469080
void mcPlayer::DrawPosition()
{
	char text[128];
	formatf(text, sizeof(text), " %3.1fx %3.1fy %3.1fz %3.1fo, %s", Position.x, Position.y, Position.z, Position.w, "SANW-MC2RECOVER:27Jul2009_17.14.40");
	gfxDrawFont(PositionTextX, gfxPipeline::m_iHeight - PositionTextY, text, -1);
}

// 0x004690F0
void mcPlayer::EnableInput(bool on, bool all)
{
	InputDisabled = !on;
	if (all)
		Car->Input->Device = Device;
	else
		Car->Input->Device = -1;
}

// 0x00469120
mcPlayer *GetPlayer(int index)
{
	return PLAYERMGR->GetPlayer(index);
}

// 0x00469140
mcPlayer::~mcPlayer()
{
	delete Rain;
	delete Camera;
	delete Hud;
	delete HandOfGod;
}

// 0x004691A0
void mcPlayer::Draw()
{
	if (!Camera)
		return;

	// From 0 at 60 mph to 1 at 120 mph.
	float factor = Car->Sim->GetSpeed() - 60.0f * MPH;
	if (factor < 0.0f) {
		factor = 0.0f;
	} else {
		factor *= 1.0f / (60.0f * MPH);
		if (factor > 1.0f)
			factor = 1.0f;
	}
	LEVEL->Pvs->SpeedFactors[CurrentRace.Players[Index].View] = factor;

	gfxPipeline::SetViewport(Camera->Viewport);
	gfxRenderState::SetZWriteEnable(true);
	if (LEVEL) {
		Vector3 color;
		LEVEL->Skyhat.GetClearColor(color);
		gfxCompare compare = gfxRenderState::GetAlphaCompare();
		gfxRenderState::SetAlphaCompare(gfxCompareAlways);
		gfxPipeline::Clear(3, PackColor(color.x, color.y, color.z, 0.0f), 1.0f, 0);
		gfxRenderState::SetAlphaCompare(compare);
	} else {
		gfxPipeline::Clear(3, gfxPipeline::ClearColor, 1.0f, 0);
	}

	int view = CurrentRace.Players[Index].View;
	Vector3 position = Camera->GetMatrix().d;
	Vector3 direction = Camera->GetMatrix().c;
	OCCLUDERS->Update(position, direction, view, Camera->GetMatrix());
	OCCLUDERS->SetView(view);
	Camera->SetView();
	mcCarReflection::FUN_00511e20();
	FUN_0057bca0();
	if (LEVEL && LEVEL->EnvMap)
		LEVEL->EnvMap->Position = &Car->GetPosition();

	gfxRenderState::SetWorld(M34_IDENTITY);
	LEVEL->DrawView(Camera->GetMatrix());

	gfxRenderState::SetAlphaBlend(true);
	gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
	gfxRenderState::SetZTestEnable(true);
	gfxRenderState::SetZWriteEnable(true);
	gfxRenderState::SetWorld(M34_IDENTITY);
	mcCarReflection::Begin(1);
	gfxRenderState::SetTexture(0);
	aiCopMgr::Draw();
	CHUNKMGR->Draw();
	gfxRenderState::SetZWriteEnable(false);
	mcCarReflection::End();

	RACEMGR->Race->DrawCheckpoints(Index);
	mcCarReflection::Begin(1);
	GLASSMGR->Draw();
	mcCarReflection::End();
	GLOWS->DrawGlows();
	mcCarReflection::Begin(1);
	if (Rain)
		Rain->Draw();
	mcCarReflection::End();
	aiCopMgr::FUN_004aa950();
	DrawHeadlights();
	gfxRenderState::SetZTestEnable(true);
	mcCarReflection::Begin(1);
	fxParticlesMgr::GetInstance()->Cull(-1);
	SWPTX->Draw();
	mcCarReflection::End();
	DrawExplosions();
	DrawSparks();
	if (CurrentRace.NumViews == 1)
		GLOWS->DrawSun(0.0f, 0.05f, 0.0f, 0.0f, 50.0f, 5.0f);

	RACEMGR->Race->DrawPickUps(Index);
	for (int i = 0; i < RACERS->Count; i++)
		if (RACERS->Racers[i] && RACERS->Racers[i]->GetCar()->Pickups)
			RACERS->Racers[i]->GetCar()->Pickups->Draw();
	RACEMGR->Race->Unknown1C();
	if (HandOfGod)
		HandOfGod->Draw();
	if (CurrentRace.Players[Index].Unknown20 >= 0)
		mcTurboBlur::Draw(CurrentRace.Players[Index].Unknown20);
	if (ShowPosition)
		DrawPosition();
	if (Hud)
		Hud->Draw();
}

// 0x00469530
void mcPlayer::UpdatePaused()
{
	if (Camera)
		Camera->UpdatePaused();
	if (Hud)
		Hud->Update();
	if (CurrentRace.Players[Index].Unknown18 >= 0)
		UpdateInput();
	GetPositionAndHeading(Car->Sim->GetMatrix(), Position);
}


// 0x00469590
void mcPlayer::UpdateRemote()
{
	if (CurrentRace.Unknown15C == Index)
		return;
	const mcNetSettings *settings = NETMGR->Players[Index].Smoothing.Settings;
	if (!StateValid)
		return;

	Matrix34 current;
	current.Set(Car->Sim->GetICS()->Matrix);
	Matrix34 goal;
	State.Position.ToMatrix34(goal);
	Vector3 velocity;
	velocity.Set(Car->Sim->GetICS()->Velocity);
	Vector3 goalVelocity;
	goalVelocity.Set(State.Velocity);
	bool moved = false;
	bool velocityChanged = false;

	// The other machine says that the two cars touch, this one does not.
	mcPlayer *local = GetPlayer(CurrentRace.Unknown15C);
	if (State.Collisions & (1 << CurrentRace.Unknown15C) && !(((mcCarDamage *)local->Car->Damage)->Collisions & (1 << Index)) &&
		local->Car->Pickups->HasFlag && local->Car->Pickups->CanLoseFlag()) {
		FlagTime = 1.0f;
		FlagPlayers |= 1 << Index;
	}

	Vector3 delta;
	if (FlagTime > 0.0f && FlagPlayers & (1 << Index)) {
		FlagTime -= datTimeManager::GetSeconds();
		if (!(((mcCarDamage *)local->Car->Damage)->Collisions & (1 << Index)) && local->Car->Pickups->HasFlag &&
			local->Car->Pickups->CanLoseFlag()) {
			delta.Subtract(local->GetMatrix().d, current.d);
			if (delta.Dot(velocity) > 0.0f) {
				delta.Normalize();
				delta.y = 0.0f;
				velocity.AddScaled(delta, 5.0f * MPH);
				velocityChanged = true;
				// Retail calls both and does not use the results: probably what is left of a message.
				goalVelocity.Mag();
				velocity.Mag();
			}
		} else {
			FlagPlayers &= ~(1 << Index);
		}
	} else {
		FlagPlayers &= ~(1 << Index);
	}

	if (!velocityChanged) {
		Vector3 positionDelta;
		positionDelta.Subtract(goal.d, current.d);
		float error = positionDelta.Mag();
		if (settings->Position.Snap && error > settings->Position.SnapLimit) {
			current.Set(goal);
			moved = true;
		} else if (settings->Position.Smooth && error > settings->Position.SmoothLimit) {
			Vector3 position;
			position.Set(current.d);
			position.AddScaled(positionDelta, settings->Position.GetPart(error));
			current.d.Set(position);
			moved = true;
		}

		Vector3 velocityDelta;
		velocityDelta.Subtract(goalVelocity, velocity);
		float speedError = velocityDelta.Mag();
		if (settings->Velocity.Snap && speedError > settings->Velocity.SnapLimit) {
			velocity.Set(goalVelocity);
			velocityChanged = true;
		} else if (settings->Velocity.Smooth && velocityDelta.Mag() > settings->Velocity.SmoothLimit) {
			velocity.AddScaled(velocityDelta, settings->Velocity.GetPart(speedError));
			velocityChanged = true;
		}
	}

	Quaternion rotation;
	rotation.FromMatrix34(current);
	Quaternion goalRotation;
	goalRotation.FromMatrix34(goal);
	if (rotation.Dot(goalRotation) < 0.0f)
		rotation.Negate();
	float angle = goalRotation.Angle(rotation);
	if (settings->SnapRotation && angle > settings->RotationSnapLimit) {
		current.Set3x3(goal);
		moved = true;
	} else if (settings->SmoothRotation && angle > settings->RotationSmoothLimit) {
		rotation.Slerp(((angle > 0.0f ? 1.0f : -1.0f) * settings->RotationQuadratic * angle + settings->RotationLinear) * angle +
			settings->RotationConstant, rotation, goalRotation);
		current.FromQuaternion(rotation);
		moved = true;
	}

	if (moved) {
		if (current.Determinant3x3() == 0.0f) {
			Warningf("Determinant==0 for player");
			current.FUN_00607280(0.99f);
		}
		Car->Sim->SetMatrix(current);
		Car->Sim->UpdateInstMatrix();
		Car->Sim->Collider->SetLastMatrix(Car->Sim->GetMatrix());
	}
	if (velocityChanged)
		Car->Sim->GetICS()->SetVelocity(velocity);
}

// 0x00469B90
void mcPlayer::Update()
{
	if (Camera)
		Camera->UpdateCar();
	if (Hud)
		Hud->Update();
	if (CurrentRace.Players[Index].Unknown18 >= 0)
		UpdateInput();
	if (Camera) {
		Matrix34 matrix = Camera->GetMatrix();
		Vector3 position;
		position.Subtract(matrix.d, matrix.c);
		matrix.d.Add(matrix.c);
		matrix.d.Add(matrix.c);
		snd3DControl::SetListener(matrix, &position, Camera->View->Type == camViewCS::TransitionCut);
		Camera->Update();
	}
	if (CurrentRace.Unknown159)
		UpdateRemote();
	GetPositionAndHeading(Car->Sim->GetMatrix(), Position);
	RAILNETWORK->Obstacles->Update(this);
	aiRailNetwork *network = RAILNETWORK;
	network->SetPlayer(Index, GetMatrix(), Car->Sim->GetSpeed());
	if (PEDMGR)
		PEDMGR->SetPlayer(Index, GetMatrix());
	if (AMBIENTAUDIO && Camera)
		AMBIENTAUDIO->SetListener(Camera->GetMatrix().d, Car->Sim->GetMatrix().d, Car->Sim->GetICS()->Velocity);

	if (CurrentRace.Unknown159 && CurrentRace.Unknown15C == Index) {
		State.Position.FromMatrix34(Car->Sim->GetICS()->Matrix);
		State.Velocity.Set(Car->Sim->GetICS()->Velocity);
		State.Collisions = ((mcCarDamage *)Car->Damage)->Collisions;
		StateValid = true;
		if (NETMGR->IsActive() && NETMGR->GetPhase() != mcNetManager::PHASE_LOADING_GAME)
			NETMGR->SendCarState(Index, State, Car->GetInput()->State);
	}
	if (Rain) {
		Rain->Speed = Car->Sim->GetSpeed();
		Rain->Update(&Car->GetModel()->GroundMatrix);
	}
	if (Car->Stuck && Car->Stuck->State == vehStuck::STATE_FLIP && Car->GetSim()->Mode == vehCarSim::MODE_DRIVE &&
		!RACEMGR->Race->Players[CurrentRace.GetPlayer()].Finished && HandOfGod)
		HandOfGod->Start();
}
