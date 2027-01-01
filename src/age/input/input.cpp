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
void ioInput::Begin(bool useWindow)
{
	if (datRegress::IsActive())
		bUseJoystick = false;
	ioMouse::Begin(useWindow);
	if (bUseKeyboard)
		ioKeyboard::Begin(useWindow);
	if (bUseJoystick)
		ioJoystick::BeginAll();
	ioPad::BeginAll();
}

// 0x00604860
void ioInput::End()
{
	ioPad::EndAll();
	if (bUseJoystick)
		ioJoystick::EndAll();
	if (bUseKeyboard)
		ioKeyboard::End();
	ioMouse::End();
}

// 0x00604890
void ioInput::Poll()
{
	if (bUseJoystick)
		ioJoystick::PollAll();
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
