// The window of the game. The file name is in the exe, the names are from fireboyd78 and the Midtown Madness 2 linker map (winpipe.obj),
// but for WindowProc, menuId, windowMenu, windowStyle, windowRect and clientRect.
#include "gfx/pipeline.h"
#include "gfx/d3d9.h"
#include "gfx/palmode.h"
#include "gfx/viewport.h"
#include "core/new.h"
#include "data/args.h"
#include "data/regress.h"
#include "input/input.h"
#include "input/mouse.h"
#include "input/winpriv.h"


IDirect3D9 *lpD3D9;                                      // 0x00858368, name from fireboyd78
IDirect3DDevice9 *lpD3DDevice;
gfxViewport *gfxPipeline::VP;                            // 0x00858378
gfxViewport *gfxPipeline::OrthoVP;                       // 0x00858394
gfxViewport *gfxPipeline::m_Viewport;                    // 0x008583A0
HWND hwndParent;
HWND hwndMain;
bool inWindow;
bool isMaximized;
bool useReference;
bool useSoftware;
bool useAgeSoftware;
bool useBlade;
bool useSysMem;
int iconId;
static HMENU windowMenu;
unsigned int gfxPipeline::Flags;
int gfxPipeline::m_Y;
float gfxPipeline::m_fHeight;
static const char *windowTitle;
int gfxPipeline::m_X;
static LONG windowStyle;
static WORD menuId;
float gfxPipeline::m_fWidth;
static RECT clientRect;
static RECT windowRect;
static ATOM ATOM_class;
bool bWinBorder = true;
int gfxPipeline::m_iWidth = 640;
int gfxPipeline::m_iHeight = 480;
int gfxPipeline::m_ColorDepth = 32;
int gfxPipeline::m_ZDepth = 32;
static char className[] = "gfxWindow";

// 0x005ED500
static LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
	switch (message) {
	case WM_SYSCOMMAND:
		// The Alt key does not open the menu while the game runs.
		if ((wParam & 0xFFF0) == SC_KEYMENU && !(gfxPipeline::Flags & gfxPipeline::FLAG_INACTIVE))
			return 0;
		return InputWindowProc(window, message, wParam, lParam);
	case WM_ACTIVATEAPP:
		if (wParam || datRegress::IsActive())
			gfxPipeline::Flags &= ~gfxPipeline::FLAG_INACTIVE;
		else
			gfxPipeline::Flags |= gfxPipeline::FLAG_INACTIVE;
		return InputWindowProc(window, message, wParam, lParam);
	case WM_CLOSE:
		gfxPipeline::Flags = gfxPipeline::Flags & ~gfxPipeline::FLAG_INACTIVE | gfxPipeline::FLAG_QUIT;
		return 0;
	}
	return InputWindowProc(window, message, wParam, lParam);
}

// 0x005ED590
void gfxPipeline::gfxWindowCreate(const char *title)
{
	if (windowTitle)
		title = windowTitle;
	if (hwndMain)
		return;

	if (!ATOM_class) {
		WNDCLASS windowClass;
		memset(&windowClass, 0, sizeof(windowClass));
		windowClass.style = CS_HREDRAW | CS_VREDRAW;
		windowClass.lpfnWndProc = WindowProc;
		windowClass.cbClsExtra = 0;
		windowClass.cbWndExtra = 0;
		windowClass.hInstance = 0;
		windowClass.hIcon = iconId ? LoadIcon(GetModuleHandle(0), MAKEINTRESOURCE(iconId)) : LoadIcon(0, IDI_APPLICATION);
		windowClass.hCursor = LoadCursor(0, IDC_ARROW);
		windowClass.hbrBackground = CreateSolidBrush(RGB(0, 0, 0));
		windowClass.lpszMenuName = MAKEINTRESOURCE(menuId);
		windowClass.lpszClassName = className;
		ATOM_class = RegisterClass(&windowClass);
	}

	HWND parent = inWindow ? hwndParent : 0;
	HDC screen = GetDC(0);
	int screenWidth = GetDeviceCaps(screen, HORZRES);
	int screenHeight = GetDeviceCaps(screen, VERTRES);
	ReleaseDC(0, screen);

	DWORD style;
	if (inWindow)
		style = (parent ? WS_CHILD : bWinBorder ? WS_CAPTION | WS_SYSMENU : WS_POPUP) | (isMaximized ? WS_MAXIMIZE : 0);
	else
		style = WS_POPUP | WS_SYSMENU;
	style &= ~WS_SYSMENU;

	RECT rect;
	SetRect(&rect, 0, 0, m_iWidth, m_iHeight);
	AdjustWindowRect(&rect, style, FALSE);
	if (m_X == -1)
		m_X = (screenWidth - (rect.right - rect.left)) >> 1;
	if (m_Y == -1)
		m_Y = (screenHeight - (rect.bottom - rect.top)) >> 1;
	hwndMain = CreateWindowEx(0, className, title, style, m_X, m_Y, rect.right - rect.left, rect.bottom - rect.top, parent, windowMenu,
		0, 0);
	windowStyle = GetWindowLong(hwndMain, GWL_STYLE);
	GetWindowRect(hwndMain, &windowRect);
	GetClientRect(hwndMain, &clientRect);
	if (datRegress::IsActive()) {
		SetWindowPos(hwndMain, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
		return;
	}
	ShowWindow(hwndMain, SW_SHOWNORMAL);
	UpdateWindow(hwndMain);
	SetFocus(hwndMain);
}

// 0x005ED7E0
void gfxPipeline::SetRes(int width, int height, int depth, int zDepth, bool)
{
	if (datArgParser::Get("ref")) {
		useReference = true;
		useSoftware = true;
	}
	else if (datArgParser::Get("blade") || datArgParser::Get("bladed")) {
		useBlade = true;
		useSoftware = true;
	}
	else if (datArgParser::Get("swage")) {
		useAgeSoftware = true;
		useSoftware = true;
	}
	else if (datArgParser::Get("sw"))
		useSoftware = true;
	if (datArgParser::Get("sysmem"))
		useSysMem = true;
	if (datArgParser::Get("novblank"))
		FrameInterval = 0;
	if (datArgParser::Get("window"))
		inWindow = true;
	else if (datArgParser::Get("fs") || datArgParser::Get("fullscreen"))
		inWindow = false;

	datArgParser::Get("width", 0, width);
	datArgParser::Get("height", 0, height);
	datArgParser::Get("cdepth", 0, depth);
	datArgParser::Get("zdepth", 0, zDepth);
	gfxInitRefreshRate();
	if (isMaximized) {
		width = GetSystemMetrics(SM_CXFULLSCREEN);
		height = GetSystemMetrics(SM_CYFULLSCREEN);
		m_X = m_Y = 0;
	}
	m_ColorDepth = depth;
	m_ZDepth = zDepth;
	useSysMem = useSoftware;
	m_iWidth = width;
	m_iHeight = height;
	m_fWidth = width;
	m_fHeight = height;
	ioMouse::SetScreenSize(width, height);
}

// 0x005ED9C0
gfxViewport *gfxPipeline::CreateViewport()
{
#line 302
	return NEW gfxViewport;
}

// 0x005ED9F0
void gfxPipeline::Manage()
{
	if (!g_keybDev)
		ioInput::Update();
	for (;;) {
		MSG message;
		BOOL found;
		if ((Flags & (FLAG_INACTIVE | FLAG_UNKNOWN8)) && !(Flags & FLAG_KEEP_RUNNING))
			found = GetMessage(&message, 0, 0, 0);
		else
			found = PeekMessage(&message, 0, 0, 0, PM_REMOVE);
		if (!found)
			break;
		TranslateMessage(&message);
		DispatchMessage(&message);
	}
	if (g_keybDev)
		ioInput::Update();
}

// 0x005EDA80
void gfxPipeline::SetTitle(const char *title)
{
	windowTitle = title;
	if (hwndMain)
		SetWindowText(hwndMain, title);
}
