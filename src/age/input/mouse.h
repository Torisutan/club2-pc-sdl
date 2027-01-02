// Names: ioMouse in mc2hook, mc2hook/age/input/mouse.h (MIT), and the Midtown Madness 2 linker map. m_Width and m_Height
// have our names.
#ifndef INPUT_MOUSE_H
#define INPUT_MOUSE_H

class ioMouse {
public:
	static void Update();
	static void TurnWheel(int steps) { Wheel += steps; }	// our name: the window reports it, up is positive

	// The size of the screen, which the position is scaled to. Our name; 0x005ED7E0 does this.
	static void SetScreenSize(int width, int height)
	{
		m_Width = width;
		m_Height = height;
		m_InvWidth = 1.0f / width;
		m_InvHeight = 1.0f / height;
	}

	// Our names. The position is a part of the width of the screen.
	static float GetX() { return m_X * m_InvWidth; }
	static unsigned int GetButtons() { return m_Buttons; }
	static int GetPixelX() { return m_X; }
	static int GetPixelY() { return m_Y; }
	static unsigned int GetChangedButtons() { return m_Buttons ^ m_LastButtons; }
	static unsigned int GetPressedButtons() { return (m_LastButtons ^ m_Buttons) & m_Buttons; }
	static int GetDeltaX() { return m_dX; }
	static int GetDeltaY() { return m_dY; }
	static int GetWheel() { return m_dZ; }

private:
	friend class ioMapper;

	static int m_X;
	static int m_dX;
	static int m_Height;
	static int m_Y;
	static int m_Width;
	static unsigned int m_Buttons;
	static int m_dZ;
	static unsigned int m_LastButtons;
	static int m_dY;
	static int Wheel;                                    // since the last Update, our name
	static float m_InvWidth;
	static float m_InvHeight;
};

#endif
