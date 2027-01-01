#include "input.h"


// 0x00575330
vehInput::vehInput(short player)
{
	Player = player;
	Device = 0;
	Throttle = 0.0f;
	Brakes = 0.0f;
	Handbrake = 0.0f;
	Steering = 0.0f;
	Pitch = 0.0f;
	Roll = 0.0f;
	Gear = 0;
	Flags = 0;
}

// 0x00575370
vehInput::~vehInput()
{
}

// 0x00575380
void vehInput::Reset()
{
	Throttle = 0.0f;
	Brakes = 0.0f;
	Handbrake = 0.0f;
	Steering = 0.0f;
	Pitch = 0.0f;
	Roll = 0.0f;
	Gear = 0;
	Flags = 0;
}
