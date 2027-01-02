// Names: see input.h.
#include "input.h"
#include "joystick.h"
#include "keyboard.h"
#include "mouse.h"
#include "pad.h"
#include "forcefeedback.h"
#include "data/regress.h"


bool ioInput::bUseJoystick = true;
bool ioInput::bUseKeyboard = true;
void (*ioInput::UpdateCallbacks[MaxCallbacks])();

// 0x00604820
void ioInput::Begin()
{
	if (datRegress::IsActive())
		bUseJoystick = false;
	if (bUseJoystick) {
		ioJoystick::BeginAll();
		FORCEFEEDBACK.Begin();
	}
	ioPad::BeginAll();
}

// 0x00604860
void ioInput::End()
{
	ioPad::EndAll();
	if (bUseJoystick) {
		FORCEFEEDBACK.End();
		ioJoystick::EndAll();
	}
}

// 0x006048A0
void ioInput::Update()
{
	ioMouse::Update();
	if (bUseKeyboard)
		ioKeyboard::Update();
	if (bUseJoystick)
		ioJoystick::UpdateAll();
	ioPad::UpdateAll();
	for (int i = 0; i < MaxCallbacks; i++) {
		if (UpdateCallbacks[i])
			UpdateCallbacks[i]();
	}
}
