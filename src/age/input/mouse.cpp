// Names: see mouse.h.
#include "mouse.h"
#include "data/regress.h"
#include <SDL3/SDL.h>


extern SDL_Window *gfxWindow;

int ioMouse::m_X;
int ioMouse::m_dX;
int ioMouse::m_Height;
int ioMouse::m_Y;
int ioMouse::m_Width;
unsigned int ioMouse::m_Buttons;
int ioMouse::m_dZ;
unsigned int ioMouse::m_LastButtons;
int ioMouse::m_dY;
int ioMouse::Wheel;
float ioMouse::m_InvWidth;
float ioMouse::m_InvHeight;

// 0x006046D0
void ioMouse::Update()
{
	if (datRegress::IsActive())
		return;

	float x, y;
	SDL_MouseButtonFlags buttons = SDL_GetMouseState(&x, &y);
	int width, height;
	SDL_GetWindowSize(gfxWindow, &width, &height);
	m_X = (int)x * m_Width / width;
	m_Y = (int)y * m_Height / height;
	m_LastButtons = m_Buttons;
	m_Buttons = (buttons & SDL_BUTTON_LMASK ? 0x01 : 0) | (buttons & SDL_BUTTON_RMASK ? 0x02 : 0) | (buttons & SDL_BUTTON_MMASK ? 0x04 : 0)
		| (buttons & SDL_BUTTON_X1MASK ? 0x08 : 0) | (buttons & SDL_BUTTON_X2MASK ? 0x10 : 0);

	SDL_GetRelativeMouseState(&x, &y);
	m_dX = (int)x;
	m_dY = (int)y;
	m_dZ = Wheel;
	Wheel = 0;
}
