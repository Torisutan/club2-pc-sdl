// The file name is ours.
#include "mcui/mouse.h"
#include "input/mouse.h"


mcUiMouse *mcUiMouse::Instance;

// 0x0044D410
mcUiMouse::mcUiMouse()
{
	OriginX = 0;
	OriginY = 0;
	ScaleX = 1.0f;
	ScaleY = 1.0f;
	Instance = this;
}

// 0x0044D440
mcUiMouse::~mcUiMouse()
{
	Instance = 0;
}

// 0x0044D460
void mcUiMouse::SetOrigin(int x, int y)
{
	OriginX = x;
	OriginY = y;
}

// 0x0044D480
void mcUiMouse::GetOrigin(int &x, int &y)
{
	x = OriginX;
	y = OriginY;
}

// 0x0044D4A0
void mcUiMouse::SetScale(float x, float y)
{
	ScaleX = x;
	ScaleY = y;
}

// 0x0044D4C0
void mcUiMouse::GetScale(float &x, float &y)
{
	x = ScaleX;
	y = ScaleY;
}

// 0x0044D4E0
int mcUiMouse::GetX()
{
	return (int)((ioMouse::GetPixelX() - OriginX) * ScaleX);
}

// 0x0044D500
int mcUiMouse::GetY()
{
	return (int)((ioMouse::GetPixelY() - OriginY) * ScaleY);
}
