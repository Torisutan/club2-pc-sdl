// The window of the game. The file name is in the exe, the names are from fireboyd78 and the Midtown Madness 2 linker map (winpipe.obj),
// but for gfxWindow, which was the name of its class.
#include "gfx/pipeline.h"
#include "gfx/d3d9.h"
#include "gfx/palmode.h"
#include "gfx/viewport.h"
#include "core/new.h"
#include "data/args.h"
#include "data/regress.h"
#include "core/output.h"
#include "input/input.h"
#include "input/keyboard.h"
#include "input/mouse.h"
#include "input/winpriv.h"
#include <SDL3/SDL.h>


IDirect3D9 *lpD3D9;                                      // 0x00858368, name from fireboyd78
IDirect3DDevice9 *lpD3DDevice;
gfxViewport *gfxPipeline::VP;                            // 0x00858378
gfxViewport *gfxPipeline::OrthoVP;                       // 0x00858394
gfxViewport *gfxPipeline::m_Viewport;                    // 0x008583A0
SDL_Window *gfxWindow;
HWND hwndMain;
bool inWindow;
bool useReference;
bool useSoftware;
bool useAgeSoftware;
bool useBlade;
bool useSysMem;
unsigned int gfxPipeline::Flags;
float gfxPipeline::m_fHeight;
static const char *windowTitle;
float gfxPipeline::m_fWidth;
int gfxPipeline::m_iWidth = 640;
int gfxPipeline::m_iHeight = 480;
int gfxPipeline::m_ColorDepth = 32;
int gfxPipeline::m_ZDepth = 32;

// 0x005ED590
void gfxPipeline::gfxWindowCreate(const char *title)
{
	if (gfxWindow)
		return;
	if (!SDL_InitSubSystem(SDL_INIT_VIDEO))
		Quitf("No video: %s", SDL_GetError());

	// The window of a test run is never seen and never takes the focus.
	SDL_WindowFlags flags = (inWindow ? 0 : SDL_WINDOW_BORDERLESS) | (datRegress::IsActive() ? SDL_WINDOW_HIDDEN : 0);
	gfxWindow = SDL_CreateWindow(windowTitle ? windowTitle : title, m_iWidth, m_iHeight, flags);
	if (!gfxWindow)
		Quitf("No window: %s", SDL_GetError());
	hwndMain = (HWND)SDL_GetPointerProperty(SDL_GetWindowProperties(gfxWindow), SDL_PROP_WINDOW_WIN32_HWND_POINTER, 0);
	if (!inWindow)
		SDL_HideCursor();
}

void gfxPipeline::gfxWindowDestroy()
{
	if (!gfxWindow)
		return;
	SDL_DestroyWindow(gfxWindow);
	gfxWindow = 0;
	hwndMain = 0;
	SDL_QuitSubSystem(SDL_INIT_VIDEO);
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
	return NEW gfxViewport;
}

// 0x005ED9F0
void gfxPipeline::Manage()
{
	SDL_Event event;
	char key;
	while ((Flags & (FLAG_INACTIVE | FLAG_UNKNOWN8)) && !(Flags & FLAG_KEEP_RUNNING) ? SDL_WaitEvent(&event) : SDL_PollEvent(&event)) {
		switch (event.type) {
		case SDL_EVENT_WINDOW_FOCUS_GAINED:
			Flags &= ~FLAG_INACTIVE;
			if (!datRegress::IsActive())
				ioKeyboard::GetBufferedInput(&key, 0);		// forgets what was pressed elsewhere
			break;
		case SDL_EVENT_WINDOW_FOCUS_LOST:
			if (!datRegress::IsActive())
				Flags |= FLAG_INACTIVE;
			break;
		case SDL_EVENT_QUIT:
			Flags = Flags & ~FLAG_INACTIVE | FLAG_QUIT;
			break;
		}
	}
	ioInput::Update();
}

// 0x005EDA80
void gfxPipeline::SetTitle(const char *title)
{
	windowTitle = title;
	if (gfxWindow)
		SDL_SetWindowTitle(gfxWindow, title);
}
