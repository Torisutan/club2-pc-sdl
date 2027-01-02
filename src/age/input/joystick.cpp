// Names: see joystick.h.
#include "joystick.h"
#include "core/output.h"
#include <SDL3/SDL.h>
#include <string.h>

int ioJoystick::StickCount;
ioJoystick ioJoystick::STICKS[MaxSticks];

// The buttons of a gamepad in our order. The triggers are axes for SDL.
static const SDL_GamepadButton GamepadButtons[] = {
	SDL_GAMEPAD_BUTTON_NORTH, SDL_GAMEPAD_BUTTON_EAST, SDL_GAMEPAD_BUTTON_SOUTH, SDL_GAMEPAD_BUTTON_WEST,
	SDL_GAMEPAD_BUTTON_INVALID, SDL_GAMEPAD_BUTTON_INVALID, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER,
	SDL_GAMEPAD_BUTTON_BACK, SDL_GAMEPAD_BUTTON_INVALID, SDL_GAMEPAD_BUTTON_LEFT_STICK, SDL_GAMEPAD_BUTTON_RIGHT_STICK,
	SDL_GAMEPAD_BUTTON_START
};
enum { LEFT_TRIGGER = 4, RIGHT_TRIGGER = 5, TRIGGER_DOWN = 0x2000 };

// The way a hat is pushed, by the bits that SDL has for up, right, down and left.
static const short HatAngles[16] = { -1, 0, 9000, 4500, 18000, -1, 13500, -1, 27000, 31500, -1, -1, 22500, -1, -1, -1 };

// 0x00604D10
bool ioJoystick::IsWheel() const
{
	return m_Device && SDL_GetJoystickType(m_Device) == SDL_JOYSTICK_TYPE_WHEEL;
}

const char *ioJoystick::GetName() const
{
	const char *name = SDL_GetJoystickName(m_Device);
	return name ? name : "";
}

// 0x00604D60
void ioJoystick::Begin(unsigned int id)
{
	for (int i = 0; i < 8; i++)
		Axes[i] = 0x8000;
	for (int i = 0; i < 4; i++)
		Povs[i] = -1;

	if (SDL_IsGamepad(id)) {
		Gamepad = SDL_OpenGamepad(id);
		m_Device = SDL_GetGamepadJoystick(Gamepad);
		AxisCount = 8;
		ButtonCount = SDL_arraysize(GamepadButtons);
		PovCount = 1;
	} else {
		m_Device = SDL_OpenJoystick(id);
		AxisCount = SDL_min(SDL_GetNumJoystickAxes(m_Device), 8);
		ButtonCount = SDL_min(SDL_GetNumJoystickButtons(m_Device), MaxButtons);
		PovCount = SDL_min(SDL_GetNumJoystickHats(m_Device), 4);
	}
	if (!m_Device)
		Errorf("Cannot open %s: %s", SDL_GetJoystickNameForID(id), SDL_GetError());
}

// 0x00604ED0
void ioJoystick::Update()
{
	if (!m_Device)
		return;

	memcpy(LastButtonStates, ButtonStates, sizeof(ButtonStates));
	if (Gamepad) {
		Axes[0] = SDL_GetGamepadAxis(Gamepad, SDL_GAMEPAD_AXIS_LEFTX) + 0x8000;
		Axes[1] = SDL_GetGamepadAxis(Gamepad, SDL_GAMEPAD_AXIS_LEFTY) + 0x8000;
		Axes[2] = SDL_GetGamepadAxis(Gamepad, SDL_GAMEPAD_AXIS_RIGHTX) + 0x8000;
		Axes[5] = SDL_GetGamepadAxis(Gamepad, SDL_GAMEPAD_AXIS_RIGHTY) + 0x8000;
		int left = SDL_GetGamepadAxis(Gamepad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER);
		int right = SDL_GetGamepadAxis(Gamepad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER);
		Axes[6] = 0x8000 - left;
		Axes[7] = 0x8000 - right;

		for (int i = 0; i < ButtonCount; i++)
			ButtonStates[i] = SDL_GetGamepadButton(Gamepad, GamepadButtons[i]) ? 0x80 : 0;
		ButtonStates[LEFT_TRIGGER] = left > TRIGGER_DOWN ? 0x80 : 0;
		ButtonStates[RIGHT_TRIGGER] = right > TRIGGER_DOWN ? 0x80 : 0;

		Povs[0] = HatAngles[(SDL_GetGamepadButton(Gamepad, SDL_GAMEPAD_BUTTON_DPAD_UP) ? SDL_HAT_UP : 0)
			| (SDL_GetGamepadButton(Gamepad, SDL_GAMEPAD_BUTTON_DPAD_RIGHT) ? SDL_HAT_RIGHT : 0)
			| (SDL_GetGamepadButton(Gamepad, SDL_GAMEPAD_BUTTON_DPAD_DOWN) ? SDL_HAT_DOWN : 0)
			| (SDL_GetGamepadButton(Gamepad, SDL_GAMEPAD_BUTTON_DPAD_LEFT) ? SDL_HAT_LEFT : 0)];
	} else {
		for (int i = 0; i < AxisCount; i++)
			Axes[i] = SDL_GetJoystickAxis(m_Device, i) + 0x8000;
		for (int i = 0; i < ButtonCount; i++)
			ButtonStates[i] = SDL_GetJoystickButton(m_Device, i) ? 0x80 : 0;
		for (int i = 0; i < PovCount; i++)
			Povs[i] = HatAngles[SDL_GetJoystickHat(m_Device, i) & 15];
	}

	LastButtons = Buttons;
	Buttons = 0;
	for (int i = 0; i < ButtonCount; i++) {
		if (ButtonStates[i])
			Buttons |= 1u << i;
	}
}

// 0x00605020
void ioJoystick::End()
{
	if (Gamepad)
		SDL_CloseGamepad(Gamepad);
	else if (m_Device)
		SDL_CloseJoystick(m_Device);
	Gamepad = 0;
	m_Device = 0;
}

// 0x00605050
void ioJoystick::BeginAll()
{
	if (!SDL_InitSubSystem(SDL_INIT_GAMEPAD)) {
		Errorf("No joysticks: %s", SDL_GetError());
		return;
	}
	int count;
	SDL_JoystickID *ids = SDL_GetJoysticks(&count);
	for (int i = 0; i < count && StickCount < MaxSticks; i++)
		STICKS[StickCount++].Begin(ids[i]);
	SDL_free(ids);
}

// 0x006050D0
void ioJoystick::UpdateAll()
{
	for (int i = 0; i < StickCount; i++)
		STICKS[i].Update();
}

// 0x00605100
void ioJoystick::EndAll()
{
	while (StickCount)
		STICKS[--StickCount].End();
	SDL_QuitSubSystem(SDL_INIT_GAMEPAD);
}
