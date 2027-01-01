// Names: the Midtown Madness 2 linker map (winpriv.obj). The static functions have our names.
#include "winpriv.h"
#include "eventq.h"
#include "keyboard.h"
#include "mouse.h"
#include "data/regress.h"


IDirectInput8W *lpDI;
winDispatchable *winDispatchable::Dispatchables[MaxDispatchables];
UINT winDispatchable::Messages[MaxDispatchables];
int winDispatchable::Count;

static int CaptureCount;

// The buttons of the mouse, from the parameter of a message.
// 0x00605700
static int GetButtons(WPARAM wParam)
{
	int buttons = 0;
	if (wParam & MK_LBUTTON)
		buttons |= 1;
	if (wParam & MK_RBUTTON)
		buttons |= 2;
	if (wParam & MK_MBUTTON)
		buttons |= 4;
	return buttons;
}

// The scan code as DirectInput has it.
// 0x00605730
static int GetKey(WPARAM wParam, LPARAM lParam)
{
	unsigned char key = ((unsigned char *)&lParam)[2];
	if (lParam & 0x1000000) {	// an extended key
		switch (key) {
		case DIK_LCONTROL:
			return DIK_RCONTROL;
		case DIK_LMENU:
			return DIK_RMENU;
		case DIK_RETURN:
			return DIK_NUMPADENTER;
		case DIK_NUMPAD7:
			return DIK_HOME;
		case DIK_NUMPAD8:
			return DIK_UP;
		case DIK_NUMPAD9:
			return DIK_PRIOR;
		case DIK_NUMPAD4:
			return DIK_LEFT;
		case DIK_NUMPAD6:
			return DIK_RIGHT;
		case DIK_NUMPAD1:
			return DIK_END;
		case DIK_NUMPAD2:
			return DIK_DOWN;
		case DIK_NUMPAD3:
			return DIK_NEXT;
		case DIK_NUMPAD0:
			return DIK_INSERT;
		case DIK_DECIMAL:
			return DIK_DELETE;
		case DIK_SLASH:
			return DIK_DIVIDE;
		}
	}
	return key;
}

// 0x00605830
static void CaptureMouse(HWND window)
{
	if (CaptureCount++ == 0)
		SetCapture(window);
}

// 0x00605850
static void ReleaseMouse()
{
	if (--CaptureCount == 0)
		ReleaseCapture();
}

// 0x00605860
LRESULT CALLBACK InputWindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
	if (datRegress::IsActive())
		return DefWindowProc(window, message, wParam, lParam);

	RECT rect;
	GetClientRect(window, &rect);

	switch (message) {
	case WM_MOUSEWHEEL:
		ioMouse::m_WindowWheel += (short)HIWORD(wParam) / WHEEL_DELTA;
		return 0;

	case WM_XBUTTONDOWN:
		if (HIWORD(wParam) == XBUTTON1) {
			ioMouse::m_WindowButtons |= 0x08;
			ioMouse::m_X = (short)LOWORD(lParam) * ioMouse::m_Width / rect.right;
			ioMouse::m_Y = (short)HIWORD(lParam) * ioMouse::m_Height / rect.bottom;
			ioEventQueue::Queue(ioEvent::X1_DOWN, ioMouse::m_X, ioMouse::m_Y, GetButtons(wParam));
		} else if (HIWORD(wParam) == XBUTTON2) {
			ioMouse::m_WindowButtons |= 0x10;
			ioMouse::m_X = (short)LOWORD(lParam) * ioMouse::m_Width / rect.right;
			ioMouse::m_Y = (short)HIWORD(lParam) * ioMouse::m_Height / rect.bottom;
			ioEventQueue::Queue(ioEvent::X2_DOWN, ioMouse::m_X, ioMouse::m_Y, GetButtons(wParam));
		}
		CaptureMouse(window);
		return TRUE;

	case WM_XBUTTONUP:
		if (HIWORD(wParam) == XBUTTON1) {
			ioMouse::m_WindowButtons &= ~0x08;
			ioMouse::m_X = (short)LOWORD(lParam) * ioMouse::m_Width / rect.right;
			ioMouse::m_Y = (short)HIWORD(lParam) * ioMouse::m_Height / rect.bottom;
			ioEventQueue::Queue(ioEvent::X1_UP, ioMouse::m_X, ioMouse::m_Y, GetButtons(wParam));
		} else if (HIWORD(wParam) == XBUTTON2) {
			ioMouse::m_WindowButtons &= ~0x10;
			ioMouse::m_X = (short)LOWORD(lParam) * ioMouse::m_Width / rect.right;
			ioMouse::m_Y = (short)HIWORD(lParam) * ioMouse::m_Height / rect.bottom;
			ioEventQueue::Queue(ioEvent::X2_UP, ioMouse::m_X, ioMouse::m_Y, GetButtons(wParam));
		}
		ReleaseMouse();
		return TRUE;

	case WM_RBUTTONDOWN:
		ioMouse::m_WindowButtons |= 0x02;
		ioMouse::m_X = (short)LOWORD(lParam) * ioMouse::m_Width / rect.right;
		ioMouse::m_Y = (short)HIWORD(lParam) * ioMouse::m_Height / rect.bottom;
		ioEventQueue::Queue(ioEvent::RIGHT_DOWN, ioMouse::m_X, ioMouse::m_Y, GetButtons(wParam));
		CaptureMouse(window);
		return 0;

	case WM_RBUTTONUP:
		ioMouse::m_WindowButtons &= ~0x02;
		ioMouse::m_X = (short)LOWORD(lParam) * ioMouse::m_Width / rect.right;
		ioMouse::m_Y = (short)HIWORD(lParam) * ioMouse::m_Height / rect.bottom;
		ioEventQueue::Queue(ioEvent::RIGHT_UP, ioMouse::m_X, ioMouse::m_Y, GetButtons(wParam));
		ReleaseMouse();
		return 0;

	case WM_MBUTTONDOWN:
		ioMouse::m_WindowButtons |= 0x04;
		ioMouse::m_X = (short)LOWORD(lParam) * ioMouse::m_Width / rect.right;
		ioMouse::m_Y = (short)HIWORD(lParam) * ioMouse::m_Height / rect.bottom;
		ioEventQueue::Queue(ioEvent::MIDDLE_DOWN, ioMouse::m_X, ioMouse::m_Y, GetButtons(wParam));
		CaptureMouse(window);
		return 0;

	case WM_MBUTTONUP:
		ioMouse::m_WindowButtons &= ~0x04;
		ioMouse::m_X = (short)LOWORD(lParam) * ioMouse::m_Width / rect.right;
		ioMouse::m_Y = (short)HIWORD(lParam) * ioMouse::m_Height / rect.bottom;
		ioEventQueue::Queue(ioEvent::MIDDLE_UP, ioMouse::m_X, ioMouse::m_Y, GetButtons(wParam));
		ReleaseMouse();
		return 0;

	case WM_CAPTURECHANGED:
		ioMouse::m_WindowButtons = 0;
		CaptureCount = 0;
		return 0;

	case WM_ACTIVATEAPP:
		if (wParam) {
			char buffer;
			ioKeyboard::GetBufferedInput(&buffer, 0);
		}
		return DefWindowProc(window, message, wParam, lParam);

	case WM_CHAR:
		ioEventQueue::Queue(ioEvent::CHARACTER, 0, 0, wParam);
		return 0;

	case WM_SYSKEYDOWN:
		if (wParam == VK_F4)
			PostMessage(window, WM_CLOSE, 0, 0);
		// fall through
	case WM_KEYDOWN: {
		int key = GetKey(wParam, lParam);
		if (!g_keybDev)
			ioKeyboard::m_Keys[0][key] = 0x80;
		ioEventQueue::Queue(ioEvent::KEY_DOWN, 0, 0, key);
		return 0;
	}

	case WM_LBUTTONDOWN:
		ioMouse::m_WindowButtons |= 0x01;
		ioMouse::m_X = (short)LOWORD(lParam) * ioMouse::m_Width / rect.right;
		ioMouse::m_Y = (short)HIWORD(lParam) * ioMouse::m_Height / rect.bottom;
		ioEventQueue::Queue(ioEvent::LEFT_DOWN, ioMouse::m_X, ioMouse::m_Y, GetButtons(wParam));
		CaptureMouse(window);
		return 0;

	case WM_MOUSEMOVE:
		ioMouse::m_X = (short)LOWORD(lParam) * ioMouse::m_Width / rect.right;
		ioMouse::m_Y = (short)HIWORD(lParam) * ioMouse::m_Height / rect.bottom;
		ioEventQueue::Queue(ioEvent::MOUSE_MOVE, ioMouse::m_X, ioMouse::m_Y, GetButtons(wParam));
		return 0;

	case WM_SYSKEYUP:
	case WM_KEYUP: {
		int key = GetKey(wParam, lParam);
		if (!g_keybDev)
			ioKeyboard::m_Keys[0][key] = 0;
		ioEventQueue::Queue(ioEvent::KEY_UP, 0, 0, key);
		return 0;
	}

	case WM_LBUTTONUP:
		ioMouse::m_WindowButtons &= ~0x01;
		ioMouse::m_X = (short)LOWORD(lParam) * ioMouse::m_Width / rect.right;
		ioMouse::m_Y = (short)HIWORD(lParam) * ioMouse::m_Height / rect.bottom;
		ioEventQueue::Queue(ioEvent::LEFT_UP, ioMouse::m_X, ioMouse::m_Y, GetButtons(wParam));
		ReleaseMouse();
		return 0;
	}

	for (int i = 0; i < winDispatchable::Count; i++) {
		if (winDispatchable::Messages[i] == message)
			winDispatchable::Dispatchables[i]->WindowProc(window, message, wParam, lParam);
	}
	return DefWindowProc(window, message, wParam, lParam);
}

// 0x00605FE0
void diInit()
{
	if (!lpDI)
		CHECK(DirectInput8Create(GetModuleHandle(0),DIRECTINPUT_VERSION,IID_IDirectInput8W,(void**)&lpDI,NULL));
}
