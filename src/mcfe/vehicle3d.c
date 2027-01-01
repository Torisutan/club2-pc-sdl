// The class returns the class name of its base, and the exe has no file name for it: see the header.
#include "mcfe/vehicle3d.h"
#include "data/timemgr.h"
#include "input/deadzone.h"
#include "input/keyboard.h"
#include "input/pad.h"
#include "mcfe/colors.h"
#include "mcfe/names.h"
#include "ui/base.h"
#include "vector/mathutil.h"


// 0x004264B0
mcFeVehicle3d::mcFeVehicle3d(const char *name, int priority)
	: mcUiVehicle3d(name, priority), TurnSpeed(PI), StickUsed(false)
{
	AddDisplayType("Regular");
	Unknown78 = false;
}

// How far the player turns the car in this frame, with two keys or the right stick of any pad.
// 0x004265A0
float mcFeVehicle3d::GetTurn()
{
	float turn = 0.0f;
	float low = 0.0f;
	float high = 0.0f;
	if (ioKeyboard::KeyDown(KEY_PAGEUP)) {
		turn = 0.8f;
	} else if (ioKeyboard::KeyDown(KEY_PAGEDOWN)) {
		turn = -0.8f;
	} else {
		for (int i = 0; i < ioPad::MaxPads; i++) {
			const ioPad &pad = ioPad::GetPad(i);
			if (pad.AreSticksOn() && pad.IsConnected()) {
				turn = AddDeadZone(pad.GetRightX(), 0.4f);
				// Some pads have no second stick and always give -1.
				if (turn > -0.9999 && turn != 0.0f)
					StickUsed = true;
				if (turn < 0.0f)
					low = Min(low, turn);
				else
					high = Max(high, turn);
			}
		}
		if (StickUsed)
			turn = low + high;
	}
	return turn * (datTimeManager::GetSeconds() * TurnSpeed);
}

// 0x004266D0
float mcFeVehicle3d::TurnBy(float angle)
{
	return Wrap(GetTurn() + angle, -PI, PI);
}

// 0x00426700
void mcFeVehicle3d::Update()
{
	if (IsActive()) {
		uiRef<uiWidget> colors;
		if (uiBase::Get()->Find(mcFeNames::Colors, colors, "mcFeColors")) {
			SetAmbientLight(static_cast<mcFeColors &>(*colors).GetColor(mcFeColors::VehicleAmbient, false), 0);
			SetLightColor(0, static_cast<mcFeColors &>(*colors).GetColor(mcFeColors::VehicleLight0, false), 0);
			SetLightColor(1, static_cast<mcFeColors &>(*colors).GetColor(mcFeColors::VehicleLight1, false), 0);
			SetLightColor(2, static_cast<mcFeColors &>(*colors).GetColor(mcFeColors::VehicleLight2, false), 0);
			SetSmokeColor(static_cast<mcFeColors &>(*colors).GetColor(mcFeColors::VehicleSmoke, false), 0);
		}
	}
	mcUiVehicle3d::Update();
}
