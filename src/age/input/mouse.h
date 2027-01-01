// Names: ioMouse in mc2hook, mc2hook/age/input/mouse.h (MIT), and the Midtown Madness 2 linker map. m_Width, m_Height and
// m_WindowWheel have our names.
#ifndef INPUT_MOUSE_H
#define INPUT_MOUSE_H

struct HWND__;

class ioMouse {
public:
	static void Begin(bool useWindow);
	static void End();
	static void Update();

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
	static bool HasWheel() { return m_HasWheel; }

private:
	friend class ioMapper;
	friend long __stdcall InputWindowProc(HWND__ *window, unsigned int message, unsigned int wParam, long lParam);

	static bool m_UseWindow;              // take the buttons from the messages of the window
	static int m_X;
	static int m_dX;
	static int m_Height;
	static int m_WindowWheel;
	static unsigned int m_WindowButtons;
	static int m_Y;
	static int m_Width;
	static unsigned int m_Buttons;
	static int m_dZ;
	static unsigned int m_LastButtons;
	static int m_dY;
	static bool m_HasWheel;
	static float m_InvWidth;
	static float m_InvHeight;
};

#endif
