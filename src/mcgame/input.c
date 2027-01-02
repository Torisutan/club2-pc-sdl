#include "mcgame/input.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "core/new.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/replay.h"
#include "data/timemgr.h"
#include "input/forcefeedback.h"
#include "input/joystick.h"
#include "mcgame/car.h"
#include "mcgame/caraudio.h"
#include "mcgame/carmodel.h"
#include "mcgame/carpickups.h"
#include "mcgame/control.h"
#include "mcgame/mcdata.h"
#include "mcgame/racestate.h"
#include "ph/material.h"
#include "vector/mathutil.h"
#include "vehicle/transmission.h"
#include "vehicle/wheel.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcgame/player.h"
#include "mchud/hud.h"
#include "mchud/hudMap.h"


#define MPH_TO_MPS 0.447f	// not the exact value, as MPH in mathutil.h is

// 0x0046A3A0
void mcInput::Reset()
{
	vehPlayerInput::Reset();
	ThrottleTime = 0.0f;
	LastSteering = 0.0f;
	memset((void *)&State, 0, sizeof(State));
	StateValid = false;
}

// 0x0046A3D0
void mcInput::Init(mcCar *car, const char *name)
{
	SetCarSim(car->GetSim());
	Car = car;
	CarSim->Transmission->Mode = TransmissionMode;
	SetName(name);
	Unknown08 |= 1;
	Load();
	if (Control)
		Control->Rebuild();
}

// 0x0046A420
void mcInput::SetPlayer(int player)
{
	Player = (short)player;
	Control->SetStick(SelectedStick);
}

// 0x0046A440
void mcInput::ApplySettings(int)
{
	Unknown44 = 0;
	TransmissionMode = SelectedTransmissionMode;
	Control->ApplyBindings();
	if (CarSim)
		CarSim->Transmission->Mode = TransmissionMode;
}

// Plays the forces of a wheel or joystick.
// 0x0046A480
void mcInput::PlayForces()
{
	if (SelectedStick == -1)
		return;
	if (CurrentRace.Unknown159 && CurrentRace.Unknown15C != Player)
		return;
	if (Player < 0)
		return;
	ioForceFeedback *feedback = &FORCEFEEDBACK;
	if (!feedback->IsConnected(SelectedStick))
		return;

	bool wheel = false;
	if (SelectedStick > -1)
		wheel = ioJoystick::GetStick(SelectedStick).IsWheel();

	float speed = (int)CarSim->GetICS()->Velocity.Length() * 0.05f;
	if (speed > 1.0f)
		speed = 1.0f;

	const vehWheel *left = &CarSim->Wheels[0];
	const vehWheel *right = &CarSim->Wheels[1];
	int leftForce = (int)left->TireForceLat;
	int rightForce = right ? (int)right->TireForceLat : 0;
	int force = leftForce + rightForce;
	int direction = force < 0 ? 270 : 90;
	int magnitude = (int)(Min(abs(force) / WheelSlipScale, 1.0f) * WheelSlipForce);

	bool airborne = false;
	if (!CarSim->WheelFrontLeft->OnGround) {
		if (!CarSim->WheelFrontRight) {
			if (!feedback->Airborne[SelectedStick])
				airborne = true;
		} else if (!CarSim->WheelFrontRight->OnGround && !feedback->Airborne[SelectedStick])
			airborne = true;
	}

	if (!GAMESTATE->PausedLocally) {
		if (wheel) {
			feedback->PlayConstant(SelectedStick, magnitude, direction);
			int spring = (int)(speed * WheelSpring);
			feedback->PlaySpring(SelectedStick, 0, spring, spring);
			feedback->PlayDamper(SelectedStick, (int)((1.0f - speed) * WheelDamper));
			if (airborne)
				feedback->PlayAirborne(SelectedStick);
			else
				feedback->StopAirborne(SelectedStick);
		}

		const lvlMaterial *material = CarSim->WheelFrontLeft->Material;
		if (material) {
			int type;
			switch (material->GetPtxIndex(0)) {
			case 0:
				type = ioForceFeedback::SURFACE_SINE;
				break;
			case 2:
				type = ioForceFeedback::SURFACE_TRIANGLE;
				break;
			case 4:
				type = ioForceFeedback::SURFACE_SQUARE;
				break;
			default:
				type = ioForceFeedback::SURFACE_SINE;
				break;
			}
			int period = (int)((10.0f - material->GetWidth()) * 60.0f);
			int bump = (int)(material->GetHeight() * 40000.0f);
			if (period == 0)
				bump = 0;
			feedback->PlaySurface(SelectedStick, type, (int)(bump * speed), (int)(period * speed));
			if (material->GetFriction() < 1.0f)
				feedback->PlaySlipperyRoad(SelectedStick, (int)(1.0f - material->GetFriction() * 7000.0f));
		}
	}
	if (airborne)
		feedback->StopSurface(SelectedStick);
}

// 0x0046A790
void mcInput::UpdateLookBack(int, int)
{
	SetFlag(FLAG_LOOK_BACK, Control->IsPressed(ACTION_CAM_DOWN) || Control->IsPressed(ACTION_CAM_UP));
}

// The gas and the brake are one value: from 1 for full throttle to -1 for full brakes, or for driving backwards after the car has stopped.
// 0x0046A7D0
void mcInput::UpdatePedals(float value, float *throttle, float *brakes, int *direction)
{
	float newThrottle = 0.0f;
	float newBrakes = 0.0f;
	int newDirection = PedalState == PEDALS_REVERSE ? -1 : 1;
	if (fabsf(value) < 0.0001f)
		value = 0.0f;
	float speed = CarSim->Speed;
	if (speed < 10.0f * MPH_TO_MPS && value == 0.0f)
		PedalState = PEDALS_FREE;

	if (PedalState == PEDALS_FREE) {
		if (value < 0.0f) {
			PedalState = PEDALS_REVERSE;
			newDirection = -1;
		} else {
			PedalState = PEDALS_FORWARD;
			newDirection = 1;
		}
	}

	switch (PedalState) {
	case PEDALS_FORWARD:
		if (value < 0.0f) {
			PedalState = PEDALS_BRAKE_FORWARD;
			newBrakes = -value;
			newThrottle = 0.01f;
		} else {
			newThrottle = value;
			newBrakes = 0.0f;
		}
		break;
	case PEDALS_REVERSE:
		if (value > 0.0f) {
			PedalState = PEDALS_BRAKE_REVERSE;
			newBrakes = value;
			newThrottle = 0.0f;
		} else if (value < 0.0f) {
			newThrottle = Car->GetSim()->IsBike() ? 0.1f : -value;
			newBrakes = 0.0f;
		} else if (Car->GetSim()->IsBike()) {
			newThrottle = 0.01f;
			newBrakes = 0.0f;
		}
		break;
	case PEDALS_BRAKE_FORWARD:
		if (value > 0.0f) {
			PedalState = PEDALS_FORWARD;
			newThrottle = value;
			newBrakes = 0.0f;
		} else if (value == 0.0f) {
			newThrottle = 0.01f;
			newBrakes = 0.0f;
		} else if (!Car->GetSim()->IsBike() && speed < 15.0f * MPH_TO_MPS) {
			PedalState = PEDALS_FREE;
			newBrakes = 0.0f;
			newThrottle = -value;
		} else if (Car->GetSim()->IsBike() && speed < 5.0f * MPH_TO_MPS) {
			PedalState = PEDALS_FREE;
			newBrakes = 0.0f;
			newThrottle = 0.0f;
		} else {
			newBrakes = -value;
			newThrottle = 0.01f;
		}
		break;
	case PEDALS_BRAKE_REVERSE:
		if (value < 0.0f) {
			PedalState = PEDALS_REVERSE;
			newThrottle = -value;
			newBrakes = 0.0f;
		} else if (value == 0.0f) {
			PedalState = PEDALS_FREE;
			newThrottle = 0.01f;
			newBrakes = 0.0f;
		} else if (!Car->GetSim()->IsBike() && speed < 15.0f * MPH_TO_MPS) {
			PedalState = PEDALS_FREE;
			newThrottle = 0.0f;
			newBrakes = value;
		} else if (Car->GetSim()->IsBike() && speed < 2.5f * MPH_TO_MPS) {
			PedalState = PEDALS_FREE;
			newBrakes = 0.0f;
			newThrottle = 0.0f;
		} else {
			newBrakes = value;
			newThrottle = 1.0f;
		}
		break;
	}

	*throttle = newThrottle;
	*brakes = newBrakes;
	*direction = newDirection;
}

// How much of the steering is left at this speed.
// 0x0046AAC0
float mcInput::GetSSSFactor(float speed)
{
	float factor = 1.0f;
	if (SSSThreshold != 0.0f) {
		if (speed < SSSThreshold)
			factor = Mul(SSSValue - 1.0f, EaseOut(speed / SSSThreshold)) + 1.0f;
		else
			factor = SSSValue;
	}
	return factor;
}

// Rounds a value from 0 to 1 to what a byte can hold, and gives the byte too.
// 0x0046AB20
static float RoundToByte(float value, unsigned char *byte)
{
	*byte = (unsigned char)(value * 255.0f);
	return *byte * (1.0f / 255.0f);
}

// The same for a value from -1 to 1.
// 0x0046AB50
static float RoundToSignedByte(float value, signed char *byte)
{
	*byte = (signed char)(value * 127.0f);
	return *byte * (1.0f / 127.0f);
}

// 0x0046AB80
void mcInput::Playback()
{
	Throttle = datReplay::GetByte() * (1.0f / 255.0f);
	Brakes = datReplay::GetByte() * (1.0f / 255.0f);
	Handbrake = datReplay::GetByte() * (1.0f / 255.0f);
	Steering = (signed char)datReplay::GetByte() * (1.0f / 127.0f);
	Direction = (signed char)datReplay::GetByte();
	Flags = (short)datReplay::GetShort();
	Pitch = (signed char)datReplay::GetByte() * (1.0f / 127.0f);
	Roll = (signed char)datReplay::GetByte() * (1.0f / 127.0f);
	datTimeManager::SetSeconds(datReplay::GetFloat());
	datTimeManager::SetElapsedTime(datReplay::GetFloat());

	Car->GetSim()->SetGear(Direction);
	CarSim->Steering = Steering;
	CarSim->Throttle = Throttle;
	CarSim->Brakes = Brakes;
	CarSim->Handbrake = Handbrake;
	if (Flags & FLAG_SHIFT_UP) {
		Printf("shift up\n");
		CarSim->Transmission->Upshift();
	} else if (Flags & FLAG_SHIFT_DOWN) {
		Printf("shift down\n");
		CarSim->Transmission->Downshift();
	}
	Car->GetModel()->SetHeadlights((Flags & FLAG_HEADLIGHTS) != 0);
	Car->GetAudio()->SetHorn((Flags & FLAG_HORN) != 0);
	if ((Flags & FLAG_TURBO) && Car->GetSim()->SSTurbo)
		Car->GetSim()->SSTurbo->Activate();
	if ((Flags & FLAG_NITRO) && Car->GetSim()->Nitro)
		Car->GetSim()->Nitro->Activate();
	if ((Flags & FLAG_POWERUP) && Car->Pickups)
		Car->Pickups->UsePowerup((Flags & FLAG_POWERUP_BACKWARDS) != 0);
}

// 0x0046AD60
void mcInput::Record()
{
	if (CurrentRace.Unknown159)
		return;

	unsigned char throttle, brakes, handbrake;
	signed char steering, pitch, roll;
	SetThrottle(RoundToByte(Throttle, &throttle));
	SetBrakes(RoundToByte(Brakes, &brakes));
	SetHandbrake(RoundToByte(Handbrake, &handbrake));
	SetSteering(RoundToSignedByte(Steering, &steering));
	short flags = Flags;
	SetPitch(RoundToSignedByte(Pitch, &pitch));
	SetRoll(RoundToSignedByte(Roll, &roll));

	CarSim->Throttle = Throttle;
	CarSim->Brakes = Brakes;
	CarSim->Handbrake = Handbrake;
	CarSim->Steering = Steering;

	datReplay::RecordByte(throttle);
	datReplay::RecordByte(brakes);
	datReplay::RecordByte(handbrake);
	datReplay::RecordByte(steering);
	datReplay::RecordByte((unsigned char)Direction);
	datReplay::RecordShort(flags);
	datReplay::RecordByte(pitch);
	datReplay::RecordByte(roll);
	datReplay::RecordFloat(datTimeManager::GetSeconds());
	datReplay::RecordFloat(datTimeManager::GetElapsedTime());
}

inline void mcInputState::SetThrottle(float value)
{
	RoundToByte(value, &Throttle);
}

inline void mcInputState::SetBrakes(float value)
{
	RoundToByte(value, &Brakes);
}

inline void mcInputState::SetHandbrake(float value)
{
	RoundToByte(value, &Handbrake);
}

inline void mcInputState::SetSteering(float value)
{
	RoundToSignedByte(value, &Steering);
}

inline void mcInputState::SetPitch(float value)
{
	RoundToSignedByte(value, &Pitch);
}

inline void mcInputState::SetRoll(float value)
{
	RoundToSignedByte(value, &Roll);
}

// Gives the input of the local player to the network, and takes that of the others from it.
// 0x0046AE90
void mcInput::Synchronize()
{
	if (!CurrentRace.Unknown159)
		return;

	mcInputState *state = &State;
	if (CurrentRace.Unknown15C == Player) {
		state->SetThrottle(Throttle);
		state->SetBrakes(Brakes);
		state->SetHandbrake(Handbrake);
		state->SetSteering(Steering);
		state->Gear = (unsigned char)Gear;
		state->Flags = Flags;
		state->SetPitch(Pitch);
		state->SetRoll(Roll);
		state->Direction = (signed char)Direction;
		StateValid = true;
	}
	if (!StateValid)
		return;

	Throttle = state->GetThrottle();
	Brakes = state->GetBrakes();
	Handbrake = state->GetHandbrake();
	Steering = state->GetSteering();
	Gear = state->Gear;
	Flags = state->Flags;
	Pitch = state->GetPitch();
	Roll = state->GetRoll();
	Direction = state->Direction;

	Car->GetSim()->SetGear(Direction);
	CarSim->Throttle = Throttle;
	CarSim->Brakes = Brakes;
	CarSim->Handbrake = Handbrake;
	CarSim->Steering = Steering;
	if (Flags & FLAG_SHIFT_UP)
		CarSim->Transmission->Upshift();
	else if (Flags & FLAG_SHIFT_DOWN)
		CarSim->Transmission->Downshift();
	Car->GetModel()->SetHeadlights((Flags & FLAG_HEADLIGHTS) != 0);
	if (RACESTATE->State < 6 && !GAMESTATE->SimulationPaused)
		Car->GetAudio()->SetHorn((Flags & FLAG_HORN) != 0);
	if ((Flags & FLAG_TURBO) && Car->GetSim()->SSTurbo)
		Car->GetSim()->SSTurbo->Activate();
	if ((Flags & FLAG_NITRO) && Car->GetSim()->Nitro)
		Car->GetSim()->Nitro->Activate();
	if ((Flags & FLAG_POWERUP) && Car->Pickups)
		Car->Pickups->UsePowerup((Flags & FLAG_POWERUP_BACKWARDS) != 0);
}

// The key for the headlights, for a text on the screen.
// 0x0046B130
const wchar_t *mcInput::GetHeadlightsInputText()
{
	static wchar_t text[32];
	GetActionInputText(0, ACTION_HEADLIGHTS, text, 32);
	return text;
}

// 0x0046B150
void mcInput::SetState(const mcInputState &state)
{
	State = state;
	StateValid = true;
}

// 0x0046B180
void mcInput::FileIO(datParser &parser)
{
	parser.AddValue("SteerRate", &SteerRate);
	parser.AddValue("HandbrakeRate", &HandbrakeRate);
	parser.AddValue("DriftRate", &DriftRate);
	parser.AddValue("SSSValue", &SSSValue);
	parser.AddValue("SSSThreshold", &SSSThreshold);
}

// 0x0046B200
mcInput::mcInput(int player, int transmissionMode, int controller)
	: vehPlayerInput((short)player)
{
	CarSim = 0;
	PedalOnLeftStick = false;
	TransmissionMode = transmissionMode;
	Unknown4C = 65.0f;
	Unknown40 = 3;
	Control = NEW mcControl;
	SetPlayer(controller);
	ApplySettings(player);
	Direction = 0;
	LastSteering = 0.0f;
	SSSValue = 1.0f;
	HandbrakeRate = 0.0f;
	DriftRate = 1.0f;
	SSSThreshold = 25.0f;
	SteerRate = 10.0f;
	WheelSlipScale = 12000.0f;
	WheelSlipForce = 9000.0f;
	WheelSpring = 1000.0f;
	WheelDamper = 8000.0f;
	memset((void *)&State, 0, sizeof(State));
	StateValid = false;
}

// 0x0046B320
mcInput::~mcInput()
{
	if (Control) {
		delete Control;
		Control = 0;
	}
}

// How far to steer to start a drift.
static const float DRIFT_STEERING = 0.75f;

// i % count for a negative i too.
template <class T>
inline T Wrap(const T &i, const T &count)
{
	return i % count + (i < 0 ? count : 0);
}

// 0x0046B360
void mcInput::UpdateKeyboard()
{
	if (CurrentRace.GetPlayer() == Player) {
		Control->Update();

		float pedals = 0.0f;
		if (!GAMESTATE->PausedLocally) {
			if (Control->IsGasOnBrakeAxis()) {
				pedals = -Control->GetValue(ACTION_ANALOG_BRAKE);
			} else {
				pedals = -Control->GetValue(ACTION_ANALOG_GAS_BRAKE);
				pedals -= Control->GetValue(ACTION_ANALOG_GAS);
				pedals += Control->GetValue(ACTION_ANALOG_BRAKE);
			}
			pedals -= Control->GetValue(ACTION_BRAKE);
			pedals += Control->GetValue(ACTION_GAS);
			if (pedals < -1.0f)
				pedals = -1.0f;
			else if (pedals > 1.0f)
				pedals = 1.0f;
		}
		Brakes = 0.0f;
		Throttle = 0.0f;
		Direction = 0;
		UpdatePedals(pedals, &Throttle, &Brakes, &Direction);

		int automatic = CarSim->Transmission->Mode == vehTransmission::MODE_AUTOMATIC;
		Gear = (short)CarSim->Transmission->CurrentGear;

		float handbrake = !GAMESTATE->PausedLocally && Control->GetValue(ACTION_HANDBRAKE) != 0.0f ? 1.0f : 0.0f;
		if (HandbrakeRate > 0.0f && handbrake > Handbrake)
			Approach(Handbrake, handbrake, HandbrakeRate, datTimeManager::GetSeconds());
		else
			Handbrake = handbrake;
		if (Direction < 0 && Handbrake > 0.0f)
			Throttle = 0.0f;

		bool wheel = false;
		if (SelectedStick > -1)
			wheel = ioJoystick::GetStick(SelectedStick).IsWheel();

		float steering = Steering;
		Steering = 0.0f;
		Steering = Control->GetValue(ACTION_ANALOG_STEER);
		Steering -= Control->GetValue(ACTION_STEER_LEFT);
		Steering += Control->GetValue(ACTION_STEER_RIGHT);
		if (Steering > 1.0f)
			Steering = 1.0f;
		if (Steering < -1.0f)
			Steering = -1.0f;
		if (wheel) {
			bool left = Steering < 0.0f;
			if (left)
				Steering *= -1.0f;
			float linear = Steering;
			Steering = sqrtf(Steering);
			Steering = (linear + Steering) * 0.5f;
			if (left)
				Steering *= -1.0f;
		}

		int drift = 0;
		if (SelectedStick != -1 && ioJoystick::GetStick(SelectedStick).HasDevice() && !wheel) {
			float factor = GetSSSFactor(CarSim->GetSpeed());
			float driftRate = DriftRate;
			if (driftRate > 0.0f && Steering > 0.95f && factor * 0.9f < steering)
				Approach(steering, Steering, driftRate, datTimeManager::GetSeconds());
			else if (driftRate > 0.0f && Steering < -0.95f && factor * -0.9f > steering)
				Approach(steering, Steering, driftRate, datTimeManager::GetSeconds());
			else if (SteerRate > 0.0f)
				Approach(steering, factor * Steering, SteerRate, datTimeManager::GetSeconds());
			else
				steering = factor * Steering;
			if (Control->GetValue(ACTION_WEIGHT_XFER) != 0.0f) {
				if (Steering > DRIFT_STEERING && LastSteering <= DRIFT_STEERING)
					drift = 1;
				else if (Steering < -DRIFT_STEERING && LastSteering >= -DRIFT_STEERING)
					drift = 1;
			}
			Steering = Clamp(steering, -1.0f, 1.0f);
		} else {
			if (Control->GetValue(ACTION_WEIGHT_XFER) != 0.0f) {
				if (Steering > DRIFT_STEERING && LastSteering <= DRIFT_STEERING)
					drift = 1;
				else if (Steering < -DRIFT_STEERING && LastSteering >= -DRIFT_STEERING)
					drift = 1;
			}
		}
		LastSteering = Steering;
		SetFlag(FLAG_DRIFT, drift != 0);
		SetFlag(FLAG_WEIGHT_TRANSFER, Control->GetValue(ACTION_WEIGHT_XFER) != 0.0f);
		UpdateLookBack(0, Unknown44);

		if (!GAMESTATE->PausedLocally && Control->GetValue(ACTION_HEADLIGHTS) != 0.0f) {
			if (Car->Pickups && Car->Pickups->CanUsePowerup()) {
				Flags &= ~FLAG_HEADLIGHTS;
				Flags |= FLAG_POWERUP;
			} else {
				Flags &= ~FLAG_POWERUP;
				Flags |= FLAG_HEADLIGHTS;
			}
		} else {
			Flags &= ~(FLAG_HEADLIGHTS | FLAG_POWERUP);
		}
		SetFlag(FLAG_POWERUP_BACKWARDS, !GAMESTATE->PausedLocally && Control->GetValue(ACTION_LOOKBACK) != 0.0f);

		if (!GAMESTATE->PausedLocally && Control->GetValue(ACTION_NITRO) != 0.0f) {
			carNitro *nitro = Car->GetSim()->Nitro;
			carSSTurbo *turbo = Car->GetSim()->SSTurbo;
			if (turbo->CanActivate()) {
				Flags &= ~FLAG_NITRO;
				Flags |= FLAG_TURBO;
			} else if (nitro && nitro->HasCharge() && !turbo->Active) {
				Flags &= ~FLAG_TURBO;
				Flags |= FLAG_NITRO;
			}
		} else {
			Flags &= ~(FLAG_TURBO | FLAG_NITRO);
		}
		SetFlag(FLAG_HORN, !GAMESTATE->PausedLocally && Control->GetValue(ACTION_HORN) != 0.0f);

		if (!GAMESTATE->PausedLocally && Control->IsPressed(ACTION_MAP) && RACESTATE->State < 6) {
			hudMapGlobal *map = GetPlayer(Player)->GetHud()->GetGlobalMap();
			if (map->IsVisible())
				map->SetVisible(false);
			else
				map->SetVisible(true);
		}
		if (!GAMESTATE->PausedLocally && Control->IsPressed(ACTION_MAP_ZOOM_IN))
			Unknown40 = Wrap(Unknown40 + 1, 4);
		if (!GAMESTATE->PausedLocally && Control->IsPressed(ACTION_MAP_ZOOM_OUT))
			Unknown40 = Wrap(Unknown40 - 1, 4);
		if (!GAMESTATE->PausedLocally && Control->IsPressed(ACTION_MUSIC_DOWN))
			AUDIOMGR->PreviousSong();
		if (!GAMESTATE->PausedLocally && Control->IsPressed(ACTION_MUSIC_UP))
			AUDIOMGR->NextSong();

		if (Flags & (FLAG_WEIGHT_TRANSFER | FLAG_DRIFT)) {
			float pitch = Control->GetValue(ACTION_ANALOG_STEER_UP_DN);
			if (Control->GetValue(ACTION_STEER_UP) != 0.0f)
				pitch += 1.0f;
			if (Control->GetValue(ACTION_STEER_DOWN) != 0.0f)
				pitch -= 1.0f;
			if (SteerRate > 0.0f && !(Flags & FLAG_DRIFT))
				Approach(Pitch, pitch, SteerRate, datTimeManager::GetSeconds());
			else
				Pitch = pitch;

			float roll = Control->GetValue(ACTION_ANALOG_STEER);
			if (Control->GetValue(ACTION_STEER_RIGHT) != 0.0f)
				roll += 1.0f;
			if (Control->GetValue(ACTION_STEER_LEFT) != 0.0f)
				roll -= 1.0f;
			if (SteerRate > 0.0f && !(Flags & FLAG_DRIFT))
				Approach(Roll, roll, SteerRate, datTimeManager::GetSeconds());
			else
				Roll = roll;
		} else {
			Pitch = 0.0f;
			Roll = 0.0f;
		}

		if (!automatic) {
			if (Control->IsPressed(ACTION_SHIFT_UP))
				Flags |= FLAG_SHIFT_UP;
			else if (Control->IsPressed(ACTION_SHIFT_DOWN))
				Flags |= FLAG_SHIFT_DOWN;
			else
				Flags &= ~(FLAG_SHIFT_UP | FLAG_SHIFT_DOWN);
			if (Flags & FLAG_SHIFT_UP)
				CarSim->Transmission->Upshift();
			else if (Flags & FLAG_SHIFT_DOWN)
				CarSim->Transmission->Downshift();
		}
		Gear = (short)CarSim->Transmission->CurrentGear;

		if (!CurrentRace.Unknown159) {
			Car->GetSim()->SetGear(Direction);
			Car->GetSim()->Steering = Steering;
			Car->GetSim()->Throttle = Throttle;
			Car->GetSim()->Brakes = Brakes;
			Car->GetSim()->Handbrake = Handbrake;
			if (!automatic)
				Car->GetSim()->Transmission->SetCurrentGear(Gear);
			Car->GetModel()->SetHeadlights((Flags & FLAG_HEADLIGHTS) != 0);
			if (RACESTATE->State < 6 && !GAMESTATE->SimulationPaused)
				Car->GetAudio()->SetHorn((Flags & FLAG_HORN) != 0);
			if ((Flags & FLAG_TURBO) && Car->GetSim()->SSTurbo)
				Car->GetSim()->SSTurbo->Activate();
			if ((Flags & FLAG_NITRO) && Car->GetSim()->Nitro)
				Car->GetSim()->Nitro->Activate();
			if ((Flags & FLAG_POWERUP) && Car->Pickups)
				Car->Pickups->UsePowerup((Flags & FLAG_POWERUP_BACKWARDS) != 0);
		}
	}
	mcInput::PlayForces();
	Synchronize();
}
