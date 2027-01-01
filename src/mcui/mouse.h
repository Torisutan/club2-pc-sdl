// All names here are ours, also that of the file. The code is at 0x0044D410-0x0044D53F, before keyboard.c.
#ifndef MCUI_MOUSE_H
#define MCUI_MOUSE_H

#include "data/refcount.h"

// The position of the mouse in the coordinates of the widgets, which are others while a window is drawn.
class mcUiMouse : public datRefCount {
public:
	mcUiMouse();
	~mcUiMouse();

	void SetOrigin(int x, int y);
	void GetOrigin(int &x, int &y);
	void SetScale(float x, float y);
	void GetScale(float &x, float &y);
	int GetX();
	int GetY();

	static mcUiMouse *Instance;

private:
	int OriginX;                         // +0x08
	int OriginY;                         // +0x0C
	float ScaleX;                        // +0x10
	float ScaleY;                        // +0x14
};

#endif
